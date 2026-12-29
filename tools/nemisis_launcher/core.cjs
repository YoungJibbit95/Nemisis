const net = require('node:net');
const dgram = require('node:dgram');
const {randomBytes} = require('node:crypto');
const os = require('node:os');
const path = require('node:path');
const fs = require('node:fs');
const { spawn } = require('node:child_process');
const ROOT = path.resolve(__dirname, '../..');
const maps = ['outer-facility', 'dev-range', 'helion', 'nysa', 'aurelia'];
function address(s) {
  const match = /^(\d+\.\d+\.\d+\.\d+)(?::(\d{1,5}))?$/.exec(String(s).trim());
  const port = Number(match?.[2] ?? 27015);
  if (!match || net.isIP(match[1]) !== 4 || port < 1 || port > 65535 || Number(match[1].split('.')[0]) === 0 || Number(match[1].split('.')[0]) >= 224) throw Error('Bitte eine IPv4-Adresse eingeben, optional mit Port, z. B. 192.168.1.20:27015.');
  return `${match[1]}:${port}`;
}
function interfaces() {
  const ips = new Set(['127.0.0.1']);
  for (const entries of Object.values(os.networkInterfaces())) for (const item of entries || []) {
    if ((item.family === 'IPv4' || item.family === 4) && !item.internal && net.isIP(item.address) === 4) ips.add(item.address);
  }
  return [...ips];
}
function integer(value) {
  return typeof value === 'number' || (typeof value === 'string' && /^\d+$/.test(value)) ? Number(value) : NaN;
}

function roundConfig(c) {
  if (!c || !maps.includes(c.map) || !['duel', 'tdm'].includes(c.mode)) throw Error('Karte oder Modus ist ungültig.');
  const [team, bots, score, seconds] = [c.team, c.bots, c.score, c.seconds].map(integer);
  const sizes = c.mode === 'duel' ? [1] : ({helion:[2,6], nysa:[2], aurelia:[2,6]}[c.map] || [1,2,3,4,5,6]);
  if (!sizes.includes(team) || !Number.isInteger(bots) || bots < 0 || bots >= team * 2) throw Error('Teamgröße oder Botanzahl ist für diese Karte ungültig. Mindestens ein Platz muss frei bleiben.');
  if (!Number.isInteger(score) || score < 1 || score > 10000 || !Number.isInteger(seconds) || seconds < 1 || seconds > 3600) throw Error('Bitte 1 bis 10.000 Punkte und 1 bis 3.600 Sekunden wählen.');
  return {map:c.map, mode:c.mode, team, score, seconds, bots};
}

function botConfig(c) {
  if (!['easy','normal','hard'].includes(c.difficulty)) throw Error('Bot-Schwierigkeit ist ungültig.');
  const fill = integer(c.fillAfter ?? 0);
  if (!Number.isInteger(fill) || (fill !== 0 && (fill < 5 || fill > 120))) {
    throw Error('Zum Auffüllen bitte 5 bis 120 Sekunden wählen.');
  }
  return {difficulty:c.difficulty, fillAfter:fill};
}

function seriesConfig(c) {
  if (!Array.isArray(c?.series) || c.series.length < 2 || c.series.length > 64)
    throw Error('Eine Serie benötigt 2 bis 64 Runden.');
  const series = Array.from(c.series, (row, index) => {
    try { return roundConfig(row); }
    catch(e) { throw Error('Runde ' + (index + 1) + ' · ' + e.message); }
  });
  return {series, ...botConfig(c)};
}

