// Sancar -- a puzzle game about atoms and molecules.
// SPDX-License-Identifier: GPL-2.0-or-later

// The game in the page, as src/core/game.c and the Board.qml of the Qt
// application have it: its states, the board and its controls. DATA has
// the levels, the images and the texts tools/build-web.py puts in.

import { Field, DIRECTIONS, TIME_LIMIT, levelPoints } from "./rules.js";

const FLOOR = 15;
const $ = id => document.getElementById(id);
const board = $("board");

// ---- what is kept in the browser

const store = {
  get(key, fallback) {
    try { return JSON.parse(localStorage.getItem("sancar-" + key)) ?? fallback; } catch { return fallback; }
  },
  set(key, value) {
    try { localStorage.setItem("sancar-" + key, JSON.stringify(value)); } catch { /* private window */ }
  },
};

// ---- the texts, with the translations of both applications

// the page of Sancar, data/flatpak/index.html.in, keeps the same choice
let language = store.get("language", null) ?? (navigator.language.startsWith("tr") ? "tr" : "en");

const translate = text => (language === "tr" && DATA.turkish[text]) || text;

function format(text, ...values) {
  return translate(text).replace(/%[sdu]/g, () => values.shift());
}

// Turkish has one form for all numbers, as its PO file says
const plural = (one, many, n, ...values) => format(language === "en" && n === 1 ? one : many, ...values);

function durationText(seconds) {
  const m = Math.floor(seconds / 60), s = seconds % 60;
  const minutes = plural("%d minute", "%d minutes", m, m), rest = plural("%d second", "%d seconds", s, s);
  return m === 0 ? rest : s === 0 ? minutes : minutes + " " + rest;
}

const clockText = s => String(Math.floor(s / 60)).padStart(2, "0") + ":" + String(s % 60).padStart(2, "0");

// a text that is translated where it is shown
const text = string => string;

// ---- the images, with those of the dark and high contrast styles

const dark = matchMedia("(prefers-color-scheme: dark)"), contrast = matchMedia("(prefers-contrast: more)");

const isDark = () => ({ light: false, dark: true })[store.get("style", "system")] ?? dark.matches;
const isContrast = () => store.get("contrast", false) || contrast.matches;

function image(name) {
  const style = "default" + (isContrast() ? "-hc" : "") + (isDark() ? "-dark" : "");
  return DATA.images[style]?.[name] ?? DATA.images.default[name];
}

function tile(kind, row, col, className) {
  const element = document.createElement("div");
  element.className = "tile " + className;
  for (const name of kind.split(" ")) {
    const img = new Image();
    img.src = image(name);
    img.alt = "";
    img.draggable = false;
    element.append(img);
  }
  put(element, row, col);
  return element;
}

function put(element, row, col, ms = 0) {
  element.style.setProperty("--ms", ms + "ms");
  element.style.setProperty("--r", row);
  element.style.setProperty("--c", col);
}

// ---- the game

// null, "game" or "practice"
let mode = null;
let index = 0, score = 0, lastScore = 0;
let field, offset, atoms = [], cursor, arrows = [];
let moves = [], undone = [];
let selected = -1, place = { row: 0, col: 0 }, cursorShown = false;
let paused = false, busy = false, celebrating = false, token = 0;
let before = 0, since = 0, late = false;

const level = () => DATA.levels[index];
const elapsed = () => Math.floor((before + (paused || celebrating ? 0 : performance.now() - since)) / 1000);

function drawBoard() {
  board.style.backgroundImage = `url("${image("floor")}")`;
  board.replaceChildren();
  atoms = [];
  arrows = [];
  if (mode === null)
    return;

  const { rows, cols, tiles, shadows } = level();
  offset = [Math.floor(FLOOR / 2) - Math.floor(rows / 2), Math.floor(FLOOR / 2) - Math.floor(cols / 2)];
  const add = (kind, r, c, className) => {
    const element = tile(kind, r + offset[0], c + offset[1], className);
    board.append(element);
    return element;
  };
  shadows.forEach(([r, c, kind]) => add(kind, r, c, "shadow"));
  tiles.forEach(([r, c, kind], i) => add(kind + (level().fences.has(i) ? " decor-fence" : ""), r, c, "wall"));
  atoms = field.atoms.map((atom, i) => {
    const element = add(atom.kind, atom.row, atom.col, "atom");
    element.dataset.atom = i;
    return element;
  });
  cursor = add("cursor", 0, 0, "cursor");
  arrows = ["arrow-top", "arrow-right", "arrow-bottom", "arrow-left"].map((name, i) => {
    const element = add(name, 0, 0, "arrow");
    element.dataset.arrow = i;
    return element;
  });

  const { goal } = level(), view = $("goal");
  view.style.setProperty("--rows", goal.rows);
  view.style.setProperty("--cols", goal.cols);
  view.style.width = goal.cols * 1.9 + "rem";
  view.style.height = goal.rows * 1.9 + "rem";
  view.replaceChildren(...goal.atoms.map(([r, c, kind]) => tile(kind, r, c, "")));
}

