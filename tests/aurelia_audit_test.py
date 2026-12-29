"""Regression cases for the same final score reached by different shot sequences."""
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools/performance"))
from aurelia_duel import check_host, check_view


def audit(first_hit=False, turn=True, x=-127.95):
    for tick, (px, pz, ammo, hit, reply, yaw) in enumerate((
        (0, -13, 30, 0, 0, 65),
        (-20, 11, 30, 0, 0, -93),
        (-97, -29, 30, 0, 0, -157),
        (-94.1, -38.8, 29, int(first_hit), 0, -170),
        (-94.1, -38.8, 28, 1, 0, 172),
        (-94.1, -38.8, 28, 1, 1, 172),
        (-94.1, -38.8, 28, 1, 1, 27.3 if turn else 172),
        (x, -37.82, 28, 1, 1, 24)
    ), 1):
        phase = 2 if tick == 8 else 1
        prefix = f"MATCH_STATE {tick} {8-tick} {phase} 0 0"
        yield (f"{prefix} 0 {tick} 0 0 0 {150-28*reply} 0 {hit} ar_01 {ammo} 15 "
               f"{px} {0.392 if tick == 8 else 0} {pz} 0 0 0 0 {yaw} 0")
        yield (f"{prefix} 1 {tick} 0 0 0 {150-28*hit} 0 {reply} ar_01 {30-reply} 15 "
               "-93 0 -47.82 0 0 0 0 -8 0")


class AuditTest(unittest.TestCase):
    def test_graphical_confirmation(self):
        rows = [f"AURELIA_VIEW tick={t} slot=0 ads=1 shots={int(t >= 4)} "
                f"hits={int(t >= 4)} cue={int(4 <= t < 18)}" for t in (3, 4, 17, 18)]
        check_view(rows, 0, 4)
        for i in range(len(rows)):
            changed = rows.copy()
            changed[i] = rows[i][:-1] + str(1 - int(rows[i][-1]))
            with self.assertRaises(RuntimeError):
                check_view(changed, 0, 4)
        with self.assertRaises(RuntimeError):
            check_view([], 0, 4)

    def test_route(self):
        self.assertEqual(check_host(audit())[0], 8)

    def test_invalid_sequences(self):
        far_target = [row.replace("-93 0 -47.82", "0 0 0") for row in audit()]
        for rows in (far_target, audit(first_hit=True), audit(turn=False), audit(x=0), list(audit())[2:],
                     list(audit())[:-1]):
            with self.subTest(rows=rows), self.assertRaises(RuntimeError):
                check_host(rows)


if __name__ == "__main__":
    unittest.main()
