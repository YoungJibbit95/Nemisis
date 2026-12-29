"""Exercise the LocalMatch list and play paths with temporary heartbeat files."""

import argparse
from contextlib import redirect_stdout
from http.client import HTTPConnection
from io import StringIO
import json
import os
from pathlib import Path
import sys
import tempfile
import threading
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from local_match import LocalMatch, read_listing, run_command
from local_match_web import MatchWebServer


class RematchListingTest(unittest.TestCase):
    def setUp(self):
        home = tempfile.TemporaryDirectory()
        self.addCleanup(home.cleanup)
        env = patch.dict(os.environ, {"LOCALAPPDATA": home.name, "HOME": home.name})
        env.start()
        self.addCleanup(env.stop)
        self.service = LocalMatch()
        self.service.directory.mkdir(parents=True)
        self.path = self.service.directory / ("a" * 32 + ".live")

    def write(self, state):
        self.path.write_text(f"NEM1 {self.path.stem} 28123 outer-facility tdm 2 10 180 {state}\n", encoding="ascii")
        return read_listing(self.path)

    def test_vote_result_join_and_recheck(self):
        original = self.write("1 2 rematch 0 1 7 6")
        self.assertEqual(self.service.listings(), [original])
        self.assertEqual((original.ready, original.blue, original.red), (1, 7, 6))
        out = StringIO()
        with redirect_stdout(out):
            self.assertEqual(run_command(argparse.Namespace(bin=None, action="list", port=None, bots=None)), 0)
        self.assertIn("REMATCH  final 7:6  1/2 ready  1 bot  JOIN (2 open)", out.getvalue())
        with patch.object(self.service, "spawn") as spawn:
            self.assertFalse(self.write("0 4 rematch 0 1 7 6").joinable)
            with self.assertRaisesRegex(RuntimeError, "no open player seat"):
                self.service.play(original, "game")
            spawn.assert_not_called()
            self.assertTrue(self.write("1 3 rematch 0 1 7 6").joinable)
            with patch("local_match.check_round", return_value=18446744073709551614):
                self.service.play(original, "game")
            spawn.assert_called_once_with("game", ["--join-local=28123", "--join-round=18446744073709551614"])
        fresh = self.write("1 3 playing 180")
        self.assertTrue(fresh.joinable)
        self.assertEqual((fresh.ready, fresh.blue, fresh.red), (0, 0, 0))

    def test_legacy_and_invalid_records(self):
        self.assertTrue(self.write("1 1 waiting 180").joinable)
        self.assertFalse(self.write("1 2 finished 0").joinable)
        self.assertTrue(self.write("0 2 rematch 31 2 11 4").joinable)
        for invalid in ("1 2 rematch 0", "1 2 rematch 0 1 2", "1 2 rematch 0 1 2 3 extra",
                        "1 2 rematch 0 3 2 3", "1 2 rematch 0 2 -1 3", "1 2 rematch 0 2 12 3",
                        "1 4 rematch 0 2 7 4", "1 2 waiting 180 2 0 0", "1 2 finished 0 1 7 6"):
            with self.subTest(invalid=invalid):
                self.assertIsNone(self.write(invalid))

    def test_round_rotation_at_one_address(self):
        prefix = f"NEM2 {self.path.stem} 28123 outer-facility tdm 2 10 180 1 1 waiting 180 "
        self.path.write_text(prefix + "18446744073709551615", encoding="ascii")
        previous = read_listing(self.path)
        self.assertEqual(previous.round_id, 2**64 - 1)
        self.path.write_text(prefix + "20", encoding="ascii")
        with patch.object(self.service, "spawn") as spawn:
            with self.assertRaisesRegex(RuntimeError, "round changed"):
                self.service.play(previous, "game")
            spawn.assert_not_called()
        for invalid in ("", "0", "-1", "18446744073709551616"):
            self.path.write_text(prefix + invalid, encoding="ascii")
            self.assertIsNone(read_listing(self.path))

    def test_web_status_and_result_reset(self):
        first = self.write("1 2 rematch 0 1 7 6")
        with MatchWebServer(self.service, first.rules) as web:
            def poll():
                worker = threading.Thread(target=web.handle_request)
                worker.start()
                connection = HTTPConnection("127.0.0.1", web.server_port, timeout=4)
                try:
                    connection.request("GET", "/api/state", headers={"Authorization": f"Bearer {web.token}"})
                    response = connection.getresponse()
                    self.assertEqual(response.status, 200)
                    row, = json.loads(response.read())["servers"]
                    return row
                finally:
                    connection.close()
                    worker.join()

            row = poll()
            self.assertEqual((row["phase"], row["ready"], row["blue"], row["red"]), ("rematch", 1, 7, 6))
            self.assertTrue(row["joinable"])
            self.write("0 4 rematch 0 3 7 6")
            self.assertFalse(poll()["joinable"])
            self.write("0 4 playing 180")
            row = poll()
            self.assertEqual((row["phase"], row["ready"], row["blue"], row["red"]), ("playing", 0, 0, 0))


if __name__ == "__main__":
    unittest.main()