// some walls have a fence, as playfield_generate_environment puts them
function decorate() {
  const { tiles, walls } = level(), fences = level().fences = new Set();
  const span = k => { const all = walls.map(w => w[k]); return [Math.min(...all), Math.max(...all)]; };
  const [top, bottom] = span(0), [left, right] = span(1);
  const random = (low, high) => low + Math.floor(Math.random() * (high - low));
  for (let n = Math.floor((bottom - top) * (right - left) * 0.03); n > 0; n--)
    for (let tries = 0; tries < 5; tries++) {
      const row = random(top, bottom), col = random(left, right);
      const at = tiles.findIndex(([r, c, kind]) => r === row && c === col && kind === "wall-horizontal");
      if (at >= 0) {
        fences.add(at);
        break;
      }
    }
}

function startLevel(i) {
  token++;
  index = i;
  field = new Field(level());
  moves = [];
  undone = [];
  selected = -1;
  cursorShown = false;
  place = { row: Math.floor(level().rows / 2), col: Math.floor(level().cols / 2) };
  paused = busy = celebrating = late = false;
  before = 0;
  since = performance.now();
  decorate();
  drawBoard();
  update();
  board.focus();
}

function save() {
  if (mode === "game")
    store.set("game", { index, score, moves, time: elapsed() });
}

function newGame() {
  mode = "game";
  score = 0;
  startLevel(0);
  save();
}

function continueGame() {
  const saved = store.get("game", null);
  if (!saved || !DATA.levels[saved.index])
    return;
  mode = "game";
  score = saved.score;
  startLevel(saved.index);
  for (const [atom, direction] of saved.moves) {
    const to = field.atoms[atom] && DIRECTIONS[direction] && field.findSlide(atom, direction);
    if (!to)
      break;
    const { row, col } = field.atoms[atom];
    field.place(atom, to);
    moves.push([atom, direction, row, col]);
  }
  before = saved.time * 1000;
  late = saved.time >= TIME_LIMIT;
  drawBoard();
  update();
}

// A scored game ends, and can no longer be continued; its score is kept.
// When a level was chosen to practice, the score is only told, not shown
// among the best ones over the level.
function endGame(practiced = false) {
  const ended = mode === "game" ? score : 0;
  if (mode === "game") {
    lastScore = score;
    store.set("game", null);
  }
  token++;
  mode = null;
  paused = busy = celebrating = false;
  drawBoard();
  update();
  if (ended > 0)
    addScore(ended, practiced);
}

// practicing a level ends the scored game, so that a level cannot be
// tried without a clock before it is played for points
function practice(i) {
  if (mode === "game")
    endGame(true);
  mode = "practice";
  score = 0;
  startLevel(i);
}

function finishLevel() {
  const seconds = elapsed(), { name } = level();
  const points = mode === "game" ? levelPoints(seconds) : 0;
  const best = store.get("best", {}), newBest = name in best && seconds < best[name];
  if (!(name in best) || newBest)
    store.set("best", { ...best, [name]: seconds });
  score += points;

  let message = mode === "practice"
    ? format("%s built in %s", translate(name), durationText(seconds))
    : plural("%s built in %s: %u point earned", "%s built in %s: %u points earned", points,
             translate(name), durationText(seconds), points);
  if (newBest)
    message = format("%s. A new best time!", message);

  if (index + 1 < DATA.levels.length) {
    startLevel(index + 1);
    save();
  } else {
    if (mode === "game")
      message = translate("Congratulations! You have finished all Sancar levels.") + " " + format("Your score is %u.", score);
    endGame();
  }
  toast(message);
}

