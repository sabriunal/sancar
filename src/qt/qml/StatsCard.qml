// Sancar -- a puzzle game about atoms and molecules.
// SPDX-License-Identifier: GPL-2.0-or-later

// The statistics of the game played, as in the sidebar of the GTK
// application: a heading, and a card with the level, the molecule, its
// formula, the score and the clock.

import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import io.github.sabriunal.Sancar

ColumnLayout {
    spacing: Kirigami.Units.largeSpacing

    Kirigami.Heading {
        Layout.fillWidth: true
        level: 4
        text: i18n("Statistics")
    }

    Rectangle {
        Layout.fillWidth: true
        implicitHeight: grid.implicitHeight + 2 * grid.anchors.margins
        radius: Kirigami.Units.cornerRadius
        Kirigami.Theme.colorSet: Kirigami.Theme.View
        Kirigami.Theme.inherit: false
        color: Kirigami.Theme.backgroundColor
        border.color: Kirigami.ColorUtils.linearInterpolation(
            Kirigami.Theme.backgroundColor, Kirigami.Theme.textColor, 0.15)

        GridLayout {
            id: grid

            anchors.fill: parent
            anchors.margins: Kirigami.Units.largeSpacing
            columns: 2
            rowSpacing: Kirigami.Units.smallSpacing
            columnSpacing: Kirigami.Units.largeSpacing

            component Name: Controls.Label {
                Layout.alignment: Qt.AlignRight | Qt.AlignTop
                opacity: 0.55
            }
            component Value: Controls.Label {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignLeft | Qt.AlignTop
                wrapMode: Text.Wrap
            }

            Name { text: i18n("Level:") }
            Value { text: Game.levelNumber }

            Name { text: i18n("Molecule:") }
            Value {
                textFormat: Text.PlainText
                text: Game.levelName
            }

            Name { text: i18n("Formula:") }
            // the numbers of the formula are subscripts; the core leaves no
            // other markup in it
            Value {
                textFormat: Text.RichText
                text: Game.levelFormula
            }

            Name { text: i18n("Score:") }
            // a practice game earns no points
            Value { text: Game.practice ? i18n("Practice") : Game.score }

            Name { text: i18n("Time:") }
            // past the time limit, the level earns no points
            Value {
                text: Game.formatClock(Game.elapsed)
                color: Game.timeLimit > 0 && Game.elapsed >= Game.timeLimit
                       ? Kirigami.Theme.neutralTextColor : Kirigami.Theme.textColor
            }
        }
    }
}
