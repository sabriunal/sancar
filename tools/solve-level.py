#!/usr/bin/env python3
# Sancar -- a puzzle game about atoms and molecules.
# Copyright (C) 2026 Sabri Ünal
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Finds the fewest moves that build the molecule of a level, to finish a
# level in a test or for a screenshot. It searches every position the
# atoms can reach, so it is quick on the small levels, as water.atomix,
# and slow on the large ones.
#
# A move is the index of an atom and a direction: the atoms are counted
# from 0 in the order of their rows, then of their columns, as the game
# counts them, and the directions are 0 up, 1 right, 2 down and 3 left.
#
# Usage: tools/solve-level.py [--qt-steps] data/level/water.atomix.xml.in
#        prints the moves as "ATOM,DIRECTION" separated by spaces, or
#        with --qt-steps as steps of tools/screenshots/qt-steps.cpp

import sys
import xml.etree.ElementTree as ET
from collections import deque

DIRECTIONS = [(-1, 0), (0, 1), (1, 0), (0, -1)]


def tiles(level, part):
    found = {}
    for position in level.find(part).findall('position'):
        tile = position.find('tile')
        found[(int(position.get('row')), int(position.get('col')))] = \
            (tile.get('type'), ET.tostring(tile))
    return found


def solve(path):
    level = ET.parse(path).getroot()
    walls = {p for p, (kind, _) in tiles(level, 'environment').items()
             if kind == 'TILE_TYPE_WALL'}
    atoms = sorted((p, tile) for p, (kind, tile) in tiles(level, 'scenario').items()
                   if kind == 'TILE_TYPE_ATOM')
    goal = [(p, tile) for p, (kind, tile) in tiles(level, 'goal').items()
            if kind == 'TILE_TYPE_ATOM']
    kinds = [tile for _, tile in atoms]

    def built(positions):
        at = {p: kinds[i] for i, p in enumerate(positions)}
        (row0, col0), first = goal[0]
        for (row, col), kind in at.items():
            if kind != first:
                continue
            dr, dc = row - row0, col - col0
            if all(at.get((r + dr, c + dc)) == k for (r, c), k in goal):
                return True
        return False

    start = tuple(p for p, _ in atoms)
    previous = {start: None}
    queue = deque([start])
    while queue:
        state = queue.popleft()
        if built(state):
            break
        taken = set(state) | walls
        for i, (row, col) in enumerate(state):
            for d, (dr, dc) in enumerate(DIRECTIONS):
                r, c = row, col
                while (r + dr, c + dc) not in taken:
                    r, c = r + dr, c + dc
                if (r, c) == (row, col):
                    continue
                moved = state[:i] + ((r, c),) + state[i + 1:]
                if moved not in previous:
                    previous[moved] = (state, i, d)
                    queue.append(moved)
    else:
        sys.exit('solve-level: the molecule cannot be built')

    moves = []
    while previous[state]:
        state, atom, direction = previous[state]
        moves.append((atom, direction))
    return list(reversed(moves))


if __name__ == '__main__':
    args = sys.argv[1:]
    qt_steps = '--qt-steps' in args
    files = [a for a in args if a != '--qt-steps']
    if len(files) != 1:
        sys.exit('usage: tools/solve-level.py [--qt-steps] LEVEL')
    moves = solve(files[0])
    if qt_steps:
        print(';'.join('push:%d,%d' % m for m in moves))
    else:
        print(' '.join('%d,%d' % m for m in moves))