// ---- moving atoms

const wait = ms => new Promise(done => setTimeout(done, ms));

async function moveTo(atom, to) {
  const from = { ...field.atoms[atom] }, mine = token;
  const ms = Math.min(80 + (Math.abs(to.row - from.row) + Math.abs(to.col - from.col)) * 22, 400);
  field.place(atom, to);
  place = { ...to };
  busy = true;
  for (const element of [atoms[atom], cursor])
    put(element, to.row + offset[0], to.col + offset[1], ms);
  update();
  await wait(ms);
  if (mine !== token)
    return false;
  busy = false;
  return true;
}

async function push(atom, direction) {
  if (mode === null || busy || paused || celebrating)
    return;
  const to = field.findSlide(atom, direction);
  if (!to)
    return;
  const { row, col } = field.atoms[atom];
  moves.push([atom, direction, row, col]);
  undone = [];
  if (!await moveTo(atom, to))
    return;
  if (field.isBuilt(atom))
    await celebrate();
  else {
    save();
    update();
  }
}

async function undo() {
  if (mode === null || busy || paused || celebrating || !moves.length)
    return;
  const move = moves.pop(), [atom, , row, col] = move;
  undone.push(move);
  if (await moveTo(atom, { row, col })) {
    save();
    update();
  }
}

async function redo() {
  if (mode === null || busy || paused || celebrating || !undone.length)
    return;
  const move = undone.pop(), [atom, direction] = move;
  moves.push(move);
  if (!await moveTo(atom, field.findSlide(atom, direction)))
    return;
  save();
  update();
}

async function celebrate() {
  const mine = token;
  before = elapsed() * 1000;
  celebrating = true;
  selected = -1;
  cursorShown = false;
  update();
  const order = field.atoms.map((a, i) => i)
    .sort((a, b) => field.atoms[a].row - field.atoms[b].row || field.atoms[a].col - field.atoms[b].col);
  order.forEach((atom, i) => {
    atoms[atom].style.setProperty("--delay", i * 70 + "ms");
    atoms[atom].classList.add("bounce");
  });
  await wait(420 + 250 + (atoms.length - 1) * 70);
  if (mine === token)
    finishLevel();
}

function togglePause() {
  if (mode === null || busy || celebrating)
    return;
  if (paused)
    since = performance.now();
  else
    before += performance.now() - since;
  paused = !paused;
  save();
  update();
  if (!paused)
    board.focus();
}

// ---- the controls

function select(atom) {
  selected = atom;
  if (atom >= 0)
    place = { row: field.atoms[atom].row, col: field.atoms[atom].col };
  update();
}

board.addEventListener("keydown", event => {
  if (mode === null || paused || event.ctrlKey || event.altKey || event.metaKey)
    return;
  const direction = ["ArrowUp", "ArrowRight", "ArrowDown", "ArrowLeft"].indexOf(event.key);
  if (direction < 0 && ![" ", "Enter", "Escape", "Tab"].includes(event.key))
    return;
  event.preventDefault();
  // the keys leave the board with Escape, as Tab goes from atom to atom
  if (event.key === "Escape" && selected < 0) {
    $("menu").focus();
    return;
  }
  if (busy || celebrating)
    return;

  if (direction >= 0 && selected >= 0) {
    push(selected, direction);
    return;
  }
  if (direction >= 0) {
    const row = place.row + DIRECTIONS[direction][0], col = place.col + DIRECTIONS[direction][1];
    if (row >= 0 && row < level().rows && col >= 0 && col < level().cols)
      place = { row, col };
    cursorShown = true;
  } else if (event.key === "Tab") {
    // the next atom, row by row, or the one before; a chosen atom stays chosen
    const n = level().rows * level().cols, start = place.row * level().cols + place.col;
    for (let i = 1; i <= n; i++) {
      const at = (start + (event.shiftKey ? -i : i) + n) % n;
      const atom = field.atomAt(Math.floor(at / level().cols), at % level().cols);
      if (atom >= 0) {
        place = { row: field.atoms[atom].row, col: field.atoms[atom].col };
        if (selected >= 0)
          selected = atom;
        break;
      }
    }
    cursorShown = true;
  } else if (event.key === "Escape" || selected >= 0) {
    selected = -1;
  } else {
    cursorShown = true;
    select(field.atomAt(place.row, place.col));
  }
  update();
});

