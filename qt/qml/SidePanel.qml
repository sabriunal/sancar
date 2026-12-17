// Sancar -- a puzzle game about atoms and molecules.
// SPDX-License-Identifier: GPL-2.0-or-later

// The molecule to build, and the progress of the game: the level, the
// score and the clock.

import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import io.github.sabriunal.Sancar

ColumnLayout {
    spacing: Kirigami.Units.largeSpacing

    Kirigami.Heading {
        Layout.fillWidth: true
        level: 2
        wrapMode: Text.Wrap
        text: Game.levelName
    }

    Controls.Label {
        Layout.fillWidth: true
        // the numbers of the formula are subscripts
        textFormat: Text.RichText
        text: Game.levelFormula
        opacity: 0.7
    }

    GoalView {
        Layout.fillWidth: true
        Layout.preferredHeight: Kirigami.Units.gridUnit * 6
    }

    Kirigami.FormLayout {
        Layout.fillWidth: true

        Controls.Label {
            Kirigami.FormData.label: i18n("Level:")
            visible: !Game.practice
            text: Game.levelNumber
        }
        Controls.Label {
            Kirigami.FormData.label: i18n("Score:")
            visible: !Game.practice
            text: Game.score
        }
        Controls.Label {
            Kirigami.FormData.label: i18n("Time:")
            text: Game.formatTime(Game.elapsed)
            // past the time limit, the level earns no points
            color: Game.timeLimit > 0 && Game.elapsed >= Game.timeLimit
                   ? Kirigami.Theme.negativeTextColor : Kirigami.Theme.textColor
        }
        Controls.Label {
            visible: Game.practice
            text: i18n("Practice")
            font.bold: true
        }
    }

    Item {
        Layout.fillHeight: true
    }
}
