// Sancar -- a puzzle game about atoms and molecules.
// SPDX-License-Identifier: GPL-2.0-or-later

// The board: the floor, the walls and the atoms of the level, scaled to
// the place it has. An atom is chosen with a click or the keys, and
// pushed with the arrows around it, the arrow keys or a swipe; it slides
// until it hits a wall or another atom.

import QtQuick
import io.github.sabriunal.Sancar

FocusScope {
    id: board

    readonly property int tile: Game.tileSize
    readonly property int size: Game.floorSize * tile

    // the chosen atom, or -1; without one, the cursor of the keys
    property int selected: -1
    property int cursorRow: 0
    property int cursorCol: 0
    property bool cursorShown: false

    // atoms sliding, and the celebration of the built molecule: the
    // player waits for them
    property int sliding: 0
    property bool celebrating: false
    readonly property bool busy: sliding > 0 || celebrating || Game.celebrating

    // grows with every move, so that what depends on the places of the
    // atoms is found again
    property int moves: 0

    // the celebration: the atoms bounce one after the other, from the top
    readonly property int bounceTime: 420
    readonly property int bounceDelay: 70
    readonly property int bounceRest: 250
    property real celebrationTime: -1
    property var celebrationOrder: []

    activeFocusOnTab: true

    function select(index) {
        selected = index
        if (index >= 0) {
            cursorRow = atoms.itemAt(index).row
            cursorCol = atoms.itemAt(index).col
        }
    }

    function push(index, direction) {
        if (busy || Game.paused)
            return
        if (Game.push(index, direction) >= 0)
            moves++
    }

    // the next atom after the cursor, row by row, or the one before it
    function nextAtom(step) {
        let n = Game.rows * Game.cols
        if (n === 0)
            return -1
        let start = cursorRow * Game.cols + cursorCol
        for (let i = 1; i <= n; i++) {
            let place = ((start + step * i) % n + n) % n
            let atom = Game.atomAt(Math.floor(place / Game.cols), place % Game.cols)
            if (atom >= 0)
                return atom
        }
        return -1
    }

    function moveCursorOrAtom(direction) {
        if (selected >= 0) {
            push(selected, direction)
            return
        }
        let row = cursorRow + (direction === SancarGame.Down ? 1 : direction === SancarGame.Up ? -1 : 0)
        let col = cursorCol + (direction === SancarGame.Right ? 1 : direction === SancarGame.Left ? -1 : 0)
        if (row >= 0 && row < Game.rows && col >= 0 && col < Game.cols) {
            cursorRow = row
            cursorCol = col
        }
        cursorShown = true
    }

    Keys.onPressed: event => {
        if (!Game.running || Game.paused)
            return
        if (event.key === Qt.Key_Escape && selected < 0)
            return
        event.accepted = true
        if (busy)
            return

        switch (event.key) {
        case Qt.Key_Left:
            moveCursorOrAtom(SancarGame.Left)
            break
        case Qt.Key_Right:
            moveCursorOrAtom(SancarGame.Right)
            break
        case Qt.Key_Up:
            moveCursorOrAtom(SancarGame.Up)
            break
        case Qt.Key_Down:
            moveCursorOrAtom(SancarGame.Down)
            break
        case Qt.Key_Space:
        case Qt.Key_Return:
        case Qt.Key_Enter:
            if (selected >= 0)
                selected = -1
            else
                select(Game.atomAt(cursorRow, cursorCol))
            cursorShown = true
            break
        case Qt.Key_Escape:
            selected = -1
            break
        case Qt.Key_Tab:
        case Qt.Key_Backtab: {
            // a chosen atom stays chosen, so that the atom to move can be
            // changed with one key
            let atom = nextAtom(event.key === Qt.Key_Tab ? 1 : -1)
            let wasSelected = selected >= 0
            if (atom >= 0) {
                select(atom)
                if (!wasSelected)
                    selected = -1
            }
            cursorShown = true
            break
        }
        default:
            event.accepted = false
        }
    }

    // a new level: nothing is chosen, the cursor is in its middle
    Connections {
        target: Game
        function onLevelChanged() {
            board.selected = -1
            board.cursorShown = false
            board.cursorRow = Math.floor(Game.rows / 2)
            board.cursorCol = Math.floor(Game.cols / 2)
            board.celebrating = false
            board.celebrationTime = -1
            board.moves++
        }
        function onMoleculeBuilt(delay) {
            board.selected = -1
            board.cursorShown = false
            board.celebrating = true
            celebrationStart.interval = Math.max(delay, 1)
            celebrationStart.start()
        }
    }

    Connections {
        target: Game.atoms
        function onDataChanged() {
            board.moves++
        }
    }

    Timer {
        id: celebrationStart
        onTriggered: {
            let order = []
            for (let i = 0; i < atoms.count; i++)
                order.push(i)
            order.sort((a, b) => {
                let ia = atoms.itemAt(a), ib = atoms.itemAt(b)
                return ia.y !== ib.y ? ia.y - ib.y : ia.x - ib.x
            })
            let rank = []
            order.forEach((atom, position) => rank[atom] = position)
            board.celebrationOrder = rank
            celebration.to = board.bounceTime + board.bounceRest
                             + Math.max(atoms.count - 1, 0) * board.bounceDelay
            celebration.duration = celebration.to
            celebration.start()
        }
    }

    NumberAnimation {
        id: celebration
        target: board
        property: "celebrationTime"
        from: 0
        onFinished: {
            board.celebrationTime = -1
            board.celebrating = false
            Game.celebrationDone()
        }
    }

    // how much an atom has grown while it bounces
    function bounceScale(index) {
        if (celebrationTime < 0 || celebrationOrder[index] === undefined)
            return 1
        let t = (celebrationTime - celebrationOrder[index] * bounceDelay) / bounceTime
        return t > 0 && t < 1 ? 1 + 0.3 * Math.sin(Math.PI * t) : 1
    }

    // the board, drawn at the size of the tiles and scaled
    Item {
        id: canvas

        width: board.size
        height: board.size
        anchors.centerIn: parent
        scale: Math.min(board.width / board.size, board.height / board.size)

        Repeater {
            model: Game.floorSize * Game.floorSize

            Image {
                required property int index

                x: (index % Game.floorSize) * board.tile
                y: Math.floor(index / Game.floorSize) * board.tile
                width: board.tile
                height: board.tile
                source: Game.floorSource
                sourceSize: Qt.size(board.tile * 4, board.tile * 4)
                smooth: true
                mipmap: true
            }
        }

        // the walls, and their shadows, which the atoms slide over
        Repeater {
            model: Game.tiles

            Image {
                required property var modelData

                x: (modelData.col + Game.colOffset) * board.tile
                y: (modelData.row + Game.rowOffset) * board.tile
                z: modelData.shadow ? 0 : 2
                width: board.tile
                height: board.tile
                source: modelData.source
                sourceSize: Qt.size(board.tile * 4, board.tile * 4)
                smooth: true
                mipmap: true
            }
        }

        Repeater {
            id: atoms

            model: Game.atoms

            Image {
                id: atom

                required property int index
                required property int row
                required property int col
                required property string image
                required property int duration

                x: (col + Game.colOffset) * board.tile
                y: (row + Game.rowOffset) * board.tile
                z: 1
                width: board.tile
                height: board.tile
                visible: !Game.paused
                source: image
                sourceSize: Qt.size(board.tile * 4, board.tile * 4)
                smooth: true
                mipmap: true
                scale: board.bounceScale(index)

                Behavior on x {
                    enabled: atom.duration > 0
                    NumberAnimation {
                        duration: atom.duration
                        easing.type: Easing.InOutSine
                        onRunningChanged: board.sliding += running ? 1 : -1
                    }
                }
                Behavior on y {
                    enabled: atom.duration > 0
                    NumberAnimation {
                        duration: atom.duration
                        easing.type: Easing.InOutSine
                        onRunningChanged: board.sliding += running ? 1 : -1
                    }
                }

                // a click chooses the atom, or lets it go; a swipe pushes it
                MouseArea {
                    property point pressed
                    property bool swiped

                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    enabled: Game.playable && !Game.paused

                    onPressed: mouse => {
                        board.forceActiveFocus()
                        pressed = Qt.point(mouse.x, mouse.y)
                        swiped = false
                    }
                    onPositionChanged: mouse => {
                        let dx = mouse.x - pressed.x, dy = mouse.y - pressed.y
                        if (swiped || Math.max(Math.abs(dx), Math.abs(dy)) < 0.3 * board.tile)
                            return
                        swiped = true
                        board.select(atom.index)
                        board.push(atom.index, Math.abs(dx) > Math.abs(dy)
                                   ? (dx > 0 ? SancarGame.Right : SancarGame.Left)
                                   : (dy > 0 ? SancarGame.Down : SancarGame.Up))
                    }
                    onClicked: {
                        if (swiped || board.busy)
                            return
                        if (board.selected === atom.index)
                            board.selected = -1
                        else
                            board.select(atom.index)
                    }
                }
            }
        }

        // the cursor: on the chosen atom, which it follows, or where the
        // keys put it
        Image {
            id: cursor

            readonly property Item atom: board.selected >= 0 ? atoms.itemAt(board.selected) : null

            x: atom ? atom.x : (board.cursorCol + Game.colOffset) * board.tile
            y: atom ? atom.y : (board.cursorRow + Game.rowOffset) * board.tile
            z: 3
            width: board.tile
            height: board.tile
            visible: Game.running && !Game.paused && !board.celebrating
                     && (atom !== null || board.cursorShown)
            source: Game.cursorSource
            sourceSize: Qt.size(board.tile * 4, board.tile * 4)
            smooth: true
            mipmap: true
        }

        // the arrows around the chosen atom, where it can go
        Repeater {
            model: 4

            Image {
                id: arrow

                required property int index
                readonly property Item atom: cursor.atom
                readonly property int dx: index === SancarGame.Right ? 1 : index === SancarGame.Left ? -1 : 0
                readonly property int dy: index === SancarGame.Down ? 1 : index === SancarGame.Up ? -1 : 0

                x: atom ? atom.x + dx * board.tile : 0
                y: atom ? atom.y + dy * board.tile : 0
                z: 3
                width: board.tile
                height: board.tile
                visible: atom !== null && !board.busy && !Game.paused
                         && board.moves >= 0 && Game.canPush(board.selected, index)
                source: Game.arrowSources[index]
                sourceSize: Qt.size(board.tile * 4, board.tile * 4)
                smooth: true
                mipmap: true

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        board.forceActiveFocus()
                        board.push(board.selected, arrow.index)
                    }
                }
            }
        }
    }
}