const roundFields = r => [r.map, r.mode, r.team, r.score, r.seconds, r.bots];
function validate(c, available = interfaces()) {
  const port = integer(c.port);
  if (!Number.isInteger(port) || port < 0 || port > 65535) throw Error('Bitte einen gültigen Port wählen.');
  if (!available.includes(c.bind)) throw Error('Netzwerkschnittstelle ist nicht mehr verfügbar.');
  const args = ['--bind=' + c.bind, '--match-server=' + port];
  const config = c.series === undefined ? botConfig(c) : seriesConfig(c);
  if (config.series) {
    for (const row of config.series) args.push('--series-round=' + roundFields(row).join(','));
  } else {
    const row = roundConfig(c);
    args.push('--round=' + roundFields(row).slice(0,5).join(','), '--match-bots=' + row.bots);
  }
  args.push('--bot-difficulty=' + config.difficulty);
  if (config.fillAfter) args.push('--fill-after=' + config.fillAfter);
  return args;
}

// Only accept progress and results for the series actually passed to this child.
function seriesUpdate(line, port, rounds, current) {
  const [event, version, reported, runText, indexText, ...data] = line.split(' ');
  if (version !== '1' || reported !== String(port) || !/^[1-9]\d{0,14}$/.test(runText)) return;
  const run = Number(runText), index = Number(indexText);
  if (!Number.isInteger(index) || indexText !== String(index) || index < 1 || index > rounds.length) return;
  const round = rounds[index - 1], next = rounds[index % rounds.length];
  if (event === 'MATCH_SERIES') {
    if (run <= (current?.run ?? 0) || data.length !== 13 ||
        data.join(' ') !== [rounds.length, ...roundFields(round), ...roundFields(next)].join(' ')) return;
    const replay = current?.index === index;
    if (!current && (run !== 1 || index !== 1)) return;
    if (current && !replay && index !== current.index % rounds.length + 1) return;
    return {run, index, count:rounds.length, round, next, replay, results:current?.results ?? []};
  }
  if (event !== 'MATCH_SERIES_RESULT' || current?.run !== run || current.index !== index ||
      data.length !== 3 || !data.slice(0,2).every(s => /^(0|[1-9]\d{0,4})$/.test(s)) ||
      !['0','1'].includes(data[2]) || current.results[0]?.run === run) return;
  const [blue, red, interrupted] = data.map(Number);
  if (Math.max(blue, red) >= round.score + round.team) return;
  const result = {run, index, map:round.map, blue, red, interrupted:!!interrupted};
  return {...current, results:[result, ...current.results].slice(0,64)};
}

// Keep stdout and stderr independent. Drop an oversized line as a whole,
// including any apparent status record contained in its tail.
function records(consume) {
  let partial = '', discard = false;
  return chunk => {
    const parts = chunk.toString().split('\n');
    for (const [index, part] of parts.entries()) {
      if (partial.length + part.length > 512) discard = true;
      if (!discard) partial += part;
      if (index < parts.length - 1) {
        if (!discard && partial) consume(partial.replace(/\r$/, ''));
        partial = '';
        discard = false;
      }
    }
  };
}

function readStatus(line, port) {
  const fields = line.split(' ');
  const [event, version, reported, phase, map, mode, team, humans, ready, bots, left, a, b, fill, level, limit, replaceable] = fields;
  const liveJoin = version === '2';
  const rematch = phase === 'rematch' && liveJoin;
  if (fields.length !== (liveJoin ? 17 : 16) || event !== 'MATCH_STATUS' ||
      (!liveJoin && version !== '1') || reported !== String(port) ||
      (!rematch && !['waiting', 'playing', 'finished'].includes(phase)) || !maps.includes(map) ||
      !['duel', 'tdm'].includes(mode) || !['easy', 'normal', 'hard'].includes(level)) return;
  const raw = [team, humans, ready, bots, left, a, b, fill, limit];
  if (!raw.every(s => /^(0|[1-9]\d{0,4})$/.test(s))) return;
  const [size, players, prepared, computers, remaining, blue, red, countdown, score] = raw.map(Number);
  const capacity = 2 * size;
  const available = rematch ? capacity - players : phase === 'playing' ? computers : 0;
  if (!size || size > 6 || (mode === 'duel' && size !== 1) || prepared > players ||
      computers >= capacity || players + computers > capacity || remaining > 3600 ||
      countdown > 120 || !score || score > 10000 ||
      (rematch && Math.max(blue, red) >= score + size) ||
      (countdown && (phase !== 'waiting' || !players || prepared !== players || players + computers >= capacity)) ||
      (liveJoin && replaceable !== String(available)) ||
      (phase === 'playing' && (players + computers !== capacity || (!liveJoin && prepared !== players)))) return;
  const free = phase === 'waiting' ? capacity - players - computers : Number(replaceable || 0);
  return {phase, map, mode, size, players, prepared, computers, remaining, blue, red, countdown, level, score, free};
}

