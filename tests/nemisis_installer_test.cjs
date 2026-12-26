'use strict';
// No sockets, Electron, credentials, or real game binaries are used here.
const { test, after } = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const os = require('node:os');
const { execFileSync } = require('node:child_process');
const { createHash } = require('node:crypto');
const { checkRelease, install, current, rollback, isNewer } = require('../tools/nemisis_launcher/installer.cjs');

const temp = fs.mkdtempSync(path.join(os.tmpdir(), 'nemisis-installer-'));
const windows = process.platform === 'win32';
process.env.NEMISIS_PYTHON ||= execFileSync(windows ? 'py' : 'python3',
  [...(windows ? ['-3'] : []), '-I', '-c', 'import sys; print(sys.executable)'],
  {encoding: 'utf8', windowsHide: true}).trim();
const calls = [];
globalThis.fetch = async (url, options) => {
  const expected = calls.shift();
  assert.ok(expected, 'unexpected network request');
  assert.equal(String(url), expected.url);
  assert.equal(options.credentials, 'omit');
  assert.equal(options.redirect, expected.url.startsWith('https://api.') ? 'error' : 'manual');
  return expected.response;
};
after(() => {
  fs.rmSync(temp, {recursive:true, force:true});
  assert.deepEqual(calls, []);
});
const asset = 'Nemisis-Windows-x64.zip';
const api = 'https://api.github.com/repos/YoungJibbit95/Nemisis/releases/latest';
const url = version => `https://github.com/YoungJibbit95/Nemisis/releases/download/${version}/${asset}`;
const request = (url, response) => calls.push({url, response});
const fixture = (version, extra = [], omit = '') => execFileSync(process.env.NEMISIS_PYTHON,
  ['-I', '-B', '-c', `
import io, json, stat, sys, zipfile
version, extra, omit = json.loads(sys.argv[1])
output = io.BytesIO()
with zipfile.ZipFile(output, "w", zipfile.ZIP_DEFLATED) as z:
    for name in ["nemisis_game.exe", "nemisis_match_server.exe", "SDL3.dll",
                 "configs/assets/catalog.json", "assets/ui/image.png", "shaders/a.spv"]:
        if name != omit:
            z.writestr(name, version)
    for name, kind in extra:
        entry = zipfile.ZipInfo(name)
        if kind == "link":
            entry.external_attr = (stat.S_IFLNK | 0o777) << 16
        if kind == "junction":
            entry.external_attr = stat.FILE_ATTRIBUTE_REPARSE_POINT
        z.writestr(entry, "unexpected")
sys.stdout.buffer.write(output.getvalue())
`, JSON.stringify([version, extra, omit])], {windowsHide:true});

function offer(version, data, overrides = {}) {
  const digest = 'sha256:' + createHash('sha256').update(data).digest('hex');
  request(api, Response.json({tag_name:version, published_at:'2026-01-01T00:00:00Z',
    assets:[{name:asset, digest, size:data.length, state:'uploaded', ...overrides}]}));
  return checkRelease();
}

async function deploy(root, version, zip = fixture(version)) {
  const release = await offer(version, zip);
  request(url(version), new Response(zip));
  return install(root, release);
}

test('stable GitHub metadata only, no arbitrary URLs or caller-provided hashes', async () => {
  request(api, new Response(null, {status:404}));
  assert.equal(await checkRelease(), null);
  request(api, new Response(null, {status:403}));
  await assert.rejects(checkRelease(), /HTTP 403/);
  for (const overrides of [{name:'other.zip'}, {digest:null}, {digest:'sha256:abc'}, {size:0},
    {state:'uploading'}, {size:2 ** 31 + 1}]) {
    await assert.rejects(offer('v1', Buffer.from('abc'), overrides), /release|SHA-256/);
  }
  await assert.rejects(offer('../test', Buffer.from('abc')), /release/);
  const release = await offer('v1', Buffer.from('abc'));
  assert.ok(Object.isFrozen(release));
  await assert.rejects(install(temp, {...release}), /Check for/);
  for (const location of ['https://unrelated.invalid/update', 'http://release-assets.githubusercontent.com/a']) {
    request(url('v1'), new Response(null, {status:302, headers:{location}}));
    await assert.rejects(install(temp, release), /redirect/);
  }
});

test('version ordering, equal content and named build dates', () => {
  assert.ok(isNewer({version:'v1.10.0'}, {version:'v1.9.9'}));
  assert.ok(!isNewer({version:'1.0'}, {version:'v1'}));
  assert.ok(!isNewer({version:'v1.0.0', published:3}, {version:'v2.0.1', published:1}));
  assert.ok(!isNewer({version:'v2', digest:'x'}, {version:'v1', digest:'x'}));
  assert.ok(isNewer({version:'release-B', published:2}, {version:'release-A', published:1}));
  assert.ok(!isNewer(null, null));
});

