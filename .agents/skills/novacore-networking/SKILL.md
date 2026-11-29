---
name: novacore-networking
description: Validate UDP transport, sequence arithmetic, strict packet decoding or replication primitives across the NovaCore boundary.
---

# NovaCore networking

## Starting point

NovaCore owns `engine/include/novacore/net/Protocol.hpp`, `LocalDatagram.hpp`, `SequenceBuffer.hpp` and reconciliation primitives. Nemisis owns the match packet schema, authoritative results and policy.

Supply the exact wire revision, transport (loopback or local UDP), tick sequence and expected authoritative state; consult `tests/netcode_tests.cpp` and the game's `docs/HOSTING.md`.

## Procedure

1. Trace one normal command or snapshot across encode, send, receive and decode. Keep simulation clocks explicit and preserve size bounds and liveness checks.
2. Cover sequence wrap, duplication, out-of-order input and missing peers with existing deterministic fixtures. Compare the predicted path after reconciliation with server truth.
3. Run the consuming match fixture and check terminal-state agreement for surviving clients, rotation and clean socket release.

## Acceptance and handoff

A successful loopback test omits real sockets and disconnect handling. Scripted clients alone omit graphical interpolation.

Accept only with the applicable engine suite and real local-UDP scenario passing; report latency/loss settings, player count and timeouts.

From the indicated repository root, run:

```powershell
# From NovaCore
ctest --test-dir build/windows-vs2022-no-deps -C Debug -R 'netcode' --no-tests=error --output-on-failure
# From Nemisis
ctest --test-dir build/playtest-vulkan -R 'match_codec|hosted_match|local_facility_duel' --no-tests=error --output-on-failure
```

Give the integration lead the engine/game identities, protocol compatibility outcome and both host and client logs.
