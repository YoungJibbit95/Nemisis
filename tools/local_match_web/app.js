"use strict";

const byId = (id) => document.getElementById(id);
const token = location.hash.slice(1);
const auth = { Authorization: `Bearer ${token}` };
const modes = { duel: "Duel", tdm: "Team Deathmatch" };
const phases = { waiting: "Lobby", playing: "Playing", finished: "Finished", rematch: "Rematch" };
const samplesByServer = new Map();
let entries = [];
let servers = [];
let activeMap = null;
let serverMap = null;
let activeServer = null;
let busy = false;
let closed = false;
let mapPicture = null;
let previewRequest = 0;
let renderedServers = "";

async function request(path, options = {}) {
  const response = await fetch(path, { ...options, headers: { ...auth, ...options.headers } });
  const body = await response.json();
  if (!response.ok) throw new Error(body.error);
  return body;
}

function announce(text, error = false) {
  byId("status").textContent = text;
  byId("status").dataset.error = error;
}

function buttonRow(title, note, selected, click) {
  const row = document.createElement("button");
  row.type = "button";
  row.className = "choice";
  row.setAttribute("aria-pressed", selected);
  const label = document.createElement("strong");
  label.textContent = title;
  const subtitle = document.createElement("small");
  subtitle.textContent = note;
  row.append(label, subtitle);
  row.addEventListener("click", click);
  return row;
}

function renderMaps() {
  const filter = byId("map-search").value.trim().toLocaleLowerCase();
  const list = byId("map-list");
  const candidates = entries.filter((entry) => entry.title.toLocaleLowerCase().includes(filter));
  list.replaceChildren();
  for (const entry of candidates) {
    const category = entry.category === "Server + solo" ? "Server" : entry.category.replace("Local ", "");
    const button = buttonRow(entry.title, category, entry === activeMap, () => {
      selectMap(entry);
      for (const other of list.children) other.setAttribute("aria-pressed", other === button);
    });
    list.append(button);
  }
  if (!candidates.length) list.append(emptyLabel("No maps match your search."));
}

function emptyLabel(text) {
  const label = document.createElement("p");
  label.className = "muted";
  label.textContent = text;
  return label;
}

async function selectMap(entry) {
  activeMap = entry;
  byId("map-title").textContent = entry.title;
  byId("map-category").textContent = entry.category;
  // The atlas can preview a solo world without losing the host configuration.
  if (Object.keys(entry.modes).length && serverMap !== entry) {
    serverMap = entry;
    byId("server-map").value = entry.id;
    const mode = byId("mode");
    const previous = mode.value;
    mode.replaceChildren(...Object.keys(entry.modes).map((id) => new Option(modes[id], id)));
    if (entry.modes[previous]) mode.value = previous;
    setTeam();
  }
  controls();
  const image = byId("map-preview");
  const requestId = ++previewRequest;
  image.hidden = true;
  if (mapPicture) URL.revokeObjectURL(mapPicture);
  mapPicture = null;
  try {
    const response = await fetch(`/atlas/${encodeURIComponent(entry.id)}`, { headers: auth });
    if (!response.ok) return;
    const preview = await response.blob();
    if (previewRequest !== requestId || closed) return;
    mapPicture = URL.createObjectURL(preview);
    image.src = mapPicture;
    image.hidden = false;
  } catch {
    // A missing preview leaves the map available with the dashboard background.
  }
}

function setTeam(preferred) {
  const sizes = serverMap?.modes[byId("mode").value] ?? [];
  const team = byId("team");
  const from = Number(team.value);
  const keep = preferred ?? from;
  team.replaceChildren(...sizes.map((size) => new Option(`${size}v${size}`, size)));
  if (sizes.includes(keep)) team.value = keep;
  else if (sizes.includes(2)) team.value = 2;
  setBots(undefined, from);
}

function setBots(preferred, oldTeam = Number(byId("team").dataset.previousTeam)) {
  const team = Number(byId("team").value);
  const seats = team * 2;
  const bots = byId("bot-count");
  const wasFill = !bots.options.length || Number(bots.value) === oldTeam * 2 - 1;
  const value = preferred ?? (wasFill ? seats - 1 : Math.min(Number(bots.value), seats - 1));
  bots.replaceChildren(...Array.from({ length: seats }, (_, i) => new Option(i, i)));
  if (seats) bots.value = value;
  byId("team").dataset.previousTeam = team;
  updateSeats();
}

function updateSeats() {
  const seats = Number(byId("team").value) * 2;
  const humans = seats - Number(byId("bot-count").value);
  if (!activeServer) displayServer();
  byId("seats").textContent = `${seats} seats · ${humans} human ${humans === 1 ? "seat" : "seats"}`;
}

