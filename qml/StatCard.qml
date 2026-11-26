import QtQuick
import QtQuick.Layouts

Card {
    id: card
    property string title
    property string value
    property string detail

    implicitHeight: column.implicitHeight + 28
    Layout.fillWidth: true
    Layout.preferredWidth: 1

    ColumnLayout {
        id: column
        anchors { left: parent.left; right: parent.right; verticalCenter: parent.verticalCenter; margins: 16 }
        spacing: 3
        Text { text: card.title; color: card.theme.muted; font.pixelSize: 12 }
        Text {
            text: card.value; color: card.theme.text
            font { pixelSize: 22; weight: Font.DemiBold; features: { "tnum": 1 } }
            Layout.fillWidth: true; elide: Text.ElideRight
        }
        Text {
            text: card.detail; color: card.theme.muted; font.pixelSize: 11
            Layout.fillWidth: true; elide: Text.ElideRight
        }
    }
}
