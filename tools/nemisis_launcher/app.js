'use strict';
const $ = id => document.getElementById(id);
let state;
async function call(op,arg) { try { $('notice').textContent=''; return await window.nemisis.call(op,arg); } catch(e) { $('notice').textContent=String(e.message || e).replace(/^Error invoking remote method '[^']+': Error: /,''); return null; } }
function view(id) { document.body.dataset.view=id; window.scrollTo(0,0); document.querySelectorAll('.view').forEach(el=>el.hidden=el.id!==id); document.querySelectorAll('.nav').forEach(el=>{el.classList.toggle('active',el.dataset.view===id);el.setAttribute('aria-current',el.dataset.view===id?'page':'false');}); $('title').textContent=({home:'Startseite',servers:'Serverliste',server:'Serververwaltung',account:'Account',install:'Installation & Updates'})[id];$('installation').textContent=id==='install'?'Zur Startseite':'Installation & Updates';$('installation').dataset.target=id==='install'?'home':'install'; }
document.querySelectorAll('[data-view]').forEach(el=>el.addEventListener('click',()=>view(el.dataset.view)));
document.querySelectorAll('[data-go]').forEach(el=>el.addEventListener('click',()=>view(el.dataset.go)));
document.querySelectorAll('.scene-choice').forEach(el=>el.addEventListener('click',()=>{document.querySelector('.hero').dataset.scene=el.dataset.scene;document.querySelectorAll('.scene-choice').forEach(item=>{const selected=item===el;item.classList.toggle('selected',selected);item.setAttribute('aria-pressed',String(selected));});}));
let unavailable = {};
let managed = {};
const savedRows = new Map();

function refreshDirectJoin() {
  const raw = $('address').value.trim();
  const address = raw.includes(':') ? raw : raw + ':27015';
  const blocked = unavailable[address];
  const locked = address === managed.address && (managed.state !== 'online' || !managed.match?.free);
  $('join-direct').disabled = Boolean(locked);
  $('join-direct').title = locked ? managed.message : blocked?.message || '';
  $('join-direct').textContent = blocked ? 'Erneut versuchen' : 'Beitreten';
}
$('address').addEventListener('input', refreshDirectJoin);

function refreshAvailability() {
  refreshDirectJoin();
  const localBlock = unavailable[managed.address];
  $('test').disabled = managed.state !== 'online' || !managed.match?.free;
  if (localBlock && managed.state === 'online') $('server-message').textContent = localBlock.message;
  for (const [address, row] of savedRows) {
    const local = managed.address === address;
    const match = local && managed.state === 'online' ? managed.match : null;
    const locked = local && !match?.free;
    const reason = locked ? managed.message : unavailable[address]?.message;
    row.join.disabled = locked;
    row.join.textContent = !locked && reason ? 'Erneut versuchen' : 'Beitreten';
    const details = match ? [mapTitles[match.map], modeLabel(match)] : [];
    if (match?.free) details.push(match.free === 1 ? '1 Spielerplatz frei' : match.free + ' Spielerplätze frei');
    if (reason) details.push(reason);
    row.note.textContent = details.join(' · ');
  }
}
window.nemisis.onBlocks(blocks => {
  unavailable = blocks;
  if (managed.state) serverStatus(managed);
});

function renderServers() {
  const target = $('saved');
  target.replaceChildren();
  savedRows.clear();
  if (!state.data.servers.length) {
    target.textContent = 'Noch keine Server gespeichert.';
    return;
  }
  for (const s of state.data.servers) {
    const row = document.createElement('div');
    row.className = 'serverrow';
    const info = document.createElement('div');
    const name = document.createElement('strong');
    const addr = document.createElement('small');
    const note = document.createElement('small');
    name.textContent = s.name;
    addr.textContent = s.address;
    note.className = 'connection-note';
    info.append(name, addr, note);
    const join = document.createElement('button');
    join.textContent = 'Beitreten';
    join.className = 'primary';
    join.addEventListener('click', () => call('join', s.address));
    const remove = document.createElement('button');
    remove.textContent = 'Entfernen';
    remove.setAttribute('aria-label', s.name + ' entfernen');
    remove.addEventListener('click', async () => {
      const result = await call('remove-server', s.address);
      if (result) {
        state.data = result;
        renderServers();
      }
    });
    row.append(info, join, remove);
    target.append(row);
    savedRows.set(s.address, {join, note});
  }
  refreshAvailability();
}
function joinStatus(status) {
  if (!status) {
    $('join-feedback').hidden = true;
    return;
  }
  $('join-feedback').hidden = false;
  const failed = !['checking','starting','connecting','handshake','loading','waiting','playing','rematch','ready','finished','left','closed','retry','reconnecting','unknown'].includes(status.phase);
  $('join-feedback').dataset.warning = failed;
  $('join-destination').textContent = status.destination;
  const m = status.party;
  const vote = managed.series && status.destination === managed.address && ['rematch','ready'].includes(status.phase);
  const message = !vote ? status.message : status.phase === 'ready'
    ? 'Du hast abgestimmt.' : 'Wähle im Spiel die nächste Runde oder ein Rückspiel.';
  $('join-message').textContent = message + (m ? ' ' + mapTitles[m.map] + ' · ' + modeLabel(m) +
    ' · ' + m.players + ' Spieler · ' + (vote ? '' : m.prepared + ' bereit · ') +
    m.computers + (m.computers === 1 ? ' Bot' : ' Bots') : '');
  if (failed) {
    view('servers');
    $('address').value = status.destination;
    refreshDirectJoin();
  }
}
$('dismiss-join').onclick = () => { $('join-feedback').hidden = true; };

const mapTitles = {'outer-facility':'Outer Facility', 'dev-range':'Dev Range', nysa:'Nysa-3', helion:'Helion', aurelia:'Aurelia'};
const levels = {easy:'Leicht', normal:'Normal', hard:'Schwer'};
function modeLabel(m) {
  return (m.mode === 'duel' ? 'Duell' : 'Team Deathmatch') + ' · ' + m.size + ' gegen ' + m.size;
}

function seriesStatus(series, online) {
  $('series-live').hidden = !series || !online;
  $('series-history').hidden = !series?.results.length;
  if (!series) return;
  $('series-position').textContent = 'Runde ' + series.index + ' von ' + series.count + ' · Partie ' +
    series.run + (series.replay ? ' (Rückspiel)' : '');
  $('series-upcoming').textContent = 'Nächste Runde · ' + roundTitle(series.next) + ' · ' + roundLimits(series.next);
  const list = $('series-results');
  const signature = (managed.address || '') + '/' + (series.results[0]?.run || 0);
  if (list.dataset.latest === signature) return;
  list.dataset.latest = signature;
  list.replaceChildren(...series.results.map(r => {
    const item = document.createElement('li');
    const label = document.createElement('span');
    const score = document.createElement('strong');
    label.textContent = 'Partie ' + r.run + ' · ' + mapTitles[r.map];
    score.textContent = (r.interrupted ? 'Abgebrochen · ' : '') + r.blue + ' : ' + r.red;
    if (r.interrupted) item.className = 'interrupted';
    item.append(label, score);
    return item;
  }));
}

function serverStatus(s) {
  const active = ['starting','online','stopping'].includes(s.state);
  const online = s.state === 'online';
  const m = s.match;
  $('server-heading').textContent = active ? 'Dein Server' : 'Match konfigurieren';
  $('server-config').hidden = active;
  $('start').disabled = active;
  $('start').hidden = active;
  $('stop').disabled = !active || s.state === 'stopping';
  if ($('server-message').textContent !== s.message) $('server-message').textContent = s.message;
  $('share').hidden = !online;
  if ($('online-address').value !== (s.address || '')) $('online-address').value = s.address || '';
  $('copy').disabled = !online;
  managed = s;
  if (s.savedSeries) {
    lastSeries = s.savedSeries;
    $('series-load').hidden = false;
  }
  seriesStatus(s.series, online);
  refreshAvailability();
  $('match-details').hidden = !m;
  if (!online) return;
  $('share-hint').textContent = s.address.startsWith('127.')
    ? 'Nur auf diesem Rechner erreichbar. Für Freunde den Server mit einer Netzwerkadresse neu starten.'
    : 'Im selben Netz die Adresse in der Serverliste einfügen. Die Erreichbarkeit hängt vom Netzwerk ab.';
  if (!m) return;
  $('match-map').textContent = mapTitles[m.map];
  $('match-mode').textContent = modeLabel(m);
  $('match-score').textContent = m.blue + ' : ' + m.red;
  const rematch = m.phase === 'rematch';
  const seconds = String(m.remaining % 60).padStart(2, '0');
  $('match-clock').textContent = rematch ? 'Endstand' : Math.floor(m.remaining / 60) + ':' + seconds + ' · Ziel ' + m.score;
  const capacity = m.size * 2;
  const meter = $('roster-meter');
  const signature = [capacity,m.players,m.computers,rematch ? m.prepared : ''].join('/');
  if (meter.dataset.counts !== signature) {
    meter.dataset.counts = signature;
    meter.replaceChildren(...Array.from({length:capacity}, (_,i) => {
      const bar = document.createElement('span');
      if (i < m.players) bar.className = rematch && i >= m.prepared ? 'pending' : 'person';
      else bar.className = i < m.players + m.computers ? 'bot' : '';
      return bar;
    }));
  }
  const voting = rematch && s.series;
  $('match-roster').textContent = m.players + ' Spieler · ' + (voting ? '' : m.prepared + ' bereit · ') +
    m.computers + (m.computers === 1 ? ' Bot' : ' Bots') + (m.computers ? ' (' + levels[m.level] + ')' : '');
  if (voting) {
    $('match-countdown').textContent = m.players > 2 * s.series.next.team
      ? 'Für die nächste Runde sind zu viele Spieler verbunden. Ihr könnt diese Runde wiederholen.'
      : m.prepared + ' von ' + m.players + ' für dieselbe Option. Für den Start braucht ihr Einstimmigkeit.';
    return;
  }
  if (rematch) {
    const pending = m.players - m.prepared;
    $('match-countdown').textContent = !m.players ? 'Warte auf Spieler.' : !pending ? 'Alle anwesenden Spieler sind bereit.' :
      pending === 1 ? 'Eine Zusage steht noch aus.' : pending + ' Zusagen stehen noch aus.';
    return;
  }
  const loading = m.players - m.prepared;
  $('match-countdown').textContent = loading ? (loading === 1 ? '1 Spieler lädt die Karte.' : loading + ' Spieler laden die Karte.') :
    m.countdown ? 'Freie Plätze werden in ' + m.countdown + ' s mit Bots besetzt.' : '';
}

function seatHint() {
  $('fill-disabled').textContent = rounds.length ? 'Aus · nur zum Serienstart warten' : 'Aus · auf alle Spieler warten';
  if (rounds.length) {
    const first = rounds[0];
    const needed = 2 * Number(first.team) - Number(first.bots);
    const firstStart = needed === 1 ? 'Die Serie startet mit dir.' : 'Zum Serienstart müssen ' + needed + ' Spieler bereit sein.';
    $('seat-hint').textContent = Number($('fillAfter').value)
      ? 'Sind alle Anwesenden bereit, füllen Bots nach der Wartezeit freie Plätze. Das gilt auch beim Rundenwechsel.'
      : firstStart + ' Beim Wechsel zur nächsten Runde und beim Rückspiel übernehmen Bots freie Plätze.';
    return;
  }
  const count = 2 * Number($('team').value) - Number($('bots').value);
  let hint = count === 1 ? 'Die Runde startet mit dir.' : 'Zum Start werden ' + count + ' Spieler benötigt.';
  if (Number($('bots').value)) hint += ' Freunde können im laufenden Match Botplätze übernehmen.';
  if (Number($('fillAfter').value)) hint += ' Timer ab Spielbereitschaft. Bots ersetzen auch Spieler nach einem Verbindungsausfall.';
  $('seat-hint').textContent = hint;
}
$('fillAfter').addEventListener('change', seatHint);
$('bots').addEventListener('input', seatHint);
$('join-direct').onclick = () => call('join', $('address').value.trim());
function teams() {const map=$('map').value, mode=$('mode').value;const sizes=mode==='duel'?[1]:({helion:[2,6],nysa:[2],aurelia:[2,6]}[map]||[1,2,3,4,5,6]);const old=Number($('team').value);$('team').replaceChildren(...sizes.map(v=>new Option(`${v} gegen ${v}`,String(v))));$('team').value=String(sizes.includes(old)?old:sizes[0]);bots();}
function bots() {const max=Number($('team').value)*2-1;$('bots').max=max;if(Number($('bots').value)>max)$('bots').value=max;seatHint();}
$('map').addEventListener('change',teams);$('mode').addEventListener('change',teams);$('team').addEventListener('change',bots);

// Keep one set of rule inputs. A selected round is edited in place, while
// the host port, interface, bot difficulty and fill policy apply to the series.
const ruleFields = ['map','mode','team','bots','score','seconds'];
let rounds = [], selectedRound = 0, lastSeries;
const readRound = () => Object.fromEntries(ruleFields.map(id => [id, $(id).value]));
const roundTitle = r => mapTitles[r.map] + ' · ' + (r.mode === 'duel' ? 'Duell' : 'TDM ' + r.team + 'v' + r.team);
const roundLimits = r => r.score + ' Pkt. · ' + r.seconds + ' s · ' + r.bots + (Number(r.bots) === 1 ? ' Bot' : ' Bots');
function showRound(index) {
  selectedRound = index;
  const row = rounds[index];
  if (row) {
    $('map').value = row.map;
    $('mode').value = row.mode;
    teams();
    for (const id of ['team','bots','score','seconds']) $(id).value = String(row[id]);
    bots();
  }
  if (rounds.length === 1) rounds = [];
  renderSeries();
}
function rememberRound() {
  if (!rounds.length) return;
  $('series-feedback').textContent = '';
  rounds[selectedRound] = readRound();
  seatHint();
  const row = $('series-rows').children[selectedRound];
  row.children[0].textContent = (selectedRound + 1) + ' · ' + roundTitle(rounds[selectedRound]);
  row.children[1].textContent = roundLimits(rounds[selectedRound]);
}
function validRound() {
  return ruleFields.every(id => $(id).reportValidity());
}
function renderSeries() {
  const count = rounds.length;
  seatHint();
  $('series-feedback').textContent = '';
  $('series-title').textContent = count ? 'Serie · ' + count + ' Runden' : 'Einzelrunde';
  $('series-load').hidden = !lastSeries;
  $('series-editor').hidden = $('series-save').hidden = !count;
  $('series-add').disabled = count >= 64;
  $('series-prev').disabled = selectedRound === 0;
  $('series-next').disabled = selectedRound >= count - 1;
  $('series-selected').textContent = 'Runde ' + (selectedRound + 1) + ' bearbeiten';
  $('series-rows').replaceChildren(...rounds.map((row,index) => {
    const button = document.createElement('button');
    button.type = 'button';
    button.setAttribute('aria-pressed',String(index === selectedRound));
    const title = document.createElement('strong'), limits = document.createElement('small');
    title.textContent = (index + 1) + ' · ' + roundTitle(row);
    limits.textContent = roundLimits(row);
    button.append(title,limits);
    button.onclick = () => {
      if (!validRound()) return;
      rememberRound();
      showRound(index);
      $('series-rows').children[index].focus();
    };
    return button;
  }));
  const selected = $('series-rows').children[selectedRound];
  if (selected) selected.scrollIntoView({block:'nearest'});
}
function moveRound(offset) {
  if (!validRound()) return;
  rememberRound();
  const to = selectedRound + offset;
  rounds.splice(to,0,rounds.splice(selectedRound,1)[0]);
  showRound(to);
}
$('setup').addEventListener('input',rememberRound);
$('setup').addEventListener('change',rememberRound);
$('series-add').onclick = () => {
  if (!validRound() || rounds.length >= 64) return;
  rememberRound();
  if (!rounds.length) rounds.push(readRound());
  rounds.push(readRound());
  showRound(rounds.length - 1);
};
$('series-prev').onclick = () => moveRound(-1);
$('series-next').onclick = () => moveRound(1);
$('series-remove').onclick = () => {
  rounds.splice(selectedRound,1);
  showRound(Math.min(selectedRound, rounds.length - 1));
};
$('series-load').onclick = () => {
  rounds = lastSeries.series.map(row => ({...row}));
  $('difficulty').value = lastSeries.difficulty;
  $('fillAfter').value = String(lastSeries.fillAfter);
  if ($('fillAfter').value === '') {
    $('fillAfter').add(new Option('Nach ' + lastSeries.fillAfter + ' Sekunden', String(lastSeries.fillAfter)));
    $('fillAfter').value = String(lastSeries.fillAfter);
  }
  showRound(0);
};
function hostConfig() {
  rememberRound();
  const c = readRound();
  for (const id of ['difficulty','port','bind','fillAfter']) c[id] = $(id).value;
  if (rounds.length) c.series = rounds;
  return c;
}
$('series-save').onclick = async () => {
  if (!validRound()) return;
  const saved = await call('save-series',hostConfig());
  if (saved) {
    lastSeries = saved;
    $('series-load').hidden = false;
    $('series-feedback').textContent = 'Serie gespeichert.';
  }
};
$('add').addEventListener('submit',async e=>{e.preventDefault();const result=await call('save-server',{name:$('name').value,address:$('address').value});if(result){state.data=result;e.target.reset();renderServers();}});
$('setup').addEventListener('submit',async e=>{
  e.preventDefault();
  const result = await call('start',hostConfig());
  if (result) serverStatus(result);
});
$('stop').onclick=()=>call('stop');$('copy').onclick=async()=>{if(await call('copy',$('online-address').value)) $('notice').textContent='Adresse in die Zwischenablage kopiert.';};$('test').onclick=()=>call('join',$('online-address').value);$('play').onclick=()=>call('play');$('legacy').onclick=()=>call('legacy');$('installation').onclick=()=>view($('installation').dataset.target||'install');$('folder').onclick=async()=>{const result=await call('folder');if(result){state.data=result;installState();if(result.configured)view('home');}};
function installState(){ $('install-path').textContent=state.data.installRoot || 'Noch kein Installationsort gewählt.'; $('install-version').textContent=state.data.source==='installed'&&state.installed ? `Installiert: ${state.installed.version}` : state.data.folder ? `Vorhandenes Spiel: ${state.data.folder}` : 'Noch keine Installation ausgewählt.'; $('rollback').disabled=!(state.installed && state.installed.canRollback); $('install-release').textContent=state.installed?'Update installieren':'Spiel installieren'; }
function installBusy(busy){for(const id of ['install-root','check-release','install-release','rollback','folder'])$(id).disabled=busy;if(!busy){$('install-release').disabled=!(state.release && state.release.newer && state.data.installRoot);$('rollback').disabled=!(state.installed && state.installed.canRollback);}}
$('install-root').onclick=async()=>{const result=await call('install-root');if(result){state.data=result.data;state.installed=result.installed;state.release=null;installState();$('release-status').textContent='Suche nach Updates, um die verfügbare Version zu prüfen.';installBusy(false);}};
$('check-release').onclick=async()=>{installBusy(true);$('release-status').textContent='Suche nach einer veröffentlichten Version …';const result=await call('check-release');state.release=result;$('release-status').textContent=result ? `${result.version} · ${(result.size/1048576).toFixed(1)} MiB${result.newer?' · verfügbar':' · bereits installiert'}` : $('notice').textContent ? 'Die Suche ist fehlgeschlagen.' : 'Auf GitHub ist noch keine Spielversion veröffentlicht.';installBusy(false);};
$('install-release').onclick=async()=>{installBusy(true);$('install-progress').hidden=false;$('install-progress').value=0;const result=await call('install-release');$('install-progress').hidden=true;if(!result)$('release-status').textContent='Installation fehlgeschlagen. Die bisherige Version bleibt erhalten.';if(result){state.data=result.data;state.installed=result.installed;state.release=null;installState();$('release-status').textContent='Installation abgeschlossen.';}installBusy(false);};
$('rollback').onclick=async()=>{installBusy(true);const result=await call('rollback');if(result){state.data=result.data;state.installed=result.installed;state.release=null;installState();$('release-status').textContent='Vorherige Version wiederhergestellt.';}installBusy(false);};
window.nemisis.onProgress(p=>{const progress=$('install-progress');progress.hidden=false;progress.value=p.total>0?Math.max(0,Math.min(100,p.received/p.total*100)):0;$('release-status').textContent=({download:'Download',verify:'Prüfung',extract:'Entpacken',activate:'Aktivierung'})[p.phase] || p.phase;});
window.nemisis.onServer(serverStatus);
window.nemisis.onJoin(joinStatus);
window.nemisis.onError(message=>{$('notice').textContent=message;});
(async () => {
  state = await call('state');
  if (!state) return;
  for (const ip of state.interfaces) $('bind').add(new Option(ip === '127.0.0.1' ? `${ip} · nur lokal` : ip, ip));
  const defaults = state.defaults;
  if (defaults) {
    $('map').value = defaults.map_id;
    $('mode').value = defaults.mode;
  }
  $('difficulty').value = state.difficulty;
  teams();
  if (defaults) {
    $('team').value = String(defaults.team);
    $('bots').value = defaults.bots;
    $('score').value = defaults.score;
    $('seconds').value = defaults.seconds;
    $('port').value = defaults.port ?? 0;
    bots();
  }
  lastSeries = await call('last-series');
  renderSeries();
  unavailable = await call('join-blocks') || {};
  renderServers();
  serverStatus(state.server);
  installState();
  view(state.view);
  joinStatus(state.joinState);
  if (state.installed?.recovered) $('notice').textContent = 'Die letzte Version war beschädigt. Die vorherige Version wurde wiederhergestellt.';
})();
