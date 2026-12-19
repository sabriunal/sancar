#!/usr/bin/env python3
# Sancar -- a puzzle game about atoms and molecules.
# Copyright (C) 2026 Sabri Ünal
# SPDX-License-Identifier: GPL-2.0-or-later
#
# The rules are written twice, in the core and in src/web/rules.js for the
# browser: checks that both do the same on every level, with the levels as
# each of them reads them.
#
# Usage: check-rules.py SOURCES PRINT-RULES GJS

import subprocess
import sys
import tempfile
from itertools import zip_longest
from pathlib import Path

sources, program, gjs = Path(sys.argv[1]), sys.argv[2], sys.argv[3]


def run(*command):
    return subprocess.run(command, check=True, stdout=subprocess.PIPE, text=True).stdout


with tempfile.NamedTemporaryFile('w', suffix='.json') as levels:
    levels.write(run(sys.executable, '-B', str(sources / 'tools/build-web.py'), '--levels'))
    levels.flush()
    core = run(program).splitlines()
    web = run(gjs, '-m', str(sources / 'tests/web/print-rules.js'), levels.name).splitlines()

level = None
for number, (expected, found) in enumerate(zip_longest(core, web), 1):
    if expected and expected.startswith('level '):
        level = expected
    if expected != found:
        sys.exit(f'{level}: line {number}: the core has “{expected}”, the browser “{found}”')

built = [line for line in core if line.startswith('molecule ')]
if not any('0' in line for line in built) or not any('0' not in line for line in built):
    sys.exit('the molecules were all built, or none was')
print(f'{len(core)} lines are the same')