document.addEventListener("keydown", event => {
  if (document.querySelector("dialog[open]") || event.altKey)
    return;
  if (event.key === "Escape")
    showStats(false);
  const key = event.key.toLowerCase();
  if (event.ctrlKey || event.metaKey) {
    if (key !== "z" && key !== "y")
      return;
    event.preventDefault();
    key === "y" || event.shiftKey ? redo() : undo();
    return;
  }
  // those of the applications with Ctrl are often those of the browser
  const action = {
    n: () => { if (mode === null) newGame(); }, p: togglePause, l: () => { if (!paused) showLevels(); },
    f: toggleFullscreen, "?": showShortcuts,
  }[key];
  if (action) {
    event.preventDefault();
    action();
  }
});

// a click chooses an atom, or lets it go; a swipe pushes it
let swipe = null;

board.addEventListener("pointerdown", event => {
  const element = event.target.closest(".atom, .arrow");
  if (!element || !event.isPrimary || event.button !== 0 || paused)
    return;
  swipe = { x: event.clientX, y: event.clientY, done: false, ...element.dataset };
  board.setPointerCapture(event.pointerId);
});

board.addEventListener("pointermove", event => {
  if (!swipe || swipe.done || swipe.atom === undefined)
    return;
  const dx = event.clientX - swipe.x, dy = event.clientY - swipe.y;
  if (Math.max(Math.abs(dx), Math.abs(dy)) < 0.3 * board.clientWidth / FLOOR)
    return;
  swipe.done = true;
  if (busy || celebrating)
    return;
  select(+swipe.atom);
  push(+swipe.atom, Math.abs(dx) > Math.abs(dy) ? (dx > 0 ? 1 : 3) : (dy > 0 ? 2 : 0));
});

board.addEventListener("pointerup", () => {
  const was = swipe;
  swipe = null;
  if (!was || was.done || busy || celebrating || mode === null)
    return;
  if (was.arrow !== undefined)
    push(selected, +was.arrow);
  else
    select(selected === +was.atom ? -1 : +was.atom);
});
board.addEventListener("pointercancel", () => { swipe = null; });

// ---- what is shown

function updateTime() {
  if (mode === null)
    return;
  const seconds = elapsed();
  $("time").textContent = clockText(seconds);
  $("time").classList.toggle("late", mode === "game" && seconds >= TIME_LIMIT);
  if (mode === "game" && seconds >= TIME_LIMIT && !late) {
    late = true;
    toast(translate("Time is up: this level earns no points"));
  }
}

function update() {
  const running = mode !== null, free = running && !paused && !celebrating;
  document.body.classList.toggle("paused", paused);
  $("undo").disabled = !free || !moves.length;
  $("redo").disabled = !free || !undone.length;
  $("reset").disabled = !free || !moves.length;
  $("pause").disabled = !running || celebrating;
  $("end").disabled = !running;
  $("select").disabled = paused;
  document.body.classList.toggle("running", running);
  $("goal").hidden = $("stats").hidden = !running;
  if (!running)
    showStats(false);
  $("cover").hidden = running && !paused;
  $("start").hidden = running;
  $("resume").hidden = !paused;

  if (!running) {
    const saved = store.get("game", null);
    $("title").textContent = "Sancar";
    $("last").hidden = lastScore === 0;
    $("last").textContent = lastScoreText();
    $("saved").hidden = $("continue").hidden = !saved;
    $("tips").hidden = !!saved;
    $("tips").textContent = translate("Build the molecule by pushing its atoms. An atom slides until it hits a wall or another atom.");
    $("new").classList.toggle("main", !saved);
    if (saved) {
      $("saved-level").textContent = saved.index + 1;
      $("saved-molecule").textContent = translate(DATA.levels[saved.index].name);
      $("saved-score").textContent = saved.score;
      $("saved-time").textContent = clockText(saved.time);
    }
    return;
  }

  $("title").textContent = paused ? translate("Paused") : translate(level().name);
  $("level").textContent = index + 1;
  $("molecule").textContent = translate(level().name);
  // only <sub> and <sup>, as tools/build-web.py checks
  $("formula").innerHTML = level().formula;
  $("score").textContent = mode === "practice" ? translate("Practice") : score;
  updateTime();

  cursor.hidden = celebrating || (selected < 0 && !cursorShown);
  if (!busy)
    put(cursor, place.row + offset[0], place.col + offset[1]);
  arrows.forEach((arrow, i) => {
    arrow.hidden = busy || celebrating || selected < 0 || !field.findSlide(selected, i);
    if (!arrow.hidden)
      put(arrow, place.row + DIRECTIONS[i][0] + offset[0], place.col + DIRECTIONS[i][1] + offset[1]);
  });
}