function controls() {
  const blocked = busy || closed || !activeMap;
  const solo = activeMap && activeMap !== serverMap;
  byId("setup").disabled = blocked || !serverMap;
  byId("solo-note").hidden = !solo;
  byId("play-map").textContent = solo ? "Start playtest" : "Play selected map";
  byId("play-map").classList.toggle("primary", !!solo);
  byId("play-map").classList.toggle("secondary", !solo);
  byId("play-map").disabled = blocked;
  byId("open-game").disabled = blocked;
  byId("join").disabled = busy || closed || !activeServer?.joinable;
  byId("stop").disabled = busy || closed || !activeServer;
  byId("close").disabled = busy || closed;
}

function selectServer(id) {
  activeServer = servers.find((row) => row.id === id) ?? null;
  renderServers();
  controls();
  displayServer();
  refreshDetails();
}

function renderServers() {
  const fingerprint = JSON.stringify([activeServer?.id, servers.map(
    (row) => [row.id, row.players, row.humanSlots, row.phase, row.joinable])]);
  if (fingerprint === renderedServers) return;
  renderedServers = fingerprint;
  const list = byId("server-list");
  const focus = list.contains(document.activeElement) && document.activeElement.dataset.server;
  list.replaceChildren();
  for (const row of servers) {
    const state = row.joinable ? "Ready" : row.phase === "waiting" ? "Full" : phases[row.phase];
    const note = row.phase === "rematch"
      ? "Rematch · " + (row.joinable ? `${2 * row.team - row.players} open` : "Full")
      : `${row.players}/${row.humanSlots} · ${state}`;
    const button = buttonRow(row.map, note,
      activeServer?.id === row.id, () => selectServer(row.id));
    button.dataset.server = row.id;
    list.append(button);
    if (focus === row.id) button.focus({ preventScroll: true });
  }
  if (!servers.length) list.append(emptyLabel("No local servers online."));
}

function displayServer() {
  const row = activeServer;
  const phase = byId("phase");
  phase.hidden = !row;
  phase.textContent = row ? phases[row.phase] : "";
  const capacity = Number(byId("team").value) * 2;
  const bots = Number(byId("bot-count").value);
  const seconds = row ? row.remaining : Number(byId("seconds").value);
  const rematch = row?.phase === "rematch";
  byId("dashboard-heading").textContent = rematch ? `Final ${row.blue}–${row.red} · ${row.ready}/${row.players} ready` :
    row ? "Server dashboard" : "Match preview";
  byId("current-server").textContent = row ? `${row.map} · ${row.mode} · ${row.team}v${row.team}` :
    serverMap ? serverMap.title + " · Proposed lineup" : "Solo session";
  byId("players").textContent = row ? `${row.players} / ${rematch ? 2 * row.team : row.humanSlots}` : capacity ? capacity - bots : 1;
  byId("bots").textContent = row?.bots ?? (capacity ? bots : "—");
  byId("round-clock").textContent = row || (capacity && seconds >= 1 && seconds <= 3600) ?
    `${Math.floor(seconds / 60)}:${String(Math.floor(seconds % 60)).padStart(2, "0")}` : "—";
  byId("chart-title").textContent = row ? "Seat occupancy" : "Seat allocation";
  byId("chart-range").textContent = row ? "Last 45 s" : capacity ? `${capacity} seats` : "Solo";
  drawHistory();
}

