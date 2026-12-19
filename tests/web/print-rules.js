// Sancar -- a puzzle game about atoms and molecules.
// SPDX-License-Identifier: GPL-2.0-or-later

// Prints what src/web/rules.js makes of the levels, as print-rules.c does
// with the core. Run with gjs -m, with the file of the levels of
// tools/build-web.py --levels.

import GLib from "gi://GLib";
import { Field, TIME_LIMIT, levelPoints } from "../../src/web/rules.js";

const [, contents] = GLib.file_get_contents(ARGV[0]);
const levels = JSON.parse(new TextDecoder().decode(contents));
const lines = [];

let state = 12345;
function next(n) {
  state = (Math.imul(state, 1103515245) + 12345) >>> 0;
  return (state >>> 16) % n;
}

for (const level of levels) {
  lines.push(`level ${level.name} ${level.formula}`);
  level.tiles.forEach(([r, c, kind]) => lines.push(`wall ${r} ${c} ${kind}`));
  level.shadows.forEach(([r, c, kind]) => lines.push(`shadow ${r} ${c} ${kind}`));

  const field = new Field(level);
  for (let i = 0; i < 5000; i++) {
    const atom = next(field.atoms.length), direction = next(4), to = field.findSlide(atom, direction);
    if (to)
      field.place(atom, to);
    lines.push(`push ${atom} ${direction} ` + (to ? `${to.row},${to.col} ${+field.isBuilt(atom)}` : "no"));
  }

  const { goal } = level;
  for (let i = 0; i < 200; i++) {
    const top = next(level.rows - goal.rows + 1), left = next(level.cols - goal.cols + 1);
    const built = new Field(level);
    built.atoms = goal.atoms.map(([r, c, kind]) => ({ row: top + r, col: left + c, kind }));
    if (i % 2 === 1) {
      const a = built.atoms[next(goal.atoms.length)], b = built.atoms[next(goal.atoms.length)];
      [a.kind, b.kind] = [b.kind, a.kind];
    }
    lines.push("molecule " + built.atoms.map((_, atom) => +built.isBuilt(atom)).join(""));
  }
}
for (let seconds = -1; seconds <= TIME_LIMIT + 1; seconds++)
  lines.push(`points ${seconds} ${levelPoints(seconds)}`);

print(lines.join("\n"));
