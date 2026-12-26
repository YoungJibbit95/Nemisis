const net = require('node:net');
const os = require('node:os');
const path = require('node:path');
const fs = require('node:fs');
const { spawn } = require('node:child_process');
const ROOT = path.resolve(__dirname, '../..');
const maps = ['outer-facility', 'dev-range', 'helion', 'nysa', 'aurelia'];
function address(s) {
  const match = /^(\d+\.\d+\.\d+\.\d+):(\d{1,5})$/.exec(String(s).trim());
  if (!match || net.isIP(match[1]) !== 4 || Number(match[2]) < 1 || Number(match[2]) > 65535 || Number(match[1].split('.')[0]) === 0 || Number(match[1].split('.')[0]) >= 224) throw Error('Bitte eine erreichbare IPv4-Adresse mit Port eingeben, z. B. 192.168.1.20:27015.');
  return `${match[1]}:${Number(match[2])}`;
}
function interfaces() {
  const ips = new Set(['127.0.0.1']);
  for (const entries of Object.values(os.networkInterfaces())) for (const item of entries || []) {
    if ((item.family === 'IPv4' || item.family === 4) && !item.internal && net.isIP(item.address) === 4) ips.add(item.address);
  }
  return [...ips];
}
function validate(c, available = interfaces()) {
  if (!maps.includes(c.map) || !['duel', 'tdm'].includes(c.mode)) throw Error('Karte oder Modus ist ungültig.');
  const team = Number(c.team), bots = Number(c.bots), score = Number(c.score), seconds = Number(c.seconds), port = Number(c.port);
  const sizes = c.mode === 'duel' ? [1] : ({helion:[2,6], nysa:[2], aurelia:[2]}[c.map] || [1,2,3,4,5,6]);
  if (!sizes.includes(team) || !Number.isInteger(bots) || bots < 0 || bots >= team * 2) throw Error('Teamgröße oder Botanzahl ist für diese Karte ungültig. Mindestens ein Platz muss frei bleiben.');
  if (!Number.isInteger(score) || score < 1 || score > 10000 || !Number.isInteger(seconds) || seconds < 1 || seconds > 3600 || !Number.isInteger(port) || port < 0 || port > 65535) throw Error('Bitte gültige Werte für Punkte, Zeit und Port eingeben.');
  if (!available.includes(c.bind)) throw Error('Netzwerkschnittstelle ist nicht mehr verfügbar.');
  if (!['easy','normal','hard'].includes(c.difficulty)) throw Error('Bot-Schwierigkeit ist ungültig.');
  return [`--bind=${c.bind}`, `--match-server=${port}`, `--round=${c.map},${c.mode},${team},${score},${seconds}`, `--match-bots=${bots}`, `--bot-difficulty=${c.difficulty}`];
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
module.exports = {ROOT, address, interfaces, validate, binary, launch, runtimeCwd};