const joinMessages = {
  connecting: 'Verbinde mit dem Server …',
  handshake: 'Der Server antwortet. Beitritt wird geprüft …',
  loading: 'Dein Platz ist reserviert. Die Karte wird geladen …',
  waiting: 'Du bist in der Lobby. Warte auf die übrigen Spieler.',
  playing: 'Verbunden. Das Match läuft.',
  rematch: 'Runde beendet. Entscheide im Spiel, ob du beim Rückspiel dabei bist.',
  ready: 'Du bist für das Rückspiel bereit.',
  retry: 'Die Lobby antwortet nicht mehr. Der Beitritt wird erneut versucht …',
  reconnecting: 'Verbindung unterbrochen. Dein bisheriger Platz wird wiederhergestellt …',
  changed: 'Die Runde hat gewechselt. Prüfe die neue Karte und tritt erneut bei.',
  full: 'Alle Spielerplätze sind belegt. Warte auf einen freien Platz.',
  busy: 'Die Runde läuft bereits. Tritt in der nächsten Lobby bei.',
  expired: 'Diese Runde ist vorbei. Prüfe die Adresse der nächsten Lobby.',
  incompatible: 'Prüft eure Spielversionen. Spiel, Server und Kartendaten müssen zusammenpassen.',
  'map-error': 'Die Karte konnte nicht geladen werden. Prüfe die installierten Spieldaten.',
  'setup-error': 'Der Beitritt konnte nicht gestartet werden. Prüfe Spieldaten und Netzwerk und versuche es erneut.',
  timeout: 'Keine Antwort. Prüfe IP, Port und ob der Server noch läuft. Vergleicht auch eure Spielversionen.',
  lost: 'Die Verbindung ist abgelaufen. Prüfe die Adresse und tritt erneut bei.',
  left: 'Verbindung getrennt. Du kannst im Spiel erneut beitreten.',
  interrupted: 'Das Match wurde nach einem Verbindungsabbruch beendet.',
  finished: 'Match beendet.'
};

