#!/usr/bin/env python3
# Sancar -- a puzzle game about atoms and molecules.
# Copyright (C) 2026 Sabri Ünal
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Checks that what a release changes agrees, as AGENTS.md tells it: the
# version in meson.build is the last one of NEWS, and the last release of
# the metainfo of both applications, with the same date; every release of
# the metainfo is in NEWS, with its date, the newest first; and the
# Turkish translation is whole, without a fuzzy message.
#
# Usage: tests/check-release.py SOURCE-DIR VERSION

import datetime
import os
import re
import sys
import xml.etree.ElementTree as ET

errors = []


def error(text):
    errors.append(text)


def version_key(version):
    return tuple(int(part) for part in version.split('.'))


def news_releases(path):
    """The releases of NEWS, the newest first, with their dates"""
    releases = []
    lines = open(path, encoding='utf-8').read().split('\n')
    for line, under in zip(lines, lines[1:]):
        if not under.startswith('=='):
            continue
        match = re.fullmatch(r'(\d+\.\d+\.\d+) - (\w+ \d+, \d{4})', line)
        if match:
            date = datetime.datetime.strptime(match.group(2), '%B %d, %Y').date()
            releases.append((match.group(1), date.isoformat()))
        elif line != 'Unreleased' and not releases:
            error('NEWS: the heading "%s" is neither a release nor Unreleased' % line)
    return releases


def metainfo_releases(path):
    root = ET.parse(path).getroot()
    return [(r.get('version'), r.get('date')) for r in root.iter('release')]


def joined(strings):
    return ''.join(re.findall(r'"((?:[^"\\]|\\.)*)"', strings))


def untranslated(path):
    """The messages of a catalogue that are not translated or are fuzzy"""
    left = []
    for entry in open(path, encoding='utf-8').read().split('\n\n'):
        if entry.lstrip().startswith('#~'):
            continue
        msgid = re.search(r'(?ms)^msgid ((?:".*?"\n)+)', entry + '\n')
        if msgid is None or joined(msgid.group(1)) == '':
            # the header
            continue
        strings = re.findall(r'(?ms)^msgstr(?:\[\d+\])? ((?:".*?"\n)+)', entry + '\n')
        if (re.search(r'(?m)^#,.*\bfuzzy\b', entry)
                or any(joined(s) == '' for s in strings)):
            left.append(joined(msgid.group(1)))
    return left


def main():
    source, version = sys.argv[1], sys.argv[2]

    news = news_releases(os.path.join(source, 'NEWS'))
    if not news:
        error('NEWS: no release')
    elif news[0][0] != version:
        error('NEWS: the last release is %s, but meson.build tells %s' % (news[0][0], version))
    news_dates = dict(news)

    for name in ['io.github.sabriunal.Sancar.metainfo.xml.in',
                 'io.github.sabriunal.Sancar-qt.metainfo.xml.in']:
        releases = metainfo_releases(os.path.join(source, 'data', name))
        if not releases:
            error('%s: no release' % name)
            continue
        if releases[0][0] != version:
            error('%s: the last release is %s, but meson.build tells %s'
                  % (name, releases[0][0], version))
        for (newer, _), (older, _) in zip(releases, releases[1:]):
            if version_key(newer) <= version_key(older):
                error('%s: the release %s is before %s, not after it' % (name, newer, older))
        for release, date in releases:
            if release not in news_dates:
                error('%s: the release %s is not in NEWS' % (name, release))
            elif news_dates[release] != date:
                error('%s: the release %s is of %s, but of %s in NEWS'
                      % (name, release, date, news_dates[release]))

    for message in untranslated(os.path.join(source, 'po', 'tr.po')):
        error('po/tr.po: not translated, or fuzzy: "%s"' % message)

    for text in errors:
        print(text)
    return 1 if errors else 0


if __name__ == '__main__':
    sys.exit(main())
