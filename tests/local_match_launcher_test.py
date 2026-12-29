"""Verify automatic loopback ports and the Local Match HTTP boundary."""

import argparse
from concurrent.futures import ThreadPoolExecutor
from http.client import HTTPConnection
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import threading
import time
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from local_match import ROOT, LocalMatch, Rules, last_round, map_catalog
from local_match_web import MatchWebServer


def check_backend(service):
    rules = Rules("dev-range", "tdm", 2, 3, 100, 2)
    with ThreadPoolExecutor(max_workers=2) as pool:
        rows = list(pool.map(service.start, [rules, rules]))
    assert rows[0].port != rows[1].port and rows[0].id != rows[1].id
    assert all(row.joinable and row.human_slots == 1 for row in rows)
    assert {row.id for row in service.listings()} == {row.id for row in rows}

    occupied = rows[0]
    try:
        service.start(rules, occupied.port)
    except RuntimeError as error:
        assert "already listed" in str(error)
    else:
        raise AssertionError("an advertised explicit port was accepted")

    executable, = service.binaries("nemisis_game")
    with patch.object(service, "spawn") as spawn:
        service.play(occupied)
        spawn.assert_called_once()
        binary, args = spawn.call_args.args
        assert binary == executable and args[0] == f"--join-local={occupied.port}"
        assert occupied.round_id > 0 and args[1:] == [f"--join-round={occupied.round_id}"]
    server, = service.binaries("nemisis_match_server")
    probe = subprocess.run([server, f"--match-probe={occupied.port}"], cwd=ROOT, timeout=14,
                           capture_output=True, text=True, check=True)
    assert "MATCH_RECONCILE" in probe.stdout and "MATCH_RESULT" in probe.stdout, probe.stdout
    deadline = time.monotonic() + 4
    while time.monotonic() < deadline:
        result = last_round(service.console(occupied), rules.team)
        if result is not None:
            break
        time.sleep(0.08)
    assert result is not None and result[2] > 0 and result[3] > 0
    assert len(result[4]) == 2 * rules.team
    assert sum(slot[0] for slot in result[4]) == result[0]
    assert sum(slot[1] for slot in result[4]) == result[1]
    for row in rows:
        service.stop(row)
    assert not service.listings()
    print("Automatic distinct ports, heartbeats, join arguments, real UDP, console telemetry and stop passed.")


def check_web(service):
    with MatchWebServer(service, Rules("outer-facility", "duel", 1, 1, 10, 180)) as web:
        thread = threading.Thread(target=web.serve_forever)
        thread.start()

        def request(method, path, body=None, headers=None, status=200):
            connection = HTTPConnection("127.0.0.1", web.server_port, timeout=14)
            try:
                connection.request(method, path, json.dumps(body) if body is not None else None, headers or {})
                response = connection.getresponse()
                content = response.read()
                assert response.status == status, (method, path, response.status, content)
                return content
            finally:
                connection.close()

        auth = {"Authorization": f"Bearer {web.token}"}
        write = {**auth, "Origin": web.origin, "Content-Type": "application/json"}
        try:
            layout = request("GET", "/")
            assert b"Local Match" in layout
            setup = layout.split(b'<fieldset id="setup"', 1)[1].split(b"</fieldset>", 1)[0]
            for field in ("server-map", "mode", "team", "bot-count"):
                assert f'<select id="{field}"'.encode() in setup
            assert b"fetch" in request("GET", "/app.js")
            assert b"grid-template-columns" in request("GET", "/style.css")
            request("GET", "/api/state", status=403)
            request("GET", "/api/state", headers={**auth, "Host": "other.invalid"}, status=403)
            request("POST", "/api/action", {"action": "play"}, auth, status=403)
            request("POST", "/api/action", {"action": "play"}, {**write, "Origin": "https://invalid"}, status=403)
            request("POST", "/api/action", {"action": "play"}, {**write, "Authorization": "Bearer bad"}, status=403)
            request("GET", "/atlas/%2e%2e%2fAGENTS.md", headers=auth, status=404)
            request("GET", "/atlas/nysa", status=403)
            assert b"<svg" in request("GET", "/atlas/nysa", headers=auth)
            assert b"<svg" in request("GET", "/atlas/aurelia", headers=auth)
            payload = json.loads(request("GET", "/api/state", headers=auth))
            maps = {entry["id"]: entry for entry in payload["maps"]}
            assert maps["nysa"]["modes"]["tdm"] == [2]
            assert not maps["kairon"]["modes"]
            assert set(maps) == {entry.id for entry in map_catalog()}
            assert {"outer-facility", "dev-range", "helion", "nysa", "boreas", "kairon", "khepra",
                    "orison", "umbra", "aurelia"} <= maps.keys()
            assert maps["aurelia"]["modes"] == {"duel": [1], "tdm": [2, 6]}
            assert "configs/maps/aurelia-reference.world.json" not in maps
            assert "configs/maps/aurelia-study.world.json" in maps
            server_entry = next(item for item in map_catalog() if item.id == "aurelia")
            assert server_entry.arguments == ("--map", "configs/maps/aurelia-reference.world.json")
            request("POST", "/api/action", {"action": "start", "map": "kairon", "mode": "duel",
                    "team": 1, "bots": 1, "score": 10, "seconds": 180}, write, status=400)
            start = {"action": "start", "map": "aurelia", "mode": "tdm",
                     "team": 2, "bots": 3, "score": 10, "seconds": 180}
            id_ = json.loads(request("POST", "/api/action", start, write))["id"]
            row, = service.listings()
            assert row.id == id_ and row.joinable and row.rules.map_id == "aurelia"
            assert b"MATCH_LISTEN" in request("GET", f"/api/server/{id_}", headers=auth)
            with patch.object(service, "play") as play:
                request("POST", "/api/action", {"action": "join", "id": id_}, write)
                play.assert_called_once_with(row)
            request("POST", "/api/action", {"action": "stop", "id": id_}, write)
            assert not service.listings()
            with patch.object(service, "play") as play:
                id_ = json.loads(request("POST", "/api/action", {**start, "action": "host"}, write))["id"]
                row, = service.listings()
                executable, = service.binaries("nemisis_game")
                play.assert_called_once_with(row, executable)
            request("POST", "/api/action", {"action": "stop", "id": id_}, write)
            with patch.object(service, "spawn") as spawn:
                request("POST", "/api/action", {"action": "map", "id": "kairon"}, write)
                executable, = service.binaries("nemisis_game")
                spawn.assert_called_once_with(executable, ("--map=kairon",))
            request("POST", "/api/action", {"action": "close"}, write)
            assert web.closed.wait(timeout=2)
        finally:
            web.shutdown()
            thread.join(timeout=3)
    print("Web UI assets, request boundaries, map catalog, create, discovery, join, host + play and stop passed.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bin", required=True, type=Path)
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as home:
        with patch.dict(os.environ, {"LOCALAPPDATA": home, "HOME": home}):
            service = LocalMatch(args.bin)
            try:
                check_backend(service)
                check_web(service)
            finally:
                for row in service.listings():
                    service.stop(row)


if __name__ == "__main__":
    main()