function readJoin(line, destination) {
  const [ip, port] = destination.split(':');
  const numeric = ip.split('.').reduce((value, octet) => value * 256 + Number(octet), 0);
  const prefix = `MATCH_JOIN 1 ${numeric} ${port} `;
  if (!line.startsWith(prefix)) return;
  const phase = line.slice(prefix.length);
  if (!Object.hasOwn(joinMessages, phase)) return;
  const terminal = !['connecting', 'handshake', 'loading', 'waiting', 'playing', 'rematch', 'ready', 'retry', 'reconnecting', 'left'].includes(phase);
  return {phase, message:joinMessages[phase], terminal};
}
function readParty(line, destination) {
  const [ip, port] = destination.split(':');
  const numeric = ip.split('.').reduce((value, octet) => value * 256 + Number(octet), 0);
  const prefix = `MATCH_PARTY 1 ${numeric} ${port} `;
  if (!line.startsWith(prefix)) return;
  const fields = line.slice(prefix.length).split(' ');
  const [map, mode, team, humans, ready, bots] = fields;
  if (fields.length !== 6 || !maps.includes(map) || !['duel','tdm'].includes(mode) ||
      !fields.slice(2).every(s => /^(0|[1-9]\d?)$/.test(s))) return;
  const [size, players, prepared, computers] = [team, humans, ready, bots].map(Number);
  if (!size || size > 6 || (mode === 'duel' && size !== 1) || !players ||
      prepared > players || players + computers > size * 2) return;
  return {map, mode, size, players, prepared, computers};
}
// Read-only game-port ping. Pin the returned 64-bit round as decimal text
// all the way to the game so a JS number never rounds it.
function checkServer(destination) {
  const [host,port] = address(destination).split(':');
  const query = Buffer.alloc(32);
  query.writeUInt32LE(0x4c425909);
  randomBytes(8).copy(query,4);
  if (!query.readBigUInt64LE(4)) query[4] = 1;
  const legacy = Buffer.from(query.subarray(0,20));
  legacy.writeUInt32LE(0x4c425905);
  return new Promise(resolve => {
    const socket = dgram.createSocket('udp4');
    let done = false, old = false;
    function finish(phase, detail = {}) {
      if (done) return;
      done = true;
      clearTimeout(retry);
      clearTimeout(timeout);
      socket.close();
      resolve({phase, message:joinMessages[phase], ...detail});
    }
    const send = packet => socket.send(packet, Number(port), host);
    const retry = setTimeout(() => { send(query); send(legacy); }, 350);
    const timeout = setTimeout(() => finish(old ? 'incompatible' : 'timeout'), 1100);
    socket.on('error', () => finish('timeout'));
    socket.on('message', (p, source) => {
      if (source.address !== host || source.port !== Number(port) || p.length < 20 ||
          !p.subarray(4,12).equals(query.subarray(4,12))) return;
      if (p.length === 20 && p.readUInt32LE() === 0x4c425906) old = true;
      if (p.length !== 32 || p.readUInt32LE() !== 0x4c42590a) return;
      const [map,mode,size,phase,players,computers,ready,free] = p.subarray(12,20);
      const round = p.readBigUInt64LE(24);
      if (!round || !maps[map] || p.readUInt32LE(20) !== (map >= 2 ? 0x4d415408 : 0x4d415407))
        return finish('incompatible');
      if (mode > 1 || phase > 3 || !size || size > 6 || (!mode && size !== 1) ||
          players + computers > size * 2 || ready > players ||
          (phase === 1 && players + computers !== size * 2) ||
          free !== (phase === 3 ? 0 : size * 2 - players - (phase ? 0 : computers))) return;
      const result = {round:String(round), map:maps[map], mode:mode ? 'tdm' : 'duel', size, players, computers, ready, free};
      finish(phase === 3 ? 'expired' : free ? 'open' : 'full', result);
    });
    send(query);
  });
}
function binary(name, folder) {
  const suffix = process.platform === 'win32' ? '.exe' : '';
  const dirs = folder ? [folder] : ['build/playtest-vulkan', '.', 'cmake-build-release', 'cmake-build-dev-vulkan', 'cmake-build-debug', 'build/Release', 'build', 'build/macos-release', 'build/windows-msvc-debug/Debug'].map(d => path.resolve(ROOT,d));
  for (const d of dirs) { const p = path.join(d, name + suffix); if (fs.existsSync(p) && fs.statSync(p).isFile()) return p; }
  throw Error(`${name} wurde nicht gefunden. Bitte den Build-Ordner auswählen.`);
}
function launch(name, args, folder, options = {}) {
  return spawn(binary(name, folder), args, {cwd:ROOT, windowsHide:true, ...options});
}
function runtimeCwd(folder, installed) {
  if (!folder) return ROOT;
  if (installed) return folder;
  const relative = path.relative(ROOT, path.resolve(folder));
  const first = relative.split(path.sep)[0].toLowerCase();
  if ((!relative.startsWith('..') && (first === 'build' || first.startsWith('cmake-build'))) || fs.existsSync(path.join(folder,'CMakeCache.txt'))) return ROOT;
  return fs.existsSync(path.join(folder, 'assets')) && fs.existsSync(path.join(folder, 'configs')) ? folder : ROOT;
}
module.exports = {ROOT, address, interfaces, validate, seriesConfig, seriesUpdate, binary, launch, runtimeCwd, records, readStatus, readJoin, readParty, checkServer, joinMessages};
