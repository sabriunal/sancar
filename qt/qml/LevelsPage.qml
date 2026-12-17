// Sancar -- a puzzle game about atoms and molecules.
// SPDX-License-Identifier: GPL-2.0-or-later

// The levels, to choose one to practice.

import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import io.github.sabriunal.Sancar

Kirigami.ScrollablePage {
    title: i18n("Select Level")

    header: Controls.Label {
        padding: Kirigami.Units.largeSpacing
        wrapMode: Text.Wrap
        text: i18n("A level chosen here is played for practice and earns no points.")
    }

    ListView {
        model: Game.levels

        delegate: Controls.ItemDelegate {
            id: row

            required property var modelData

            width: ListView.view.width
            highlighted: modelData.current
            onClicked: {
                Game.practiceLevel(modelData.index)
                applicationWindow().pageStack.layers.pop()
            }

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
                        text: row.modelData.name
                        elide: Text.ElideRight
                    }
                    Controls.Label {
                        Layout.fillWidth: true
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
