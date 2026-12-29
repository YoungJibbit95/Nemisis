"""Loopback HTTP surface for the standalone Local Match app."""

import argparse
import json
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import os
from pathlib import Path
import secrets
import sys
import threading
from urllib.parse import unquote

from local_match import MAPS, MODES, LocalMatch, Rules, last_round, map_catalog, team_sizes


FILES = {
    "/": ("index.html", "text/html; charset=utf-8"),
    "/app.js": ("app.js", "text/javascript; charset=utf-8"),
    "/style.css": ("style.css", "text/css; charset=utf-8"),
}
STATIC = Path(__file__).with_suffix("")


class MatchWebServer(ThreadingHTTPServer):
    def __init__(self, service, defaults):
        super().__init__(("127.0.0.1", 0), MatchRequest)
        self.service = service
        self.defaults = defaults
        self.maps = {entry.id: entry for entry in map_catalog()}
        self.origin = f"http://127.0.0.1:{self.server_port}"
        self.token = secrets.token_urlsafe(32)
        self.url = f"{self.origin}/#{self.token}"
        self.closed = threading.Event()
        self.action_lock = threading.Lock()
        self.timeout = 0.4

    def view(self):
        maps = [{
            "id": entry.id, "title": entry.title, "category": entry.category,
            "modes": {mode: team_sizes(entry.id, mode) for mode in MODES} if entry.hostable else {},
        } for entry in self.maps.values()]
        defaults = self.defaults
        listings = [{
            "id": row.id, "mapId": row.rules.map_id, "modeId": row.rules.mode,
            "map": MAPS[row.rules.map_id], "mode": MODES[row.rules.mode],
            "players": row.players, "humanSlots": row.human_slots, "bots": row.rules.bots,
            "team": row.rules.team, "score": row.rules.score, "seconds": row.rules.seconds,
            "remaining": row.remaining, "phase": row.state, "joinable": row.joinable,
            "ready": row.ready, "blue": row.blue, "red": row.red,
        } for row in self.service.listings()]
        return {
            "maps": maps, "servers": listings,
            "defaults": {"map": defaults.map_id, "mode": defaults.mode, "team": defaults.team,
                         "bots": defaults.bots, "score": defaults.score, "seconds": defaults.seconds},
        }

    def find_row(self, id_):
        for row in self.service.listings():
            if row.id == id_:
                return row
        raise ValueError("This server is no longer listed.")

    def details(self, id_):
        row = self.find_row(id_)
        lines = self.service.console(row)
        stats = last_round(lines, row.rules.team)
        return {"console": lines, "round": stats}

    def perform(self, data):
        action = data.get("action")
        if action in ("start", "host"):
            rules = Rules(data.get("map"), data.get("mode"), data.get("team"),
                          data.get("bots"), data.get("score"), data.get("seconds"))
            start = self.service.host_and_play if action == "host" else self.service.start
            row = start(rules)
            return {"id": row.id, "message": "Server ready. Launching Nemisis…" if action == "host"
                    else "Server ready. Join here or from Local Servers in the game."}
        if action == "play":
            self.service.play()
            return {"message": "Nemisis launched."}
        if action == "map":
            entry = self.maps.get(data.get("id"))
            if not entry:
                raise ValueError("Choose a map from the browser.")
            self.service.play_map(entry)
            return {"message": f"Launching {entry.title}…"}
        if action == "stop":
            self.service.stop(self.find_row(data.get("id")))
            return {"message": "Server stopped."}
        if action == "join":
            self.service.play(self.find_row(data.get("id")))
            return {"message": "Launching Nemisis and joining the server…"}
        if action == "close":
            return {"message": "Launcher closed. Any running matches remain online."}
        raise ValueError("Unknown launcher action.")


