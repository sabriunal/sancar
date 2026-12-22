#!/usr/bin/env python3
# Sancar -- a puzzle game about atoms and molecules.
# Copyright (C) 2026 Sabri Ünal
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Plays the game of the browser in a Firefox of its own, without a screen:
# with swipes, clicks and keys, on a desktop and a phone, and without a
# network. Firefox is driven with its Marionette protocol, so that nothing
# else is needed.
#
# Usage: tests/web/play.py [--shots FOLDER] [PAGE FOLDER], by default _web

import argparse
import base64
import functools
import http.server
import json
import socket
import subprocess
import tempfile
import threading
import time
from pathlib import Path

TOP = Path(__file__).resolve().parent.parent.parent
KEYS = {'Up': '\ue013', 'Right': '\ue014', 'Down': '\ue015', 'Left': '\ue012', 'Tab': '\ue004',
        'Escape': '\ue00c', 'Enter': '\ue007', 'Ctrl': '\ue009'}
ARROWS = ['Up', 'Right', 'Down', 'Left']


# the site, and the page of Sancar from its template, as /sancar.html
class QuietHandler(http.server.SimpleHTTPRequestHandler):
    def do_GET(self):
        if self.path != '/sancar.html':
            return super().do_GET()
        page = (TOP / 'data/flatpak/index.html.in').read_bytes()
        self.send_response(200)
        self.send_header('Content-Type', 'text/html; charset=utf-8')
        self.send_header('Content-Length', str(len(page)))
        self.end_headers()
        self.wfile.write(page)

    def log_message(self, *args):
        pass