test('first install, progress, offline discovery, update, user preferences and atomic rollback', async () => {
  const root = path.join(temp, 'Spiele mit ä & Leerzeichen', 'Disk');
  assert.equal(await current(root), null);
  assert.ok(!fs.existsSync(root));
  const zip = fixture('first');
  const release = await offer('v1.9', zip);
  const location = 'https://release-assets.githubusercontent.com/github-production-release-asset/a';
  request(url(release.version), new Response(null, {status:302, headers:{location}}));
  request(location, new Response(zip));
  const progress = [];
  const old = await install(root, release, p => progress.push(p));
  assert.deepEqual(progress.filter(p => p.total === p.received).map(p => p.phase),
    ['download', 'verify', 'extract', 'activate']);
  assert.deepEqual(await current(root), old);
  assert.equal(old.canRollback, false);
  await assert.rejects(rollback(root), /previous/);
  await assert.rejects(install(root, release), /already installed/);
  const prefs = 'configs/user/nemisis_user.json';
  const settings = path.join(old.directory, prefs);
  fs.mkdirSync(path.dirname(settings));
  fs.writeFileSync(settings, '{"volume":0.2}');
  const next = await deploy(root, 'v1.10');
  assert.notEqual(old.directory, next.directory);
  assert.equal(next.canRollback, true);
  assert.equal(fs.readFileSync(path.join(next.directory, prefs), 'utf8'), '{"volume":0.2}');
  fs.writeFileSync(path.join(next.directory, prefs), '{"volume":0.9}');
  assert.equal(fs.readFileSync(settings, 'utf8'), '{"volume":0.2}');
  assert.equal(fs.readFileSync(path.join(old.directory, 'nemisis_game.exe'), 'utf8'), 'first');
  assert.equal((await rollback(root)).directory, old.directory);
  assert.equal((await current(root)).version, old.version);
  assert.equal((await rollback(root)).directory, next.directory);
  fs.writeFileSync(path.join(next.directory, 'SDL3.dll'), 'corrupt');
  const recovered = await current(root);
  assert.equal(recovered.recovered, true);
  assert.equal(recovered.directory, old.directory);
  assert.equal((await rollback(root)).directory, old.directory);
});

test('failed transfer or invalid ZIP never alters an active installation', async () => {
  const root = path.join(temp, 'Updates');
  const original = await deploy(root, 'v1');
  const zip = fixture('v2');
  const release = await offer('v2', zip);
  const wrongHash = Buffer.from(zip);
  wrongHash[0] ^= 1;
  for (const data of [zip.subarray(0, -1), Buffer.concat([zip, zip]), wrongHash]) {
    request(url('v2'), new Response(data));
    await assert.rejects(install(root, release), /size|SHA-256/);
    assert.deepEqual(await current(root), original);
  }
  request(url('v2'), new Response(zip, {headers:{'content-length':'8'}}));
  await assert.rejects(install(root, release), /size/);
  await assert.rejects(deploy(root, 'v2', Buffer.from('bad zip')), /zip/i);
  for (const missing of ['nemisis_game.exe', 'nemisis_match_server.exe', 'SDL3.dll',
    'configs/assets/catalog.json', 'assets/ui/image.png']) {
    await assert.rejects(deploy(root, 'v2', fixture('v2', [], missing)), /Missing/);
  }
  assert.deepEqual(await current(root), original);
  assert.deepEqual(fs.readdirSync(path.join(root, 'Nemisis')).sort(),
    ['.nemisis-owner', 'active.json', path.basename(original.directory)].sort());
});

test('a concurrent reader sees only the old version and a second writer cannot swap it', async () => {
  const root = path.join(temp, 'Concurrent');
  await deploy(root, 'v1');
  const active = await deploy(root, 'v2');
  const zip = fixture('v3');
  const release = await offer('v3', zip);
  let pipe, started;
  const receiving = new Promise(resolve => { started = resolve; });
  const stream = new ReadableStream({ start(controller) { pipe = controller; } });
  request(url('v3'), new Response(stream));
  const pending = install(root, release, p => { if (p.phase === 'download') started(); });
  await Promise.race([receiving, pending]);
  try {
    assert.deepEqual(await current(root), active);
    await assert.rejects(rollback(root), /in progress/);
  } finally {
    pipe.enqueue(zip);
    pipe.close();
    await pending;
  }
  assert.equal((await current(root)).version, 'v3');
  const metadata = path.join(root, 'Nemisis', 'active.json');
  const state = JSON.parse(fs.readFileSync(metadata, 'utf8'));
  state.active.id = '../escape';
  fs.writeFileSync(metadata, JSON.stringify(state));
  const safe = await current(root);
  assert.equal(safe.recovered, true);
  assert.equal(safe.directory, active.directory);
});

test('unsafe and duplicate paths, ZIP links and user settings in a package are refused', async () => {
  const root = path.join(temp, 'Unsafe');
  for (const [name, kind = 'file'] of [['../escape'], ['/absolute'], ['C:/escape'], ['..\\foo'],
    ['assets/a:stream'], ['con.txt'], ['assets/LPT¹.dat'], ['trailing.'], ['assets//item'],
    ['link', 'link'], ['junction', 'junction'], ['NEMISIS_GAME.EXE'], ['configs/user/nemisis_user.json']]) {
    await assert.rejects(deploy(root, 'v1', fixture('v1', [[name, kind]])), /Unsafe|Duplicate|Unexpected/);
    assert.equal(await current(root), null);
  }
});

test('unmanaged folders and junctions are never adopted or written through', async () => {
  const root = path.join(temp, 'Foreign');
  const foreign = path.join(root, 'Nemisis');
  fs.mkdirSync(foreign, {recursive:true});
  fs.writeFileSync(path.join(foreign, 'save'), 'safe');
  const release = await offer('v1', fixture('v1'));
  await assert.rejects(install(root, release), /another installation/);
  assert.deepEqual(fs.readdirSync(foreign), ['save']);
  const link = path.join(temp, 'Alias');
  fs.symlinkSync(foreign, link, windows ? 'junction' : 'dir');
  await assert.rejects(install(link, release), /Unexpected link/);
  await assert.rejects(install('relative', release), /absolute/);
  assert.equal(fs.readFileSync(path.join(foreign, 'save'), 'utf8'), 'safe');
});