class MatchRequest(BaseHTTPRequestHandler):
    def setup(self):
        super().setup()
        self.connection.settimeout(4)

    def log_message(self, format, *args):
        pass

    def reply(self, status, body, content_type="application/json; charset=utf-8"):
        if isinstance(body, dict):
            body = json.dumps(body).encode("utf-8")
        self.send_response(status)
        self.send_header("Content-Type", content_type)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        self.send_header("Referrer-Policy", "no-referrer")
        self.send_header("X-Content-Type-Options", "nosniff")
        self.send_header("X-Frame-Options", "DENY")
        self.send_header("Content-Security-Policy",
                         "default-src 'none'; script-src 'self'; style-src 'self'; "
                         "connect-src 'self'; img-src blob:; base-uri 'none'; form-action 'none'; frame-ancestors 'none'")
        self.end_headers()
        self.wfile.write(body)

    def local(self):
        if self.headers.get_all("Host") != [f"127.0.0.1:{self.server.server_port}"]:
            self.reply(403, {"error": "Unsupported host."})
            return False
        return True

    def authorized(self, mutation=False):
        origins = self.headers.get_all("Origin")
        if (origins is not None or mutation) and origins != [self.server.origin]:
            self.reply(403, {"error": "Unauthorized origin."})
            return False
        authorization = self.headers.get_all("Authorization")
        expected = f"Bearer {self.server.token}"
        if (not authorization or len(authorization) != 1
                or not secrets.compare_digest(authorization[0].encode("latin-1"), expected.encode("ascii"))):
            self.reply(403, {"error": "Open the session from the Local Match launcher."})
            return False
        return True

    def do_GET(self):
        if not self.local():
            return
        if self.path in FILES:
            name, content_type = FILES[self.path]
            self.reply(200, (STATIC / name).read_bytes(), content_type)
        elif self.path == "/api/state" or self.path.startswith("/api/server/"):
            if not self.authorized():
                return
            try:
                body = self.server.view() if self.path == "/api/state" else self.server.details(
                    self.path.removeprefix("/api/server/"))
                self.reply(200, body)
            except ValueError as exc:
                self.reply(404, {"error": str(exc)})
        elif self.path.startswith("/atlas/"):
            if not self.authorized():
                return
            entry = self.server.maps.get(unquote(self.path.removeprefix("/atlas/")))
            if entry is None:
                self.reply(404, {"error": "Unknown map."})
                return
            try:
                from local_match_atlas import atlas
                image = atlas(entry)
                if not image:
                    self.reply(404, {"error": "No preview for this map."})
                else:
                    self.reply(200, image, "image/svg+xml")
            except (ImportError, OSError, ValueError):
                self.reply(404, {"error": "No preview for this map."})
        else:
            self.reply(404, {"error": "Page not found."})

    def do_POST(self):
        lengths = self.headers.get_all("Content-Length", [])
        transfer_encoding = self.headers.get("Transfer-Encoding")
        try:
            length = int(lengths[0]) if len(lengths) == 1 else 0
        except ValueError:
            length = 0
        # Consume only bounded request bodies, including rejected requests, so
        # Winsock can close the connection without resetting the response.
        raw_body = self.rfile.read(length) if 0 < length <= 2048 and not transfer_encoding else b""
        if not self.local() or not self.authorized(mutation=True):
            return
        if self.path != "/api/action":
            self.reply(404, {"error": "Unknown launcher endpoint."})
            return
        if self.headers.get_content_type() != "application/json" or transfer_encoding:
            self.reply(415, {"error": "Launcher actions require JSON."})
            return
        try:
            if not raw_body or len(raw_body) != length:
                raise ValueError("Invalid launcher request length.")
            data = json.loads(raw_body)
            if not isinstance(data, dict):
                raise ValueError("Invalid launcher action.")
            if data.get("action") in ("start", "host"):
                keys = ("team", "bots", "score", "seconds")
                if not all(type(data.get(key)) is int for key in keys):
                    raise ValueError("Choose valid match settings.")
        except (ValueError, UnicodeError) as exc:
            self.reply(400, {"error": str(exc)})
            return
        try:
            with self.server.action_lock:
                response = self.server.perform(data)
            self.reply(200, response)
            if data.get("action") == "close":
                self.server.closed.set()
        except (OSError, ValueError, RuntimeError, TypeError) as exc:
            self.reply(400, {"error": str(exc)})


def run(service, defaults):
    with MatchWebServer(service, defaults) as server:
        def close_on_eof():
            try:
                while os.read(sys.stdin.fileno(), 256):
                    pass
            finally:
                server.closed.set()

        threading.Thread(target=close_on_eof, daemon=True).start()
        print(server.url, flush=True)
        while not server.closed.is_set():
            server.handle_request()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--electron", required=True, action="store_true")
    parser.add_argument("--bin", type=Path)
    options = parser.parse_args()
    preset = os.getenv("NEMISIS_MATCH_DEFAULTS")
    initial = Rules(**json.loads(preset)) if preset else Rules("outer-facility", "duel", 1, 1, 10, 180)
    run(LocalMatch(options.bin), initial)