let toastTimer;
function toast(message) {
  $("toast").textContent = message;
  $("toast").classList.add("shown");
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => $("toast").classList.remove("shown"), 4000);
}

function showLevels() {
  const best = store.get("best", {});
  $("levels").replaceChildren(...DATA.levels.map((l, i) => {
    const row = document.createElement("button");
    const cells = ["span", "span", "span"].map(name => document.createElement(name));
    cells[0].textContent = i + 1;
    cells[1].textContent = translate(l.name);
    const formula = document.createElement("small");
    formula.innerHTML = l.formula;
    cells[1].append(formula);
    cells[2].textContent = l.name in best ? "✓ " + clockText(best[l.name]) : "";
    cells[2].title = translate("Best time");
    row.append(...cells);
    row.addEventListener("click", () => { $("dialog").close(); practice(i); });
    return row;
  }));
  $("dialog").showModal();
}

// ---- the best scores

const SHOWN = 10;

// the sort is stable: of equal scores, the one played first stays first
const bestScores = () => store.get("scores", []).sort((a, b) => b.points - a.points).slice(0, SHOWN);

const lastScoreText = () =>
  plural("The last game ended with %u point.", "The last game ended with %u points.", lastScore, lastScore);

function addScore(points, practiced) {
  const added = { points, name: store.get("name", ""), id: Date.now() };
  store.set("scores", [...bestScores(), added].sort((a, b) => b.points - a.points).slice(0, SHOWN));
  if (practiced)
    toast(lastScoreText());
  else if (bestScores().some(s => s.id === added.id))
    showScores(added.id);
}

function showScores(added) {
  const scores = bestScores(), isNew = scores.some(s => s.id === added);
  let name;
  $("scores-title").textContent = translate(isNew ? text("Congratulations!") : text("Best Scores"));
  $("scores-text").textContent = isNew ? translate("A new best score")
    : scores.length ? "" : translate("No Scores Yet") + ". " + translate("Play some games and your scores will show up here.");
  $("scores-table").hidden = !scores.length;
  $("scores-done").textContent = translate(isNew ? text("Done") : text("Close"));
  $("scores-list").replaceChildren(...scores.map((s, i) => {
    const row = document.createElement("tr");
    const cells = [i + 1, s.name || "—", s.points].map(value => {
      const cell = document.createElement("td");
      cell.textContent = value;
      return cell;
    });
    if (s.id === added) {
      row.className = "new";
      name = document.createElement("input");
      name.value = s.name;
      name.maxLength = 100;
      name.setAttribute("aria-label", translate("Player"));
      name.addEventListener("input", () => {
        store.set("name", name.value);
        store.set("scores", bestScores().map(o => o.id === added ? { ...o, name: name.value } : o));
      });
      cells[1].replaceChildren(name);
    }
    row.append(...cells);
    return row;
  }));
  $("scores-dialog").showModal();
  name?.focus();
  name?.select();
}

// ---- the shortcuts, the appearance and the window

function showShortcuts() {
  const arrows = ["←", "↑", "→", "↓"];
  const sections = [
    [text("Game"), [
      [text("New game"), ["N"]],
      [text("Pause or continue the game"), ["P"]],
      [text("Select level"), ["L"]],
      [text("Undo move"), ["Ctrl+Z"]],
      [text("Redo move"), ["Ctrl+Shift+Z", "Ctrl+Y"]]]],
    [text("Play with keyboard"), [
      [text("Move the cursor or the selected atom"), arrows],
      [text("Go to the next or the previous atom"), ["Tab", "Shift+Tab"]],
      [text("Select or release an atom"), ["Enter", "Space"]],
      [text("Release the selected atom"), ["Esc"]]]],
    [text("General"), [
      [text("Toggle fullscreen"), ["F"]],
      [text("Keyboard shortcuts"), ["?"]]]],
  ];
  $("shortcuts-list").replaceChildren(...sections.flatMap(([title, shortcuts]) => {
    const heading = document.createElement("h3"), table = document.createElement("table");
    heading.textContent = translate(title);
    for (const [what, keys] of shortcuts) {
      const row = table.insertRow();
      row.insertCell().textContent = translate(what);
      row.insertCell().append(...keys.flatMap(key => {
        const element = document.createElement("kbd");
        element.textContent = key;
        return [element, " "];
      }));
    }
    return [heading, table];
  }));
  $("shortcuts-dialog").showModal();
}

