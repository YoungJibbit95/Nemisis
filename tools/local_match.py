"""Launch and discover local Nemisis dedicated servers."""

import argparse
from dataclasses import dataclass
import math
import os
from pathlib import Path
import re
import secrets
import socket
import struct
import subprocess
import sys
import tempfile
import time


ROOT = Path(__file__).resolve().parents[1]
MAPS = {
    "outer-facility": "Outer Facility",
    "dev-range": "Dev Range",
    "helion": "Helion",
    "nysa": "Nysa-3",
    "aurelia": "Aurelia",
}
MODES = {"duel": "Duel", "tdm": "Team Deathmatch"}
PROTOTYPES = {
    "helion": "Helion Station", "nysa": "Nysa-3", "kairon": "Kairon-9",
    "orison": "Orison Prime", "khepra": "Khepra", "boreas": "Boreas-17", "umbra": "Umbra Null",
}


@dataclass(frozen=True)
class MapEntry:
    id: str
    title: str
    category: str
    arguments: tuple[str, ...]
    source: Path | None = None

    @property
    def hostable(self):
        return self.id in MAPS


def map_catalog():
    built_in = [
        MapEntry("outer-facility", MAPS["outer-facility"], "Server + solo", ("--outer-facility",)),
        MapEntry("dev-range", MAPS["dev-range"], "Server + solo", ("--dev-range",)),
    ]
    for slug, title in PROTOTYPES.items():
        file = ROOT / "assets/maps/prototypes" / f"{slug}.map"
        if file.is_file():
            built_in.append(MapEntry(slug, title, "Server + solo" if slug in MAPS else "Solo",
                                     (f"--map={slug}",), file))
    authored = []
    for file in sorted((ROOT / "configs/maps").iterdir()):
        if not file.is_file() or file.name.endswith(".match.map") or file.suffix not in {".json", ".map"}:
            continue
        slug = file.name.removesuffix(".world.json") if file.name.endswith(".world.json") else file.stem
        title = {"aurelia-reference": "Aurelia", "aurelia-study": "Aurelia Study", "aurelia-relief-study": "Aurelia Relief Study"}.get(
            slug, slug.replace("-", " ").title())
        relative = file.relative_to(ROOT).as_posix()
        if relative == "configs/maps/aurelia-reference.world.json":
            built_in.append(MapEntry("aurelia", title, "Server + solo", ("--map", relative), file))
        else:
            authored.append(MapEntry(relative, title, "Local playtest", ("--map", relative), file))
    return built_in + authored


def team_sizes(map_id, mode):
    if mode == "duel":
        return (1,)
    return {"helion": (2, 6), "nysa": (2,), "aurelia": (2, 6)}.get(map_id, (1, 2, 3, 4, 5, 6))


@dataclass(frozen=True)
class Rules:
    map_id: str
    mode: str
    team: int
    bots: int
    score: int
    seconds: int

    def __post_init__(self):
        if self.map_id not in MAPS or self.mode not in MODES:
            raise ValueError("Choose a supported map and mode.")
        if self.team not in team_sizes(self.map_id, self.mode):
            raise ValueError("Choose a supported team size for this map and mode.")
        if not 0 <= self.bots < 2 * self.team:
            raise ValueError("Leave at least one seat for a player.")
        if not (1 <= self.score <= 10000 and 1 <= self.seconds <= 3600):
            raise ValueError("Set a score limit of 1–10000 and a time limit of 1–3600 seconds.")


@dataclass(frozen=True)
class Listing:
    id: str
    port: int
    rules: Rules
    players: int
    state: str
    remaining: int
    ready: int = 0
    blue: int = 0
    red: int = 0
    round_id: int = 0

    @property
    def human_slots(self):
        return 2 * self.rules.team - self.rules.bots

    @property
    def joinable(self):
        if self.state == "rematch":
            return self.players < 2 * self.rules.team
        if self.state == "playing":
            return self.remaining > 0 and self.rules.bots > 0 and self.players == self.human_slots
        return self.state == "waiting" and self.players < self.human_slots