function drawHistory() {
  const canvas = byId("history");
  const width = canvas.clientWidth;
  const height = canvas.clientHeight;
  if (!width || !height) return;
  const scale = window.devicePixelRatio || 1;
  canvas.width = Math.round(width * scale);
  canvas.height = Math.round(height * scale);
  const ctx = canvas.getContext("2d");
  ctx.scale(scale, scale);
  ctx.font = "11px system-ui";
  ctx.fillStyle = "#a6b6ce";
  if (!activeServer) {
    const seats = Number(byId("team").value) * 2 || 1;
    const humans = seats - Number(byId("bot-count").value);
    const columns = seats > 6 ? seats / 2 : seats;
    const rows = seats / columns;
    const cell = Math.min(76, width / columns);
    const pitch = Math.min(70, height / rows);
    ctx.textAlign = "center";
    for (let i = 0; i < seats; ++i) {
      const px = width / 2 + (i % columns - (columns - 1) / 2) * cell;
      const py = height / 2 + (Math.floor(i / columns) - (rows - 1) / 2) * pitch;
      const tint = i < humans ? "#78f3d9" : "#8db5ff";
      ctx.fillStyle = tint + "16";
      ctx.strokeStyle = tint + "70";
      ctx.beginPath();
      ctx.roundRect(px-cell/2+3, py-pitch/2+3, cell-6, pitch-6, 8);
      ctx.fill();
      ctx.stroke();
      ctx.fillStyle = tint;
      ctx.beginPath();
      if (i < humans) {
        ctx.arc(px, py-11, 5, 0, Math.PI*2);
        ctx.moveTo(px+9, py+3);
        ctx.arc(px, py+3, 9, Math.PI, 2*Math.PI);
      } else {
        ctx.roundRect(px-10, py-12, 20, 14, 4);
        ctx.rect(px-1, py-16, 2, 4);
        ctx.rect(px-5, py-7, 3, 4);
        ctx.rect(px+2, py-7, 3, 4);
      }
      ctx.fill("evenodd");
      ctx.fillText(i < humans ? "P" + (i+1) : "AI", px, py+17);
    }
    canvas.setAttribute("aria-label", `${humans} human slots and ${seats-humans} bots planned`);
    return;
  }
  const capacity = activeServer.team * 2;
  const xStart = 25;
  const xEnd = width - 8;
  const y = (count) => height - 12 - (height - 24) * (count / capacity);
  const x = (duration) => xStart + (xEnd - xStart) * (1 - duration / 45000);
  const now = performance.now();
  ctx.textAlign = "right";
  ctx.setLineDash([3, 5]);
  ctx.strokeStyle = "#34526b";
  for (const value of [0, capacity / 2, capacity]) {
    ctx.fillText(value, 16, y(value) + 3);
    ctx.beginPath();
    ctx.moveTo(xStart, y(value));
    ctx.lineTo(xEnd, y(value));
    ctx.stroke();
  }
  ctx.setLineDash([]);
  const points = (samplesByServer.get(activeServer.id) ?? []).filter((row) => now - row.at <= 45000);
  for (const [field, color] of [["bots", "#8db5ff"], ["players", "#78f3d9"]]) {
    ctx.strokeStyle = ctx.shadowColor = ctx.fillStyle = color;
    ctx.shadowBlur = 7;
    ctx.lineWidth = 2;
    ctx.beginPath();
    points.forEach((point, index) => {
      const position = x(now - point.at);
      if (index) ctx.lineTo(position, y(point[field]));
      else ctx.moveTo(position, y(point[field]));
    });
    ctx.stroke();
    if (points.length) {
      const point = points.at(-1);
      ctx.beginPath();
      ctx.arc(x(now - point.at), y(point[field]), 2.5, 0, Math.PI * 2);
      ctx.fill();
    }
  }
  canvas.setAttribute("aria-label", `Last 45 seconds. ${activeServer.players} humans and ${activeServer.bots} bots now.`);
}

function updateDetailView(details) {
  const console = byId("console");
  const lines = details?.console ?? [];
  const text = lines.length ? lines.join("\n") : activeServer
    ? "Console output is available for servers started by this app." : "Select a local server to view its console.";
  if (console.textContent !== text) {
    const bottom = console.scrollHeight - console.scrollTop - console.clientHeight < 28;
    console.textContent = text;
    if (bottom) console.scrollTop = console.scrollHeight;
  }
  const last = details?.round;
  const chart = byId("scores");
  chart.hidden = !last;
  if (last && chart.dataset.key !== JSON.stringify(last[4])) {
    chart.dataset.key = JSON.stringify(last[4]);
    const maximum = Math.max(1, ...last[4].map(slot => slot[0]));
    chart.replaceChildren(...last[4].map(([points, hits], index) => {
      const label = document.createElement("label");
      const bar = document.createElement("progress");
      bar.max = maximum;
      bar.value = points;
      label.append("Slot " + (index + 1), bar, points + " pts · " + hits + " hits");
      return label;
    }));
  }
  byId("round-placeholder").hidden = !!last;
  if (!last) byId("round-placeholder").textContent = activeServer?.phase === "rematch"
    ? `Blue ${activeServer.blue} · Red ${activeServer.red}. Confirm the rematch in the game.`
    : "Round results appear after a match completes.";
  byId("round-stats").hidden = !last;
  if (last) {
    byId("round-score").textContent = last[0];
    byId("round-hits").textContent = last[1];
    byId("round-p95").textContent = `${last[2].toFixed(2)} ms`;
    byId("round-datagrams").textContent = last[3].toLocaleString();
  }
}

async function refreshDetails() {
  const id = activeServer?.id;
  if (!id) {
    updateDetailView(null);
    return;
  }
  try {
    const details = await request(`/api/server/${id}`);
    if (activeServer?.id === id) updateDetailView(details);
  } catch {
    if (activeServer?.id === id) updateDetailView(null);
  }
}

