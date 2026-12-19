// Sancar -- a puzzle game about atoms and molecules.
// SPDX-License-Identifier: GPL-2.0-or-later

// The levels, to choose one to practice.

import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import io.github.sabriunal.Sancar

Kirigami.ScrollablePage {
    id: page

    // A level is chosen. The window closes the page and plays the level;
    // the row does not, since playing it changes the list, and the row
    // is made again before its handler ends.
    signal levelChosen(int index)

    title: i18n("Select Level")

    header: Controls.Label {
        padding: Kirigami.Units.largeSpacing
        wrapMode: Text.Wrap
        text: Game.levelsDescription
    }

    ListView {
        model: Game.levels

        delegate: Controls.ItemDelegate {
            id: row

            required property var modelData

            // for the tests
            objectName: "level-" + modelData.index
            width: ListView.view.width
            highlighted: modelData.current
            onClicked: page.levelChosen(modelData.index)

            contentItem: RowLayout {
                spacing: Kirigami.Units.largeSpacing

                Controls.Label {
                    Layout.preferredWidth: Kirigami.Units.gridUnit * 1.5
                    horizontalAlignment: Text.AlignRight
                    text: row.modelData.index + 1
                    opacity: 0.7
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 0

                    Controls.Label {
                        Layout.fillWidth: true
                        textFormat: Text.PlainText
                        text: row.modelData.name
                        elide: Text.ElideRight
                    }
                    Controls.Label {
                        Layout.fillWidth: true
                        // the core leaves only subscripts in it
                        textFormat: Text.RichText
                        text: row.modelData.formula
                        font: Kirigami.Theme.smallFont
                        opacity: 0.7
                    }
                }

                Controls.Label {
                    visible: row.modelData.best.length > 0
                    text: row.modelData.best
                    Controls.ToolTip.text: i18n("Best time")
                    Controls.ToolTip.visible: hover.hovered
                    HoverHandler {
                        id: hover
                    }
                }

                Kirigami.Icon {
                    implicitWidth: Kirigami.Units.iconSizes.small
                    implicitHeight: Kirigami.Units.iconSizes.small
                    source: "checkmark"
                    color: Kirigami.Theme.positiveTextColor
                    opacity: row.modelData.finished ? 1 : 0
                    Accessible.name: i18n("Finished")
                }
            }
        }
    }
}
