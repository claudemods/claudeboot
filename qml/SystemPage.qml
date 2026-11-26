pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ScrollView {
    id: page
    property Theme theme
    property var sections: []

    contentWidth: availableWidth
    clip: true

    ColumnLayout {
        width: page.availableWidth
        spacing: 14

        Repeater {
            model: page.sections
            Card {
                id: card
                required property var modelData
                theme: page.theme
                Layout.fillWidth: true
                implicitHeight: rows.implicitHeight + 30
                ColumnLayout {
                    id: rows
                    anchors { left: parent.left; right: parent.right; top: parent.top; margins: 15 }
                    spacing: 8
                    Text { text: card.modelData.title; color: page.theme.text; font { pixelSize: 14; weight: Font.DemiBold } }
                    Repeater {
                        model: card.modelData.rows
                        RowLayout {
                            id: row
                            required property var modelData
                            spacing: 12
                            Text {
                                text: row.modelData.label; color: page.theme.muted; font.pixelSize: 12
                                Layout.preferredWidth: 140; Layout.alignment: Qt.AlignTop
                            }
                            // Selectable so that values can be copied.
                            TextEdit {
                                text: row.modelData.value; color: page.theme.text; font.pixelSize: 12
                                textFormat: TextEdit.PlainText
                                readOnly: true; selectByMouse: true
                                selectionColor: page.theme.accent
                                wrapMode: TextEdit.Wrap
                                Layout.fillWidth: true
                            }
                        }
                    }
                }
            }
        }
    }
}