def read_listing(path):
    try:
        if path.is_symlink() or not path.is_file() or not re.fullmatch(r"[a-f0-9]{32}", path.stem):
            return None
        info = path.stat()
        if info.st_size > 256 or not -1 <= time.time() - info.st_mtime <= 4:
            return None
        with path.open("rb") as stream:
            record = stream.read(257)
        if len(record) > 256:
            return None
        tag, id_, port, map_id, mode, team, score, duration, bots, players, state, left, *result = (
            record.decode("ascii").split()
        )
        if tag not in {"NEM1", "NEM2"} or id_ != path.stem or state not in {"waiting", "playing", "finished", "rematch"}:
            return None
        stamp = 0
        if tag == "NEM2":
            if not result or not result[-1].isdecimal():
                return None
            stamp = int(result.pop())
            if not 0 < stamp < 2**64:
                return None
        port, players, left = int(port), int(players), int(left)
        rules = Rules(map_id, mode, int(team), int(bots), int(score), int(duration))
        if len(result) != (3 if state == "rematch" else 0) or not all(v.isdecimal() for v in result):
            return None
        row = Listing(id_, port, rules, players, state, left, *map(int, result), round_id=stamp)
        # All players' shots in the final tick are resolved before the score limit is checked.
        if row.ready > players or max(row.blue, row.red) >= rules.score + rules.team:
            return None
        if 1 <= port <= 65535 and 0 <= players <= row.human_slots and 0 <= left <= rules.seconds:
            return row
    except (OSError, ValueError):
        # A heartbeat can be replaced between enumeration and reading.
        return None
    return None


def check_round(row):
    """Validate a selected local heartbeat against the live game port."""
    nonce = secrets.randbits(64) or 1
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as udp:
        udp.connect(("127.0.0.1", row.port))
        for retry in (False, True):
            udp.send(struct.pack("<IQ20x", 0x4C425909, nonce))
            if retry:
                udp.send(struct.pack("<IQQ", 0x4C425905, nonce, 0))
            end = time.monotonic() + .55
            while time.monotonic() < end:
                udp.settimeout(max(.001, end - time.monotonic()))
                try:
                    reply = udp.recv(128)
                except (TimeoutError, ConnectionError):
                    break
                if reply[:12] == struct.pack("<IQ", 0x4C425906, nonce):
                    raise RuntimeError("Older server. Update the server and game before joining.")
                if len(reply) != 32 or reply[:12] != struct.pack("<IQ", 0x4C42590A, nonce):
                    continue
                world, mode, size, phase, humans, bots, ready, free, wire, stamp = struct.unpack_from(
                    "<8BIQ", reply, 12)
                if not stamp or wire != (0x4D415408 if world >= 2 else 0x4D415407):
                    raise RuntimeError("Server and game versions differ. Update both and retry.")
                expected = (list(MAPS).index(row.rules.map_id), int(row.rules.mode == "tdm"), row.rules.team)
                if (row.round_id and row.round_id != stamp) or (world, mode, size) != expected or phase > 3 or (
                        humans + bots > 2 * size or ready > humans or (phase == 1 and humans + bots != 2 * size)):
                    raise RuntimeError("The round changed. Refresh the list and confirm the map.")
                if phase == 3 or not free or free != 2 * size - humans - (bots if phase == 0 else 0):
                    raise RuntimeError("This server has no open player seat.")
                return stamp
    raise RuntimeError("Server stopped responding. Refresh the list and retry.")


