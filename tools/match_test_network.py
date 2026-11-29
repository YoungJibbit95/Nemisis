"""Local datagram conditions for the Nemisis hosted match fixtures."""

import contextlib
import heapq
import math
import random
import socket
import struct
import threading
import time


MATCH_PROTOCOLS = (0x4D415405, 0x4D415406)
READY_HEADERS = tuple(struct.pack("<IB", protocol, 6) for protocol in MATCH_PROTOCOLS)
SNAPSHOT_HEADER = struct.Struct("<IBQBBBII")


@contextlib.contextmanager
def lagged_endpoint(server, *, ready_release=None, held_snapshots=None, seed=None, metrics=None):
    """Each client gets a separate source endpoint and a deterministic impairer."""
    if server[0] != "127.0.0.1" or not 0 < server[1] < 65536:
        raise ValueError("Match conditions require a local game host")
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as relay:
        relay.bind(("127.0.0.1", 0))
        relay.settimeout(0.005)
        stop = threading.Event()
        admitted = threading.Event()
        received = [0, 0]
        dropped = [0, 0]
        clocks = [[], []]
        last_sent = [0, 0]
        reordered = [0, 0]
        jitter = [random.Random(seed + direction) for direction in range(2)] if seed is not None else None
        errors = []

        def forward():
            client = None
            withheld_ready = False
            pending = []
            ordering = 0
            try:
                while not stop.is_set():
                    while pending and pending[0][0] <= time.monotonic():
                        _, _, destination, payload, direction, sequence, queued_at = heapq.heappop(pending)
                        relay.sendto(payload, destination)
                        if metrics is not None:
                            clocks[direction].append((time.monotonic() - queued_at) * 1000)
                            reordered[direction] += sequence < last_sent[direction]
                            last_sent[direction] = max(sequence, last_sent[direction])
                    try:
                        payload, source = relay.recvfrom(4096)
                    except (socket.timeout, ConnectionResetError):
                        continue
                    if source == server:
                        if client is None:
                            continue
                        direction, destination = 1, client
                    else:
                        if client is None:
                            client = source
                        if source != client:
                            continue
                        direction, destination = 0, server
                    received[direction] += 1
                    if ready_release is not None and not ready_release.is_set():
                        if direction == 0 and payload.startswith(READY_HEADERS):
                            withheld_ready = True
                            continue
                        if direction == 1 and withheld_ready and len(payload) >= SNAPSHOT_HEADER.size:
                            header = SNAPSHOT_HEADER.unpack_from(payload)
                            version, kind, token, _, phase, interrupted, tick, remaining = header
                            if version in MATCH_PROTOCOLS and kind == 5 and token:
                                held_snapshots.put((phase, interrupted, tick, remaining))
                    if received[direction] % (11 if direction == 0 else 13) == 0:
                        dropped[direction] += 1
                        continue
                    # The only lobby reply larger than the handshake is an authenticated snapshot.
                    if direction == 1 and len(payload) > 64:
                        admitted.set()
                    delay = 0.030 + (received[direction] % 4) * 0.002
                    if jitter is not None:
                        delay = jitter[direction].uniform(0.020, 0.046)
                    ordering += 1
                    queued_at = time.monotonic()
                    heapq.heappush(pending, (queued_at + delay, ordering, destination, payload,
                                             direction, received[direction], queued_at))
            except OSError as error:
                errors.append(error)

        worker = threading.Thread(target=forward, daemon=True)
        worker.start()
        try:
            yield relay.getsockname()[1], dropped, admitted
        finally:
            stop.set()
            worker.join(timeout=2)
            if metrics is not None:
                for direction, label in enumerate(("client_to_host", "host_to_client")):
                    held = sorted(clocks[direction])
                    quantiles = {f"p{pct}": round(held[math.ceil(len(held) * pct / 100) - 1], 3)
                                 for pct in (50, 95, 99)} if held else {}
                    metrics[label] = dict(received=received[direction], forwarded=len(held),
                                          dropped=dropped[direction], reordered=reordered[direction],
                                          relay_hold_ms=quantiles)
        assert not worker.is_alive(), "UDP relay failed to stop"
        assert not errors, errors
