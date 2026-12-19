// Sancar -- a puzzle game about atoms and molecules.
// SPDX-License-Identifier: GPL-2.0-or-later

// The rules of the game, as src/core/playfield.c, goal.c and rules.h have
// them: the atoms of a level, where they slide to, and when their
// molecule is built. It knows nothing of the page.

// the time a level may take to earn points, in seconds
export const TIME_LIMIT = 300;

// up, right, down and left, as tools/solve-level.py counts them
export const DIRECTIONS = [[-1, 0], [0, 1], [1, 0], [0, -1]];

export function levelPoints(seconds) {
  return seconds < TIME_LIMIT ? TIME_LIMIT - Math.max(seconds, 0) : 0;
}

export class Field {
  // atoms are counted in the order of their rows, then of their columns
  constructor(level) {
    this.level = level;
    this.walls = new Set(level.walls.map(([r, c]) => r * level.cols + c));
    this.atoms = level.atoms.map(([row, col, kind]) => ({ row, col, kind }));
  }

  atomAt(row, col) {
    return this.atoms.findIndex(a => a.row === row && a.col === col);
  }

  isBlocked(row, col) {
    const { rows, cols } = this.level;
    return row < 0 || col < 0 || row >= rows || col >= cols
      || this.walls.has(row * cols + col) || this.atomAt(row, col) >= 0;
  }

  // where an atom stops when it is pushed, or null if it cannot move
  findSlide(atom, direction) {
    const [dr, dc] = DIRECTIONS[direction];
    let { row, col } = this.atoms[atom];
    while (!this.isBlocked(row + dr, col + dc)) {
      row += dr;
      col += dc;
    }
    const from = this.atoms[atom];
    return row !== from.row || col !== from.col ? { row, col } : null;
  }

  place(atom, { row, col }) {
    Object.assign(this.atoms[atom], { row, col });
  }

  // whether the molecule is built with this atom as a part of it
  isBuilt(atom) {
    const { goal, rows, cols } = this.level;
    const { row, col, kind } = this.atoms[atom];
    return goal.atoms.some(([gr, gc, gkind]) => {
      const top = row - gr, left = col - gc;
      return gkind === kind && top >= 0 && left >= 0
        && goal.atoms.every(([r, c, k]) => {
          if (top + r >= rows || left + c >= cols)
            return true;
          const other = this.atoms[this.atomAt(top + r, left + c)];
          return other !== undefined && other.kind === k;
        });
    });
  }
}