class LocalMatch:
    def __init__(self, bin_dir=None):
        home_key = "LOCALAPPDATA" if os.name == "nt" else "HOME"
        home = os.environ.get(home_key)
        if not home:
            raise RuntimeError(f"{home_key} is required for local discovery.")
        self.directory = Path(home) / "Nemisis" / "LocalServers"
        self.bin_dir = Path(bin_dir).expanduser().resolve() if bin_dir else None

    def binaries(self, *targets):
        if self.bin_dir:
            candidates = [self.bin_dir]
        else:
            candidates = [ROOT / path for path in (
                "build/playtest-vulkan", ".", "cmake-build-release", "cmake-build-dev-vulkan",
                "cmake-build-debug", "build/Release", "build", "build/macos-release",
                "build/windows-msvc-debug/Debug",
            )]
        for folder in candidates:
            paths = [folder / target for target in targets]
            if os.name == "nt":
                paths = [path.with_suffix(".exe") for path in paths]
            if sys.platform == "darwin":
                paths = [
                    path if path.is_file() else folder / f"{path.name}.app/Contents/MacOS" / path.name
                    for path in paths
                ]
            if all(path.is_file() and os.access(path, os.X_OK) for path in paths):
                return paths
        names = " and ".join(targets)
        raise RuntimeError(f"Could not find {names}. Build the targets or choose their build folder.")

    def listings(self):
        rows = (read_listing(path) for path in self.directory.glob("*.live"))
        # Suppress ambiguous entries. A selected server must identify one port and one heartbeat.
        by_port = {}
        for row in rows:
            if row is not None:
                by_port[row.port] = row if row.port not in by_port else None
        return [row for _, row in sorted(by_port.items()) if row is not None]

    def require_listing(self, port, id_=None):
        for row in self.listings():
            if row.port == port and (id_ is None or row.id == id_):
                return row
        raise RuntimeError("The server is no longer listed. Select a current server.")

    @staticmethod
    def spawn(executable, arguments, output=subprocess.DEVNULL):
        return subprocess.Popen(
            [executable, *arguments], cwd=ROOT, stdin=subprocess.DEVNULL,
            stdout=output, stderr=subprocess.STDOUT,
            creationflags=subprocess.CREATE_NO_WINDOW if os.name == "nt" else 0,
            start_new_session=os.name != "nt",
        )

    def start(self, rules, port=0, executable=None, difficulty="normal"):
        if not 0 <= port <= 65535:
            raise ValueError("Choose a UDP port from 0 to 65535.")
        if difficulty not in {"easy", "normal", "hard"}:
            raise ValueError("Choose easy, normal or hard bot difficulty.")
        if port and any(row.port == port for row in self.listings()):
            raise RuntimeError(f"A server is already listed on port {port}.")
        if executable is None:
            executable, = self.binaries("nemisis_match_server")
        logs = self.directory.parent / "LocalMatchLogs"
        logs.mkdir(parents=True, exist_ok=True)
        record = f"{rules.map_id},{rules.mode},{rules.team},{rules.score},{rules.seconds}"
        with tempfile.NamedTemporaryFile(dir=logs, prefix="server-", suffix=".log", delete=False) as out:
            log = Path(out.name)
            arguments = [
                "--bind=127.0.0.1", f"--match-server={port}", f"--round={record}", f"--match-bots={rules.bots}",
            ]
            if difficulty != "normal":
                arguments.append(f"--bot-difficulty={difficulty}")
            host = self.spawn(executable, arguments, out)
        ready = False
        try:
            end = time.monotonic() + (40 if rules.map_id == "aurelia" else 10)
            actual = 0
            while time.monotonic() < end and host.poll() is None:
                if not actual:
                    with log.open("rb") as stream:
                        matched = re.search(rb"^MATCH_LISTEN ([0-9]+)\r?\n", stream.read(4096), re.M)
                    if matched:
                        actual = int(matched[1])
                if actual:
                    for row in self.listings():
                        if row.port == actual and row.rules == rules:
                            ready = True
                            try:
                                (logs / f"{row.id}.ref").write_text(log.name, encoding="ascii")
                            except OSError:
                                pass  # The match is ready even if the console reference could not be saved.
                            return row
                time.sleep(0.08)
            with log.open("r", encoding="utf-8", errors="replace") as stream:
                detail = stream.read(4096).strip().splitlines()
            reason = detail[-1] if host.poll() is not None and detail else "No server heartbeat appeared."
            raise RuntimeError(f"{reason} Log: {log}")
        finally:
            if not ready and host.poll() is None:
                host.kill()
                host.wait()

    def stop(self, row):
        self.require_listing(row.port, row.id)
        (self.directory / f"{row.id}.stop").touch()
        end = time.monotonic() + 4
        while time.monotonic() < end:
            if not (self.directory / f"{row.id}.live").exists():
                return
            time.sleep(0.08)
        raise RuntimeError("The server has not acknowledged the stop request.")

    def play(self, row=None, executable=None):
        arguments = ["--game"]
        if row is not None:
            current = self.require_listing(row.port, row.id)
            if not current.joinable:
                raise RuntimeError("This server has no open player seat.")
            if (row.round_id, row.rules.map_id, row.rules.mode, row.rules.team) != (
                    current.round_id, current.rules.map_id, current.rules.mode, current.rules.team):
                raise RuntimeError("The round changed. Refresh the list and confirm the map.")
            arguments = [f"--join-local={current.port}", f"--join-round={check_round(current)}"]
        if executable is None:
            executable, = self.binaries("nemisis_game")
        return self.spawn(executable, arguments)

    def host_and_play(self, rules, port=0, difficulty="normal"):
        server, game = self.binaries("nemisis_match_server", "nemisis_game")
        row = self.start(rules, port, server) if difficulty == "normal" else self.start(
            rules, port, server, difficulty=difficulty)
        try:
            self.play(row, game)
        except (RuntimeError, OSError) as exc:
            raise RuntimeError(f"Server is running on {MAPS[row.rules.map_id]}. Game launch: {exc}") from exc
        return row

    def play_map(self, entry):
        executable, = self.binaries("nemisis_game")
        return self.spawn(executable, entry.arguments)

    def console(self, row):
        logs = self.directory.parent / "LocalMatchLogs"
        try:
            with (logs / f"{row.id}.ref").open("rb") as stream:
                name = stream.read(80).decode("ascii")
            if not re.fullmatch(r"server-[A-Za-z0-9_]+\.log", name):
                return ()
            log = logs / name
            with log.open("rb") as stream:
                size = os.fstat(stream.fileno()).st_size
                stream.seek(max(size - 16384, 0))
                if size > 16384:
                    stream.readline(16384)
                return tuple(stream.read(16384).decode("utf-8", errors="replace").splitlines())
        except (OSError, ValueError):
            return ()