async function refresh() {
  const data = await request("/api/state");
  if (!entries.length) {
    entries = data.maps;
    byId("map-count").textContent = `${entries.length} maps`;
    const available = entries.filter(entry => Object.keys(entry.modes).length);
    byId("server-map").replaceChildren(...available.map(entry => new Option(entry.title, entry.id)));
    selectMap(available.find(entry => entry.id === data.defaults.map) ?? available[0] ?? entries[0]);
    byId("mode").value = data.defaults.mode;
    setTeam(data.defaults.team);
    setBots(data.defaults.bots);
    byId("score").value = data.defaults.score;
    byId("seconds").value = data.defaults.seconds;
    renderMaps();
    const row = data.servers[0];
    if (row && data.defaults.map === "outer-facility" && data.defaults.mode === "duel") {
      const match = entries.find(entry => entry.id === row.mapId);
      if (match) {
        selectMap(match);
        byId("mode").value = row.modeId;
        setTeam(row.team);
        setBots(row.bots);
        byId("score").value = row.score;
        byId("seconds").value = row.seconds;
        renderMaps();
      }
    }
  }
  servers = data.servers;
  const online = new Set(servers.map((row) => row.id));
  for (const id of samplesByServer.keys()) if (!online.has(id)) samplesByServer.delete(id);
  for (const row of servers) {
    const samples = samplesByServer.get(row.id) ?? [];
    samples.push({ at: performance.now(), players: row.players, bots: row.bots });
    samplesByServer.set(row.id, samples.slice(-60));
  }
  activeServer = servers.find((row) => row.id === activeServer?.id) ?? servers[0] ?? null;
  const count = `${servers.length} local ${servers.length === 1 ? "server" : "servers"}`;
  if (byId("local-count").textContent !== count) byId("local-count").textContent = count;
  renderServers();
  controls();
  displayServer();
  await refreshDetails();
}

async function loop() {
  if (closed) return;
  try {
    await refresh();
  } catch (error) {
    closed = true;
    announce(error.message === "Failed to fetch" ? "The session ended. Reopen Local Match to continue." : error.message, true);
    controls();
  }
  if (!closed) setTimeout(loop, 1000);
}

async function action(actionName, data = {}) {
  if (busy || closed) return;
  busy = true;
  controls();
  announce("Working…");
  try {
    const result = await request("/api/action", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({ action: actionName, ...data }),
    });
    announce(result.message);
    if (actionName === "close") {
      closed = true;
    } else {
      await refresh();
      if (result.id) selectServer(result.id);
    }
  } catch (error) {
    announce(error.message, true);
  } finally {
    busy = false;
    controls();
  }
}

function start(kind) {
  if (!byId("score").reportValidity() || !byId("seconds").reportValidity()) return;
  action(kind, {
    map: serverMap.id,
    mode: byId("mode").value,
    team: Number(byId("team").value),
    bots: Number(byId("bot-count").value),
    score: Number(byId("score").value),
    seconds: Number(byId("seconds").value),
  });
}

function switchTab(console) {
  byId("show-console").setAttribute("aria-pressed", console);
  byId("show-stats").setAttribute("aria-pressed", !console);
  byId("console").hidden = !console;
  byId("statistics").hidden = console;
  if (!console) drawHistory();
}

byId("server-map").addEventListener("change", (event) => {
  const selected = entries.find(entry => entry.id === event.target.value);
  if (!selected) return;
  byId("map-search").value = "";
  selectMap(selected);
  renderMaps();
  byId("map-list").querySelector('[aria-pressed="true"]')?.scrollIntoView({ block: "nearest" });
});
byId("seconds").addEventListener("input", displayServer);
byId("map-search").addEventListener("input", renderMaps);
byId("mode").addEventListener("change", () => setTeam());
byId("team").addEventListener("change", () => setBots());
byId("bot-count").addEventListener("change", updateSeats);
byId("start").addEventListener("click", () => start("start"));
byId("host").addEventListener("click", () => start("host"));
byId("open-game").addEventListener("click", () => action("play"));
byId("play-map").addEventListener("click", () => action("map", { id: activeMap.id }));
byId("join").addEventListener("click", () => action("join", { id: activeServer.id }));
byId("stop").addEventListener("click", () => action("stop", { id: activeServer.id }));
byId("close").addEventListener("click", () => action("close"));
byId("show-stats").addEventListener("click", () => switchTab(false));
byId("show-console").addEventListener("click", () => switchTab(true));
new ResizeObserver(drawHistory).observe(byId("history"));
controls();
loop();