class Browser:
    def __init__(self, profile):
        (profile / 'user.js').write_text('user_pref("marionette.port", 0);\n'
                                         'user_pref("intl.accept_languages", "en");\n')
        port = profile / 'MarionetteActivePort'
        # that of a Firefox that was closed
        port.unlink(missing_ok=True)
        self.process = subprocess.Popen(
            ['firefox', '--headless', '--no-remote', '--profile', str(profile), '--marionette'],
            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        deadline = time.monotonic() + 60
        while True:
            try:
                self.socket = socket.create_connection(('127.0.0.1', int(port.read_text())))
                break
            except (OSError, ValueError):
                if time.monotonic() > deadline or self.process.poll() is not None:
                    self.close()
                    raise RuntimeError('Firefox did not start')
                time.sleep(0.1)
        self.socket.settimeout(60)
        self.stream = self.socket.makefile('rb')
        self.number = 0
        self.read()
        self.command('WebDriver:NewSession', capabilities={'alwaysMatch': {}})

    # quits as when its window is closed: what the page keeps is written to
    # the disk a little later, and is lost when Firefox is killed before
    def quit(self):
        self.command('Marionette:Quit', flags=['eAttemptQuit'])
        self.process.wait(30)

    def close(self):
        self.process.terminate()
        self.process.wait(30)

    def read(self):
        length = b''
        while (byte := self.stream.read(1)) != b':':
            if not byte:
                raise RuntimeError('Firefox has ended')
            length += byte
        return json.loads(self.stream.read(int(length)))

    def command(self, name, **parameters):
        self.number += 1
        message = json.dumps([0, self.number, name, parameters]).encode()
        self.socket.sendall(b'%d:%s' % (len(message), message))
        _, _, error, result = self.read()
        if error:
            raise RuntimeError(error['message'])
        return result

    def js(self, script, *args):
        return self.command('WebDriver:ExecuteScript', script=script, args=list(args))['value']

    # waits until the expression is true
    def until(self, expression, *args):
        deadline = time.monotonic() + 20
        while not self.js('return ' + expression, *args):
            if time.monotonic() > deadline:
                raise AssertionError('never true: ' + expression)
            time.sleep(0.02)

    def click(self, selector):
        self.js('document.querySelector(arguments[0]).click()', selector)

    def text(self, selector):
        return self.js('return document.querySelector(arguments[0]).textContent', selector)

    def shown(self, selector):
        return self.js('return document.querySelector(arguments[0]).getClientRects().length > 0', selector)

    def resize(self, width, height):
        self.command('WebDriver:SetWindowRect', width=width, height=height)

    def key(self, *keys):
        keys = [KEYS.get(k, k) for k in keys]
        self.command('WebDriver:PerformActions', actions=[{
            'type': 'key', 'id': 'keyboard',
            'actions': [{'type': 'keyDown', 'value': k} for k in keys]
            + [{'type': 'keyUp', 'value': k} for k in reversed(keys)]}])

    # presses on the middle of an element, and drags by tiles
    def press(self, selector, right=0, down=0, pointer='mouse'):
        x, y, width = self.js('''const r = document.querySelector(arguments[0]).getBoundingClientRect();
                                 return [r.x + r.width / 2, r.y + r.height / 2, r.width]''', selector)
        steps = [{'type': 'pointerMove', 'x': round(x), 'y': round(y), 'duration': 0},
                 {'type': 'pointerDown', 'button': 0}]
        if right or down:
            steps.append({'type': 'pointerMove', 'x': round(x + right * width),
                          'y': round(y + down * width), 'duration': 50})
        steps.append({'type': 'pointerUp', 'button': 0})
        self.command('WebDriver:PerformActions', actions=[{
            'type': 'pointer', 'id': pointer, 'parameters': {'pointerType': pointer}, 'actions': steps}])


PLACE = '''(() => { const s = document.querySelector(`[data-atom="${arguments[0]}"]`).style;
                    return s.getPropertyValue("--r") + "," + s.getPropertyValue("--c"); })()'''


class Player:
    def __init__(self, browser, url, shots):
        self.browser = browser
        self.url = url
        self.shots = shots

    def shot(self, name):
        if self.shots:
            picture = self.browser.command('WebDriver:TakeScreenshot', full=False)['value']
            (self.shots / f'{name}.png').write_bytes(base64.b64decode(picture))

    def load(self):
        self.browser.command('WebDriver:Navigate', url=self.url)
        self.browser.js('''window.errors = [];
                           addEventListener("error", e => errors.push(e.message));
                           addEventListener("unhandledrejection", e => errors.push(String(e.reason)));''')

    def place(self, atom):
        return self.browser.js('return ' + PLACE, atom)

    # the atom is there, and can be pushed again
    def settled(self, atom, place):
        self.browser.until(PLACE + ''' === arguments[1]
            && !document.querySelector(".atom").parentNode.getAnimations({ subtree: true }).length''', atom, place)

    def choose(self, atom):
        b = self.browser
        if b.js('return !!document.querySelector(".arrow:not([hidden])")'):
            b.key('Escape')
        b.press(f'[data-atom="{atom}"]')
        b.until('!!document.querySelector(".arrow:not([hidden])")')

    def play(self):
        b = self.browser
        b.resize(1100, 800)
        self.load()
        assert b.shown('#start') and b.shown('#tips') and not b.shown('#stats')
        self.shot('start')

        # the language, with a button that shows the one it changes to
        assert b.text('#language') == 'TR' and b.shown('#language')
        b.click('#language')
        assert b.text('#language') == 'EN' and b.js('return document.documentElement.lang') == 'tr'
        assert b.text('#new') == 'Yeni Oyun', b.text('#new')
        self.shot('start-tr')
        b.click('#language')
        assert b.text('#new') == 'New Game'

        # a swipe, undone and made again
        b.key('n')
        assert b.text('#title') == 'Water'
        moves = [tuple(map(int, move.split(','))) for move in subprocess.check_output(
            [TOP / 'tools/solve-level.py', TOP / 'data/level/water.atomix.xml.in'], text=True).split()]
        atom, direction = moves[0]
        first = self.place(atom)
        down, right = [(-1, 0), (0, 1), (1, 0), (0, -1)][direction]
        b.press(f'[data-atom="{atom}"]', right, down, 'touch')
        b.until(PLACE + ' !== arguments[1]', atom, first)
        second = self.place(atom)
        self.settled(atom, second)
        b.until('!!JSON.parse(localStorage.getItem("sancar-game")).moves.length')
        b.key('Ctrl', 'z')
        self.settled(atom, first)
        b.until('!JSON.parse(localStorage.getItem("sancar-game")).moves.length')
        b.key('Ctrl', 'y')
        self.settled(atom, second)
        b.until('!!JSON.parse(localStorage.getItem("sancar-game")).moves.length')

        # the game is continued after the page was left
        self.load()
        assert b.shown('#saved') and b.text('#saved-molecule') == 'Water'
        self.shot('saved')
        b.click('#continue')
        assert self.place(atom) == second

        # paused, the atoms are hidden and the clock stands still
        b.key('p')
        assert b.shown('#resume') and b.text('#title') == 'Paused'
        assert b.js('return getComputedStyle(document.querySelector(".atom")).visibility') == 'hidden'
        self.shot('paused')
        b.js('document.documentElement.classList.add("dark")')
        self.shot('paused-dark')
        b.js('document.documentElement.classList.remove("dark")')
        b.click('#resume')
        assert not b.shown('#resume')

        # How far the atoms are from their places while they bounce, which is
        # only for a moment: the page looks at them itself, in each frame
        # after the last of them has slid to its place.
        b.js('''window.bounces = [];
            (function look() {
              const atoms = [...document.querySelectorAll(".atom")];
              const sliding = atoms.some(e => e.getAnimations().some(a => a instanceof CSSTransition));
              if (document.querySelector(".bounce") && !sliding) {
                const b = document.getElementById("board").getBoundingClientRect(), t = b.width / 15;
                const off = (place, from, size, start) => Math.abs(place + size / 2 - start - (+from + 0.5) * t);
                bounces.push(Math.max(...atoms.map(e => {
                  const r = e.firstChild.getBoundingClientRect(), s = e.style;
                  return Math.max(off(r.x, s.getPropertyValue("--c"), r.width, b.x),
                                  off(r.y, s.getPropertyValue("--r"), r.height, b.y));
                })));
              }
              requestAnimationFrame(look);
            })();''')

        # the rest: the first with an arrow, the others with the keys
        for number, (atom, direction) in enumerate(moves[1:]):
            before = self.place(atom)
            self.choose(atom)
            if number == 0:
                self.shot('selected')
                b.press(f'[data-arrow="{direction}"]')
            else:
                b.key(ARROWS[direction])
            b.until(PLACE + ' !== arguments[1]', atom, before)
            if number < len(moves) - 2:
                self.settled(atom, self.place(atom))
                b.until('!!document.querySelector(".arrow:not([hidden])")')

        b.until('bounces.length > 0')
        self.shot('celebration')
        b.until('document.getElementById("title").textContent === "Methane"')
        assert b.js('return Math.max(...bounces)') < 2, b.js('return bounces')
        score = int(b.text('#score'))
        assert 0 < score <= 300 and f'{score} points earned' in b.text('#toast'), b.text('#toast')

        # the score is one of the best, with the name that is typed
        b.click('#menu')
        self.shot('menu')
        b.click('#end')
        assert b.shown('#scores-list input') and b.text('#scores-title') == 'Congratulations!'
        for letter in 'Ada':
            b.key(letter)
        self.shot('scores')
        b.key('Enter')
        b.until('!document.querySelector("dialog[open]")')
        assert b.js('return localStorage.getItem("sancar-game")') == 'null' and not b.shown('#saved')
        b.click('#scores')
        assert b.text('#scores-list') == f'1Ada{score}', b.text('#scores-list')
        b.js('document.getElementById("scores-dialog").close()')

        # a level that is practiced ends the scored game
        b.key('n')
        b.key('l')
        assert b.js('return document.querySelectorAll("#levels button").length') == 19
        self.shot('levels')
        b.js('document.querySelectorAll("#levels button")[2].click()')
        assert b.text('#score') == 'Practice' and b.text('#title') == 'Methanol'
        assert b.js('return localStorage.getItem("sancar-game")') == 'null'

        # Tab goes to an atom, Enter chooses it, and Escape leaves the board
        b.key('Tab')
        b.key('Enter')
        b.until('!!document.querySelector(".arrow:not([hidden])")')
        b.key('Escape')
        b.key('Escape')
        assert b.js('return document.activeElement.id') == 'menu'
        b.key('?')
        assert b.js('return document.querySelectorAll("#shortcuts-list tr").length') == 11
        self.shot('shortcuts')
        b.key('Escape')
        b.until('!document.querySelector("dialog[open]")')

        # the button of the header changes between light and dark
        assert b.js('return [...document.querySelectorAll("header button")].slice(-4).map(e => e.id)') \
            == ['language', 'light-dark', 'select', 'menu']
        dark = 'return document.documentElement.classList.contains("dark")'
        was = b.js(dark)
        for expected in (not was, was):
            b.click('#light-dark')
            assert b.js(dark) == expected
            assert b.js('return document.getElementById("style").value') == ('dark' if expected else 'light')
            assert b.js('return document.getElementById("light-dark").title') == ('Light' if expected else 'Dark')
            assert b.shown('.sun') == expected and b.shown('.moon') != expected
            self.shot('header-dark' if expected else 'header-light')

        # each style has its floor
        floors = set()
        for style in ('light', 'dark'):
            for contrast in (False, True):
                b.js('''const set = (id, key, value) => { const e = document.getElementById(id);
                          e[key] = value; e.dispatchEvent(new Event("change")); };
                        set("style", "value", arguments[0]); set("contrast", "checked", arguments[1]);''',
                     style, contrast)
                floors.add(b.js('return document.getElementById("board").style.backgroundImage'))
                self.shot(f'{style}-contrast' if contrast else style)
        assert len(floors) == 4

        # every level fits, on a desktop and on a phone
        for size in ((1100, 800), (500, 860), (860, 500)):
            b.resize(*size)
            for level in range(19):
                b.js('document.getElementById("select").click()')
                b.js('document.querySelectorAll("#levels button")[arguments[0]].click()', level)
                assert b.js('''const b = document.getElementById("board").getBoundingClientRect();
                    const inside = (r, o) => r.x >= o.x - 1 && r.y >= o.y - 1 && r.right <= o.right + 1
                                             && r.bottom <= o.bottom + 1;
                    const page = { x: 0, y: 0, right: innerWidth, bottom: innerHeight };
                    return b.width > 200 && inside(b, page)
                      && inside(document.getElementById("goal").getBoundingClientRect(), page)
                      && [...document.querySelectorAll("#board .wall, #board .atom")]
                           .every(e => inside(e.getBoundingClientRect(), b))'''), (size, level)
            self.shot('%dx%d' % size)

        # upright, the molecule is below the board and the moves below it,
        # and the statistics are shown over the board when asked for
        b.resize(500, 860)
        assert b.js('''const y = id => document.getElementById(id).getBoundingClientRect();
            return y("title").bottom <= y("board").top && y("board").bottom <= y("goal").top
              && y("goal").bottom <= y("undo").top && y("undo").bottom <= innerHeight;''')
        visible = '(getComputedStyle(document.getElementById("stats")).visibility === "visible")'
        for close in ('#show-stats', '#veil'):
            assert not b.js('return ' + visible)
            b.press('#show-stats', pointer='touch')
            b.until(visible + ' && !document.getElementById("stats").getAnimations().length')
            assert b.js('''const r = document.getElementById("stats").getBoundingClientRect();
                return r.left > 0 && Math.abs(r.right - innerWidth) < 1;''')
            self.shot('statistics')
            b.click(close)
            b.until('!' + visible)
        # the window of Firefox is never as small as a phone: a frame is
        b.js('''const f = document.createElement("iframe"); f.id = "phone"; f.src = location.href;
                f.style = "position:fixed;left:0;top:0;z-index:99;border:0;width:360px;height:480px";
                f.onload = () => {
                  const d = f.contentDocument;
                  d.getElementById("select").click();
                  d.querySelectorAll("#levels button")[17].click();
                  f.className = "loaded";
                };
                document.body.append(f);''')
        b.until('!!document.querySelector("#phone.loaded")')
        self.shot('phone-360')
        widths = b.js('''const d = document.getElementById("phone").contentDocument;
            return [d.documentElement.scrollWidth, d.getElementById("title").clientWidth,
                    d.getElementById("menu").getBoundingClientRect().right];''')
        for size in ((360, 640), (640, 360), (320, 568)):
            b.js('document.getElementById("phone").style.width = arguments[0] + "px";'
                 'document.getElementById("phone").style.height = arguments[1] + "px"', *size)
            sides = b.js('''const d = document.getElementById("phone").contentDocument;
                const r = id => d.getElementById(id).getBoundingClientRect();
                const b = r("board"), g = r("goal"), u = r("show-stats");
                return [b.width, b.left, g.right, Math.max(b.bottom, g.bottom, u.bottom), u.width];''')
            assert sides[0] >= 200 and sides[1] >= 0 and sides[2] <= size[0] and sides[3] <= size[1] \
                and sides[4] > 0, (size, sides)
            self.shot('phone-%dx%d' % size)
        assert widths[0] <= 360 and widths[1] >= 80 and widths[2] <= 360, widths
        assert b.js('return errors') == [], b.js('return errors')

        # a game that was begun is left as it is
        self.load()
        b.key('n')
        b.until('!!JSON.parse(localStorage.getItem("sancar-game"))')
        return score

    # the page of Sancar has each text in both languages, and the choice of
    # one there is that of the game too
    def visit_page(self):
        b = self.browser
        page = self.url + 'sancar.html'
        visible = """return [...document.querySelectorAll("body [lang]")]
                       .filter(e => e.getClientRects().length).map(e => e.lang)"""
        b.resize(1100, 800)
        b.command('WebDriver:Navigate', url=page)
        # beside each text in English is the one in Turkish
        assert b.js("""return [...document.querySelectorAll("body [lang=en]")].every(e =>
            e.nextElementSibling?.lang === "tr" && e.nextElementSibling.tagName === e.tagName)""")
        english = b.js(visible)
        assert english and set(english) == {'en'}, english
        self.shot('page')
        b.click('.language')
        turkish = b.js(visible)
        assert len(turkish) == len(english) and set(turkish) == {'tr'}, turkish
        texts = b.js("""return [document.title, document.querySelector(".copy").textContent,
            ...[...document.querySelectorAll("meta[name=description], .shot img, svg[aria-label]")]
              .map(e => e.content ?? e.alt ?? e.getAttribute("aria-label"))]""")
        assert len(texts) == 6 and 'undefined' not in texts and texts[1] == 'Kopyala', texts
        self.shot('page-tr')
        b.resize(500, 860)
        assert b.js('return document.documentElement.scrollWidth <= innerWidth')
        self.shot('page-tr-phone')
        b.resize(1100, 800)
        self.load()
        assert b.text('#new') == 'Yeni Oyun'
        b.click('#language')
        b.command('WebDriver:Navigate', url=page)
        assert b.text('.language') == 'Türkçe' and set(b.js(visible)) == {'en'}

    # the scores, the name of the player, the best times and the game are
    # still there after the browser was closed
    def play_again(self, score):
        b = self.browser
        b.resize(1100, 800)
        self.load()
        assert b.shown('#saved') and b.text('#saved-molecule') == 'Water'
        b.click('#scores')
        assert b.text('#scores-list') == f'1Ada{score}', b.text('#scores-list')
        self.shot('scores-kept')
        b.js('document.getElementById("scores-dialog").close()')
        assert b.js('return "Water" in JSON.parse(localStorage.getItem("sancar-best"))')
        assert b.js('return JSON.parse(localStorage.getItem("sancar-name"))') == 'Ada'

    # without the site, the page that was kept is played
    def play_offline(self, stop):
        b = self.browser
        # the first page loaded with it has the page kept
        assert b.command('WebDriver:ExecuteAsyncScript', args=[], script='''
            const done = arguments[arguments.length - 1];
            navigator.serviceWorker.ready.then(() => caches.open("sancar-play"))
              .then(cache => cache.keys()).then(keys => done(keys.length));''')['value'] >= 3
        stop()
        self.load()
        assert b.shown('#start')
        b.key('n')
        assert b.text('#title') == 'Water'


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--shots', type=Path)
    parser.add_argument('folder', nargs='?', type=Path, default=TOP / '_web')
    args = parser.parse_args()
    if args.shots:
        args.shots.mkdir(parents=True, exist_ok=True)

    server = http.server.ThreadingHTTPServer(
        ('127.0.0.1', 0), functools.partial(QuietHandler, directory=str(args.folder)))
    server.daemon_threads = True
    threading.Thread(target=server.serve_forever, daemon=True).start()

    def stop():
        server.shutdown()
        server.server_close()

    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as profile:
        browser = Browser(Path(profile))
        try:
            player = Player(browser, f'http://127.0.0.1:{server.server_port}/', args.shots)
            player.visit_page()
            score = player.play()
            browser.quit()
            player.browser = browser = Browser(Path(profile))
            player.play_again(score)
            player.play_offline(stop)
        finally:
            browser.close()
    print('The game was played in Firefox')


if __name__ == '__main__':
    main()
