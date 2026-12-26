'use strict';

// Keep release selection and the download in the main process. The renderer
// receives a summary only and cannot choose a URL, a digest or a local ZIP.
const path = require('node:path');
const { spawn } = require('node:child_process');
const { createInterface } = require('node:readline');
const { pipeline } = require('node:stream/promises');

const repo = 'YoungJibbit95/Nemisis';
const assetName = 'Nemisis-Windows-x64.zip';
const releases = new WeakSet();

async function checkRelease() {
  const response = await fetch(`https://api.github.com/repos/${repo}/releases/latest`, {
    headers: { Accept: 'application/vnd.github+json', 'User-Agent': 'Nemisis-Launcher' },
    redirect: 'error', credentials: 'omit', signal: AbortSignal.timeout(20000)
  });
  if (response.status !== 200) {
    await response.body?.cancel();
    if (response.status === 404) return null;
    throw Error(`GitHub release check failed (HTTP ${response.status}).`);
  }
  const data = await response.json();
  const version = data.tag_name;
  const matches = data.assets?.filter(asset => asset.name === assetName);
  if (data.draft || data.prerelease || typeof version !== 'string' ||
      !/^[a-zA-Z0-9][a-zA-Z0-9.+_-]{0,127}$/.test(version) || matches?.length !== 1) {
    throw Error(`No usable stable release with ${assetName}.`);
  }
  const { size, digest, state } = matches[0];
  if (state !== 'uploaded' || !Number.isSafeInteger(size) || size <= 0 || size > 2 ** 31 ||
      typeof digest !== 'string' || !/^sha256:[a-f0-9]{64}$/i.test(digest)) {
    throw Error('GitHub did not provide a complete Windows package with size and SHA-256.');
  }
  const release = Object.freeze({version, size, digest: digest.toLowerCase(), published: Date.parse(data.published_at) || 0});
  releases.add(release);
  return release;
}

function isNewer(release, installed) {
  if (!release) return false;
  if (!installed) return true;
  if (release.version === installed.version || (release.digest && release.digest === installed.digest)) return false;
  // Compare numeric release tags by component. For named builds use the
  // publication order from GitHub, never a lexical tag comparison.
  const parts = version => /^(?:v|r)?(\d+(?:\.\d+)*)(?:\+[\w.-]+)?$/i.exec(version)?.[1].split('.');
  const next = parts(release.version), active = parts(installed.version);
  if (next && active) {
    for (let i = 0; i < Math.max(next.length, active.length); ++i) {
      const a = BigInt(next[i] || 0), b = BigInt(active[i] || 0);
      if (a !== b) return a > b;
    }
    return false;
  }
  return release.published > installed.published;
}

async function download(release) {
  let url = new URL(`https://github.com/${repo}/releases/download/${encodeURIComponent(release.version)}/${assetName}`);
  const signal = AbortSignal.timeout(60 * 60 * 1000);
  for (let i = 0; i < 4; ++i) {
    const response = await fetch(url, {redirect:'manual', credentials:'omit', signal,
      headers: {'Accept-Encoding':'identity', 'User-Agent':'Nemisis-Launcher'}});
    if (response.status === 200) {
      const length = response.headers.get('content-length');
      if (response.body && (length === null || Number(length) === release.size)) return response.body;
      await response.body?.cancel();
      throw Error('The package size does not match GitHub.');
    }
    await response.body?.cancel();
    const location = response.headers.get('location');
    if (![301, 302, 303, 307, 308].includes(response.status) || !location) {
      throw Error(`GitHub download failed (HTTP ${response.status}).`);
    }
    url = new URL(location, url);
    if (!['https://release-assets.githubusercontent.com', 'https://objects.githubusercontent.com'].includes(url.origin)
        || url.username || url.password) throw Error('Unexpected GitHub download redirect.');
  }
  throw Error('Too many GitHub download redirects.');
}

// Python is the same isolated interpreter that started Electron. Send the
// ZIP via a backpressured pipe so no multi-GB buffers enter the UI process.
async function run(action, root, options = {}, progress, body) {
  const python = process.env.NEMISIS_PYTHON;
  if (!python || !path.isAbsolute(python)) throw Error('Start Nemisis via the Python launcher.');
  const child = spawn(python, ['-I', '-B', path.join(__dirname, 'installer.py'), action, root, JSON.stringify(options)],
    { windowsHide: true, stdio: ['pipe', 'pipe', 'pipe'] });
  const done = new Promise((resolve, reject) => {
    let result, error = '';
    child.stderr.setEncoding('utf8').on('data', chunk => { error = (error + chunk).slice(-2000); });
    createInterface({input: child.stdout}).on('line', line => {
      try {
        const message = JSON.parse(line);
        if (message.phase) progress?.(message);
        else result = message.result;
      } catch (e) { reject(e); child.kill(); }
    });
    child.once('error', reject);
    child.once('close', code => {
      if (code === 0 && result !== undefined) resolve(result);
      else reject(Error(error.trim() || 'The installer stopped before completing the operation.'));
    });
  });
  if (!body) {
    child.stdin.end();
    return done;
  }
  const [operation, transfer] = await Promise.allSettled([done, pipeline(body, child.stdin)]);
  if (operation.status === 'rejected') throw operation.reason;
  if (transfer.status === 'rejected') throw transfer.reason;
  return operation.value;
}

const current = root => run('current', root);
const rollback = root => run('rollback', root);

async function install(root, release, progress) {
  if (!releases.has(release)) throw Error('Check for a GitHub release before installing.');
  const active = await current(root);
  if (!isNewer(release, active)) throw Error('This release is already installed or older.');
  return run('install', root, { release, expected: active?.id || null }, progress, await download(release));
}

module.exports = { checkRelease, install, current, rollback, isNewer };
