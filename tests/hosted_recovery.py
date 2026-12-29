"""Two game clients, two UDP relays, a real hosted series and an unrelated peer."""
import contextlib
import os
from pathlib import Path
import secrets
import select
import socket
import struct
import subprocess
import sys
import tempfile
import time

ROOT = Path(__file__).resolve().parents[1]
LOOP = "127.0.0.1"
SEAT = 0x4C42590B
WIRE = 0x4D415408
clock = time.monotonic


def packet(code, ident, nonce, token=0, proof=0):
    return struct.pack("<IIQQQQ", SEAT, code, ident, nonce, token, proof)


def main(server, client, case="series"):
    assert case in ("series", "delayed", "rebind")
    print("CASE", case, flush=True)
    with contextlib.ExitStack() as stack:
        home = Path(stack.enter_context(tempfile.TemporaryDirectory()))
        env = dict(os.environ, HOME=str(home), LOCALAPPDATA=str(home), NEMISIS_MATCH_FEEDBACK="1")
        logs = {}

        def launch(*args):
            log = home / f"{len(logs)}.txt"
            file = stack.enter_context(log.open("wb"))
            proc = stack.enter_context(subprocess.Popen(args, cwd=ROOT, env=env, stdout=file, stderr=subprocess.STDOUT))
            stack.callback(lambda: proc.kill() if proc.poll() is None else None)
            logs[proc] = log
            print("PID", proc.pid, *args, flush=True)
            return proc

        def udp():
            sock = stack.enter_context(socket.socket(socket.AF_INET, socket.SOCK_DGRAM))
            sock.bind((LOOP, 0))
            return sock

        duration = 7 if case == "series" else 20
        host = launch(server, "--bind=" + LOOP, "--match-server=0", f"--series-round=aurelia,duel,1,100,{duration},0",
                      "--series-round=nysa,tdm,2,100,16,2")
        deadline = clock() + 10
        while "MATCH_LISTEN" not in logs[host].read_text():
            assert host.poll() is None and clock() < deadline
            time.sleep(.025)
        target = LOOP, int(logs[host].read_text().split("MATCH_LISTEN ")[1].split()[0])
        outsider = udp()
        outsider.settimeout(.8)

        def status():
            query = secrets.randbits(64) or 1
            outsider.sendto(struct.pack("<IQ20x", 0x4C425909, query), target)
            data, source = outsider.recvfrom(128)
            kind, reply, *fields, wire, stamp = struct.unpack("<IQ8BIQ", data)
            assert source == target and (kind, reply, wire) == (0x4C42590A, query, WIRE)
            return fields, stamp

        fields, stamp = status()
        assert fields == [4, 0, 1, 0, 0, 0, 0, 2]
        if case == "series":
            stale = stamp % (2**64 - 1) + 1
            old = launch(client, f"--join={LOOP}:{target[1]}", f"--join-round={stale}")
            assert old.wait(5) == 3 and "END changed" in logs[old].read_text()
            outsider.sendto(packet(0, 777, stale, proof=9), target)
            assert outsider.recvfrom(100)[0] == packet(2, 777, stale)
            assert status() == (fields, stamp)
            print("PASS old round rejected before launch admission and on delayed JOIN")

        class Link:
            def __init__(self):
                self.front, self.back = udp(), udp()
                self.client = launch(client, f"--join={LOOP}:{self.front.getsockname()[1]}", f"--join-round={stamp}")
                self.origin = None
                self.incoming = self.outgoing = 0
                self.ident = self.proof = self.old_token = self.max_size = 0
                self.commits = []
                self.ignore_first = True
                self.switched = False
                self.held = self.retired = None
                self.release = 0
                self.reordered = False
                self.orphaned = False

            def drop(self, seconds, switch=False, one_way=False):
                self.outgoing = clock() + seconds
                if not one_way:
                    self.incoming = self.outgoing
                if switch:
                    # Keep the old socket open so the new source port cannot be recycled.
                    self.back = udp()
                print("DROP", self.client.pid, seconds, "new port" if switch else "same port",
                      "outbound" if one_way else "both", flush=True)

            def pump(self, sock):
                try:
                    data, source = sock.recvfrom(65536)
                except ConnectionResetError:
                    # WinSock can surface ICMP from the closed game port
                    # while the last repeated result is still in flight.
                    if sock == self.front and self.client.wait(1) in (0, 3):
                        return
                    raise
                self.max_size = max(self.max_size, len(data))
                assert self.max_size <= 1200
                opcode = struct.unpack_from("<I", data)[0]
                if sock == self.front:
                    if source[0] != LOOP:
                        return
                    if source != self.origin:
                        self.origin = source  # preflight and match may use separate sockets
                    if clock() < self.outgoing:
                        return
                    if opcode == SEAT:
                        _, kind, ident, _, _, proof = struct.unpack("<IIQQQQ", data)
                        if kind == 0:
                            assert not self.ident or self.ident == ident
                            self.ident = ident
                            self.proof = proof
                        if kind == 5:
                            if self.ignore_first:
                                self.ignore_first = False
                                return
                            self.commits.append(data)
                    self.back.sendto(data, target)
                    if self is a and case == "rebind" and opcode == SEAT and kind == 5 and not self.retired:
                        self.retired, self.back = self.back, udp()
                        print("PORT changed after Confirm before first snapshot", flush=True)
                    if self is b and lost and opcode == SEAT and kind == 5:
                        # The proof arrives, but the client vanishes before
                        # receiving the snapshot. Do not renew its reservation.
                        self.orphaned = True
                        self.drop(25)
                    if self is b and opcode == 0x4C425908 and not self.switched:
                        self.switched = True
                        self.drop(2.15, switch=True)
                elif source == target and clock() >= self.incoming:
                    if (self is a and case == "delayed" and not self.reordered and opcode == SEAT
                            and struct.unpack_from("<I", data, 4)[0] == 4):
                        if not self.held:
                            self.held = data
                            self.release = clock() + 1.4
                        if clock() < self.release:
                            return
                        assert data != self.held
                        self.front.sendto(data, self.origin)
                        self.front.sendto(self.held, self.origin)
                        self.reordered = True
                        print("REORDER fresh challenge then expired challenge", flush=True)
                        return
                    if opcode == SEAT and struct.unpack_from("<I", data, 4)[0] == 1:
                        self.old_token = struct.unpack_from("<Q", data, 24)[0]
                    self.front.sendto(data, self.origin)

        a, b = Link(), Link()
        a.ignore_first = case != "delayed"
        injected = replayed = one_way = lost = freed = False
        first = second = None
        next_check = clock()
        stop = clock() + 44
        try:
            while clock() < stop:
                assert host.poll() is None
                if all(link.client.poll() is not None for link in (a, b)):
                    break
                assert a.client.poll() in (None, 0) and b.client.poll() in (None, 3)
                sockets = {sock:link for link in (a,b) for sock in (link.front,link.back)}
                for sock in select.select(list(sockets), [], [], .01)[0]:
                    sockets[sock].pump(sock)
                if clock() < next_check:
                    continue
                next_check = clock() + .15
                fields, current = status()
                world, _, _, phase, humans, bots, _, free = fields
                if world == 4 and phase == 1:
                    assert current == stamp and (humans, bots, free) == (2, 0, 0)
                    first = first or clock()
                    if not a.outgoing and clock() - first > .85:
                        assert a.ident and a.old_token != 0 and b.ident != a.ident
                        a.drop(2.35, switch=case == "series")
                    if not injected and clock() - first > 1.65:
                        # A different endpoint even knows the selector and gets
                        # a real challenge. Neither a false proof nor a new join
                        # carrying the occupied id can take this player's seat.
                        outsider.sendto(packet(3, a.ident, 918), target)
                        challenge, source = outsider.recvfrom(128)
                        _, kind, who, nonce, token, _ = struct.unpack("<IIQQQQ", challenge)
                        assert source == target and (kind, who, nonce) == (4, a.ident, 918)
                        outsider.sendto(packet(5, who, token, a.old_token, 1), target)
                        outsider.sendto(packet(5, who, token, b.old_token, a.proof), target)
                        outsider.sendto(packet(0, who, stamp, proof=1), target)
                        injected = True
                    if (not replayed and a.commits and clock() - first > 5.5
                            and "RECOVERED aurelia " in logs[a.client].read_text()):
                        outsider.sendto(a.commits[0], target)
                        a.back.sendto(a.commits[0], target)
                        a.back.sendto(struct.pack("<IBQ", WIRE, 10, a.old_token), target)
                        if a.retired:
                            a.retired.sendto(a.commits[0], target)
                            retired_token = struct.unpack_from("<Q", a.commits[0], 16)[0]
                            a.retired.sendto(packet(6, a.ident, 919, retired_token), target)
                            a.retired.sendto(struct.pack("<IBQ", WIRE, 10, retired_token), target)
                        replayed = True
                    if case in ("delayed", "rebind") and clock() - first > 7.5:
                        lines = logs[a.client].read_text().splitlines()
                        recovered = [s.split() for s in lines if s.startswith("RECOVERED aurelia ")]
                        if not recovered:
                            continue  # Let a failing client report the actual timeout.
                        assert injected and replayed and len(recovered) == 1
                        if case == "delayed":
                            assert a.reordered
                        else:
                            assert a.retired and len(a.commits) >= 2
                            # The abandoned socket may have old snapshots
                            # queued. It must never receive a fresh Pong.
                            while select.select([a.retired], [], [], 0)[0]:
                                data = a.retired.recvfrom(1200)[0]
                                assert not data.startswith(struct.pack("<IIQQ", SEAT, 7, a.ident, 919))
                        rows = [s.split() for s in lines if s.startswith("ACTIVE aurelia ")]
                        assert {s[2] for s in rows} == {recovered[0][2]}
                        assert int(rows[-1][4]) > int(recovered[0][4]) + 75
                        assert logs[host].read_text().count("MATCH_RESUME ") == 1
                        print("PASS", case, "slot", rows[-1][2], "ack", recovered[0][4], "->", rows[-1][4])
                        return
                if world == 3 and phase == 1:
                    assert current != stamp
                    second = second or clock()
                    t = clock() - second
                    if not one_way and t > .85:
                        a.drop(2.25, one_way=True)
                        one_way = True
                    if not lost and t > 3.9:
                        b.drop(2.35)
                        lost = True
                    if t < 11.5:
                        assert (humans, bots, free) == (2, 2, 2)
                    if t > 12.6:
                        assert (humans, bots, free) == (1, 3, 3)
                        freed = True
            assert a.client.wait(2) == 0 and b.client.wait(2) == 3
            assert all((injected, replayed, b.switched, one_way, lost, b.orphaned, freed))
            seat_ids = []
            for link in (a,b):
                lines = logs[link.client].read_text().splitlines()
                rows = [line.split() for line in lines if line.startswith("ACTIVE ")]
                slots = {r[2] for r in rows}
                assert len(slots) == 1
                seat_ids.extend(slots)
                for world in ("aurelia", "nysa"):
                    active = [r for r in rows if r[1] == world]
                    assert len({tuple(r[5:7]) for r in active}) > 2 and int(active[-1][4]) > 75
                    assert int(active[-1][7]) > 0
                recoveries = [r.split()[1] for r in lines if r.startswith("RECOVERED ")]
                assert recoveries == (["aurelia","nysa"] if link is a else ["nysa"])
                assert any(r.startswith("END lost") for r in lines) == (link is b)
                print("SEAT", slots, "RECOVERED", recoveries, "MAX", link.max_size, flush=True)
            assert sorted(seat_ids) == ["0","1"]
            output = logs[host].read_text()
            assert output.count("MATCH_RESUME ") == 3 and output.count("MATCH_DISCONNECT ") == 1
            print("PASS recovery, changed ports, stale LEAVE, foreign proof, next map, one-way loss and orphan bot fill")
        finally:
            for proc, log in logs.items():
                print("PROCESS", proc.pid, log.read_text(), flush=True)


if __name__ == "__main__":
    if len(sys.argv) > 3:
        main(*sys.argv[1:])
    else:
        for scenario in ("delayed", "rebind", "series"):
            main(*sys.argv[1:], scenario)
