#!/usr/bin/env python3
# Sancar -- a puzzle game about atoms and molecules.
# Copyright (C) 2026 Sabri Ünal
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Builds the game for the browser from src/web into a folder. Its page has
# the levels of data/level, the images of data/themes and the translations
# of po/tr.po in it, so that it can be opened as a file too; the other
# files let it be installed, and played without a network.
#
# Usage: tools/build-web.py [FOLDER]     by default _web
#        tools/build-web.py --levels     prints the levels as JSON, as the
#                                        page has them, for the tests

import ast
import base64
import json
import re
import shutil
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

TOP = Path(__file__).resolve().parent.parent

# as wall_map in src/core/playfield.c: the walls around a wall, above it 1,
# on its right 2, below it 4 and on its left 8, give its image
WALLS = ['wall-single', 'wall-vertical-bottom-end', 'wall-horizontal-left-end', 'wall-bottom-left',
         'wall-vertical-top-end', 'wall-vertical', 'wall-top-left', 'wall-vertical-rightx',
         'wall-horizontal-right-end', 'wall-bottom-right', 'wall-horizontal', 'wall-horizontal-topx',
         'wall-top-right', 'wall-vertical-leftx', 'wall-horizontal-bottomx', 'wall-single']

# as convert_shadow_tiles there: walls on the top left, the left and the top
SHADOWS = {(False, False, True): 'shadow-top-left', (False, True, False): 'shadow-left-top',
           (True, False, False): 'shadow-bottom-right', (True, True, False): 'shadow-left',
           (True, False, True): 'shadow-top'}


def tiles(part):
    found = []
    for position in part.findall('position'):
        tile = position.find('tile')
        layers = [e.text.strip() for e in tile.findall('underlay')] + [tile.get('base')] \
            + [e.text.strip() for e in tile.findall('overlay')]
        found.append((int(position.get('row')), int(position.get('col')), tile.get('type'), ' '.join(layers)))
    return sorted(found)


def atoms(part):
    return [(r, c, layers) for r, c, kind, layers in tiles(part) if kind == 'TILE_TYPE_ATOM']


def read_level(path):
    level = ET.parse(path).getroot()
    environment, goal = level.find('environment'), level.find('goal')
    rows, cols = int(environment.get('n_rows')), int(environment.get('n_columns'))
    walls = {(r, c) for r, c, kind, _ in tiles(environment) if kind == 'TILE_TYPE_WALL'}
    formula = level.get('formula')
    if '<' in re.sub(r'</?su[bp]>', '', formula):
        sys.exit(f'build-web: {path}: the formula has other markup than <sub> and <sup>')

    images, shadows = [], []
    for r in range(rows + 1):
        for c in range(cols + 1):
            if (r, c) in walls:
                around = [(r - 1, c), (r, c + 1), (r + 1, c), (r, c - 1)]
                images.append((r, c, WALLS[sum(1 << i for i, p in enumerate(around) if p in walls)]))
                continue
            corner, left, top = (r - 1, c - 1) in walls, (r, c - 1) in walls, (r - 1, c) in walls
            shadow = 'shadow-top-left-both' if left and top else SHADOWS.get((corner, left, top))
            if shadow:
                shadows.append((r, c, shadow))

    return {'name': level.get('_name') or level.get('name'), 'formula': formula, 'rows': rows, 'cols': cols,
            'walls': sorted(walls), 'tiles': images, 'shadows': shadows,
            'atoms': atoms(level.find('scenario')),
            'goal': {'rows': int(goal.get('n_rows')), 'cols': int(goal.get('n_columns')), 'atoms': atoms(goal)}}


def read_levels():
    folder = TOP / 'data/level'
    found = {level['name']: level for level in map(read_level, sorted(folder.glob('*.atomix.xml.in')))
             if level['name']}
    order = ET.parse(folder / 'sequence').getroot()
    return [found[level.get('name')] for level in order.findall('level')]


def data_uri(path):
    return 'data:image/svg+xml;base64,' + base64.b64encode(path.read_bytes()).decode()


def read_images():
    return {folder.name: {path.stem: data_uri(path) for path in sorted(folder.glob('*.svg'))}
            for folder in sorted((TOP / 'data/themes').iterdir()) if folder.is_dir()}


# the translations, also of the texts without the mnemonics of the
# applications; a text with a plural has one translation, for all numbers
def read_turkish():
    texts = {}
    for entry in (TOP / 'po/tr.po').read_text().split('\n\n'):
        found = {}
        for key, value in re.findall(r'^(msg\w+(?:\[0\])?) ((?:"(?:[^"\\]|\\.)*"\n?)+)', entry, re.M):
            found[key] = ''.join(ast.literal_eval(line) for line in value.splitlines())
        translation = found.get('msgstr') or found.get('msgstr[0]')
        for key in ('msgid', 'msgid_plural'):
            if found.get(key) and translation and 'fuzzy' not in entry.split('msg')[0]:
                texts[found[key]] = translation
    for source, translation in list(texts.items()):
        texts.setdefault(source.replace('_', ''), translation.replace('_', ''))
    return texts


# the texts of the page: those it has in data-text, and those game.js
# gives to the functions that translate them
def find_texts(page, script):
    string = r'"((?:[^"\\]|\\.)*)"'
    found = set(re.findall(r'data-text="([^"]+)"', page))
    for first, second in re.findall(r'\b(?:text|translate|format|plural)\(\s*' + string
                                    + r'(?:,\s*' + string + ')?', script):
        found |= {first, second} - {''}
    return found


def main():
    web = TOP / 'src/web'
    levels = read_levels()
    if sys.argv[1:] == ['--levels']:
        print(json.dumps(levels))
        return
    script = '\n'.join(re.sub(r'^export |^import .*\n', '', (web / name).read_text(), flags=re.M)
                       for name in ('rules.js', 'game.js'))
    page = (web / 'index.html').read_text()
    turkish = read_turkish()
    wanted = find_texts(page, script) | {level['name'] for level in levels}
    missing = sorted(t for t in wanted if t not in turkish)
    if missing:
        sys.exit('build-web: not translated: ' + ', '.join(missing))

    data = {'levels': levels, 'images': read_images(),
            'turkish': {t: turkish[t] for t in sorted(wanted)}}
    text = json.dumps(data, ensure_ascii=False, separators=(',', ':')).replace('</', '<\\/')
    for name, value in (('@STYLE@', (web / 'style.css').read_text()),
                        ('@SCRIPT@', f'const DATA = {text};\n{script}')):
        page = page.replace(name, value)

    folder = Path(sys.argv[1]) if len(sys.argv) > 1 else TOP / '_web'
    folder.mkdir(parents=True, exist_ok=True)
    (folder / 'index.html').write_text(page)
    for name in ('sw.js', 'manifest.webmanifest'):
        shutil.copyfile(web / name, folder / name)
    shutil.copyfile(TOP / 'data/icons/io.github.sabriunal.Sancar.svg', folder / 'icon.svg')
    print(f'{folder}/index.html: {len(levels)} levels, {len(page.encode()) // 1024} KiB')


if __name__ == '__main__':
    main()