def last_round(lines, team):
    """Return only fields emitted by the dedicated server at round end."""
    completed = None
    for line in reversed(lines):
        fields = line.split()
        if not fields:
            continue
        if fields[0] == "MATCH_STATS" and completed is None:
            stats = dict(field.split("=", 1) for field in fields[1:] if "=" in field)
            try:
                completed = float(stats["p95_us"]) / 1000, int(stats["datagrams"])
                if not math.isfinite(completed[0]):
                    completed = None
            except (KeyError, ValueError):
                continue
        if fields[0] == "MATCH_RESULT" and completed and len(fields) == 3 + 20 * team:
            try:
                per_slot = range(3, 3 + 16 * team, 8)
                points = sum(int(fields[index]) for index in per_slot)
                hits = sum(int(fields[index + 3]) for index in per_slot)
                scores = [(int(fields[i]), int(fields[i + 3])) for i in per_slot]
                return points, hits, completed[0], completed[1], scores
            except ValueError:
                break
    return None


def parse_args():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("-Action", "--action", default="menu", type=str.lower,
                        choices=("menu", "start", "list", "stop", "join", "host"))
    parser.add_argument("-Map", "--map", default="outer-facility", type=str.lower, choices=MAPS)
    parser.add_argument("-Mode", "--mode", default="duel", type=str.lower, choices=MODES)
    parser.add_argument("-Team", "--team", default=1, type=int)
    parser.add_argument("-Bots", "--bots", type=int)
    parser.add_argument("-BotDifficulty", "--bot-difficulty", default="normal", type=str.lower,
                        choices=("easy", "normal", "hard"))
    parser.add_argument("-Score", "--score", default=10, type=int)
    parser.add_argument("-Seconds", "--seconds", default=180, type=int)
    parser.add_argument("-Port", "--port", type=int, metavar="0..65535")
    parser.add_argument("-Bin", "--bin", type=Path)
    return parser.parse_args()


def run_command(opts):
    try:
        service = LocalMatch(opts.bin)
        if opts.port is not None and not 0 <= opts.port <= 65535:
            raise ValueError("Choose a UDP port from 0 to 65535.")
        bots = opts.bots if opts.bots is not None else 1
        if opts.action == "list":
            rows = service.listings()
            if not rows:
                print("No local servers online.")
            for row in rows:
                if row.state == "rematch":
                    free = 2 * row.rules.team - row.players
                    availability = f"JOIN ({free} open)" if free else "FULL"
                    print(f"{row.port:5}  {row.rules.map_id:14} {row.rules.mode:4} "
                          f"REMATCH  final {row.blue}:{row.red}  {row.ready}/{row.players} ready  "
                          f"{row.rules.bots} {'bot' if row.rules.bots == 1 else 'bots'}  {availability}")
                    continue
                state = "JOIN" if row.joinable else "FULL" if row.state == "waiting" else row.state.upper()
                print(f"{row.port:5}  {row.rules.map_id:14} {row.rules.mode:4} "
                      f"{row.players}/{row.human_slots} humans  {row.rules.bots} bots  "
                      f"{row.rules.score} points  {row.remaining}s left  {state}")
        elif opts.action in {"stop", "join"}:
            row = service.require_listing(opts.port if opts.port is not None else 27015)
            if opts.action == "stop":
                service.stop(row)
                print(f"OFFLINE {row.port}")
            else:
                service.play(row)
        else:
            rules = Rules(opts.map, opts.mode, opts.team, bots, opts.score, opts.seconds)
            launch = service.host_and_play if opts.action == "host" else service.start
            port = opts.port if opts.port is not None else 27015
            row = launch(rules, port) if opts.bot_difficulty == "normal" else launch(
                rules, port, difficulty=opts.bot_difficulty)
            print(f"ONLINE 127.0.0.1:{row.port}  {rules.map_id} {rules.mode}  {rules.bots} bots")
    except (OSError, ValueError, RuntimeError, ImportError) as exc:
        print(f"Local Match: {exc}", file=sys.stderr)
        return 1
    return 0