// on a phone, the panel of the statistics
function showStats(shown) {
  document.body.classList.toggle("stats", shown);
  $("show-stats").setAttribute("aria-expanded", shown);
}

function showLightDark() {
  const name = translate(isDark() ? text("Light") : text("Dark"));
  $("light-dark").title = name;
  $("light-dark").setAttribute("aria-label", name);
}

function showStyle() {
  document.documentElement.classList.toggle("dark", isDark());
  showLightDark();
  $("style").value = store.get("style", "system");
  $("contrast").checked = isContrast();
  // a style of the system with high contrast is not turned off here
  $("contrast").disabled = contrast.matches;
  drawBoard();
  update();
}

function toggleFullscreen() {
  if (document.fullscreenElement)
    document.exitFullscreen();
  else
    document.documentElement.requestFullscreen?.().catch(() => {});
}

function showTexts() {
  document.documentElement.lang = language;
  document.querySelectorAll("[data-text]").forEach(e => { e.textContent = translate(e.dataset.text); });
  for (const [id, name] of [["show-stats", text("Statistics")], ["undo", text("Undo Move")], ["redo", text("Redo Move")], ["reset", text("Reset Level")],
                            ["pause", text("Pause/Continue Game")], ["select", text("Select Level…")],
                            ["menu", text("Main Menu")]]) {
    $(id).title = translate(name);
    $(id).setAttribute("aria-label", translate(name));
  }
  showLightDark();
  // the language it changes to, in that language
  const [code, name] = language === "tr" ? ["en", "English"] : ["tr", "Türkçe"];
  $("language").textContent = code.toUpperCase();
  $("language").lang = code;
  $("language").title = name;
  $("language").setAttribute("aria-label", name);
  update();
}

function fromMenu(action) {
  $("main-menu").close();
  action();
}

for (const [id, action] of Object.entries({
  undo, redo, pause: togglePause, resume: togglePause,
  "light-dark": () => { store.set("style", isDark() ? "light" : "dark"); showStyle(); },
  "show-stats": () => showStats(!document.body.classList.contains("stats")),
  veil: () => showStats(false),
  menu: () => $("main-menu").showModal(), select: showLevels, practice: showLevels,
  new: newGame, continue: continueGame,
  reset: () => {
    // the clock starts again too, as setup_level of the core does
    startLevel(index);
    save();
  },
  end: () => fromMenu(endGame),
  scores: () => fromMenu(showScores),
  shortcuts: () => fromMenu(showShortcuts),
  fullscreen: () => fromMenu(toggleFullscreen),
  language: () => {
    language = language === "tr" ? "en" : "tr";
    store.set("language", language);
    showTexts();
  },
}))
  $(id).addEventListener("click", action);

// a click beside a dialog closes it
for (const dialog of document.querySelectorAll("dialog"))
  dialog.addEventListener("click", event => {
    const { left, right, top, bottom } = dialog.getBoundingClientRect();
    if (event.target === dialog && event.detail > 0 && (event.clientX < left || event.clientX > right
                                                        || event.clientY < top || event.clientY > bottom))
      dialog.close();
  });
for (const query of [dark, contrast])
  query.addEventListener("change", showStyle);
$("style").addEventListener("change", () => { store.set("style", $("style").value); showStyle(); });
$("contrast").addEventListener("change", () => { store.set("contrast", $("contrast").checked); showStyle(); });
addEventListener("pagehide", save);
document.addEventListener("visibilitychange", () => { if (document.hidden) save(); });
setInterval(() => { if (mode !== null && !paused && !celebrating) updateTime(); }, 250);

showStyle();
showTexts();

// the page is kept to be played without a network
if (location.protocol.startsWith("http"))
  navigator.serviceWorker?.register("sw.js").catch(() => {});
