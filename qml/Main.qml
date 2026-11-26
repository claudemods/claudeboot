pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: window

    required property var backend
    required property string releaseText
    property int startPage: 0

    readonly property var boot: backend.current
    readonly property bool hasBoot: boot.bootId !== undefined
    readonly property var history: backend.history
    // Oldest to newest, last 30 boots.
    readonly property var trend: history.slice(0, 30).reverse()
    readonly property real trendMax: trend.reduce((m, e) => Math.max(m, e.biosSec), 0.1)
    readonly property var phaseList: [
        { name: "Firmware", key: "firmwareSec" },
        { name: "Boot loader", key: "loaderSec" },
        { name: "Kernel", key: "kernelSec" },
        { name: "Initrd", key: "initrdSec" },
        { name: "Userspace", key: "userspaceSec" }
    ]

    function seconds(v) {
        return v === undefined || v < 0 ? "—" : Number(v).toFixed(1) + " s"
    }
    function duration(s) {
        const pad = n => String(n).padStart(2, "0")
        return Math.floor(s / 86400) + ":" + pad(Math.floor(s / 3600) % 24)
            + ":" + pad(Math.floor(s / 60) % 60) + ":" + pad(s % 60)
    }
    function when(ms) {
        return ms ? Qt.formatDateTime(new Date(ms), "dd.MM.yyyy  HH:mm:ss") : "—"
    }

    width: 920
    height: 850
    minimumWidth: 720
    minimumHeight: 690
    visible: true
    title: "claudeboot"
    color: colors.background

    Theme {
        id: colors
        dark: Application.styleHints.colorScheme !== Qt.Light
    }

    Shortcut { sequences: [StandardKey.Refresh]; onActivated: window.backend.refresh() }
    Shortcut { sequences: [StandardKey.Quit]; onActivated: Qt.quit() }

    ColumnLayout {
        anchors { fill: parent; margins: 20 }
        spacing: 14

        RowLayout {
            spacing: 10
            Text { text: "claudeboot"; color: colors.text; font { pixelSize: 22; weight: Font.Bold } }
            Text { text: window.releaseText; color: colors.muted; font.pixelSize: 12; Layout.alignment: Qt.AlignBottom; bottomPadding: 3 }
            Item { Layout.fillWidth: true }
            TabBar {
                id: tabs
                currentIndex: window.startPage
                spacing: 4
                background: null
                Repeater {
                    model: ["Boot", "System"]
                    TabButton {
                        id: tab
                        required property string modelData
                        text: modelData
                        width: 90
                        contentItem: Text { text: tab.text; color: tab.checked ? colors.text : colors.muted; font { pixelSize: 13; weight: tab.checked ? Font.DemiBold : Font.Normal } horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                        background: Rectangle {
                            implicitHeight: 32; radius: 6
                            color: tab.checked || tab.hovered ? colors.surface : "transparent"
                            border.color: tab.visualFocus ? colors.accent : tab.checked ? colors.border : "transparent"
                            Rectangle { visible: tab.checked; anchors { bottom: parent.bottom; horizontalCenter: parent.horizontalCenter; bottomMargin: 3 } width: 28; height: 2; radius: 1; color: colors.accent }
                        }
                    }
                }
            }
            Button {
                id: refreshButton
                text: "Refresh"
                onClicked: window.backend.refresh()
                contentItem: Text { text: refreshButton.text; color: colors.text; font.pixelSize: 13; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                background: Rectangle {
                    implicitWidth: 90; implicitHeight: 32; radius: 6
                    color: refreshButton.down || refreshButton.hovered ? colors.border : colors.surface
                    border.color: refreshButton.visualFocus ? colors.accent : colors.border
                }
            }
        }

        Text {
            Layout.fillWidth: true
            visible: text !== ""
            wrapMode: Text.Wrap
            color: colors.warning
            font.pixelSize: 12
            text: window.backend.problem !== "" ? window.backend.problem
                : window.hasBoot && !window.backend.recorded
                  ? "This boot is not in the history yet. Showing live values; check that claudebootd.service is enabled."
                  : ""
        }

        StackLayout {
            currentIndex: tabs.currentIndex
            Layout.fillWidth: true
            Layout.fillHeight: true

            ColumnLayout {
                spacing: 14

                RowLayout {
                    spacing: 14
                    StatCard {
                        theme: colors
                        title: "Operating system"
                        value: window.boot.os || window.backend.osName
                        detail: window.backend.architecture
                    }
                    StatCard {
                        theme: colors
                        title: "Kernel"
                        value: "Linux " + (window.boot.kernel || window.backend.kernelRelease)
                        detail: "Running kernel release"
                    }
                }

                // Headline figure, as in Task Manager's Startup page.
                Card {
                    theme: colors
                    Layout.fillWidth: true
                    implicitHeight: 108
                    RowLayout {
                        anchors { fill: parent; leftMargin: 22; rightMargin: 22 }
                        ColumnLayout {
                            spacing: 2
                            Text { text: "Last BIOS time"; color: colors.muted; font.pixelSize: 14 }
                            Text {
                                text: window.hasBoot && window.boot.biosSec >= 0
                                      ? Number(window.boot.biosSec).toFixed(1) + " seconds" : "Not available"
                                color: colors.accent
                                font { pixelSize: 42; weight: Font.DemiBold }
                            }
                        }
                        Item { Layout.fillWidth: true }
                        Text {
                            horizontalAlignment: Text.AlignRight
                            color: colors.muted
                            font.pixelSize: 12
                            text: !window.hasBoot ? ""
                                : window.boot.biosSource === "acpi-fpdt" ? "Source: ACPI firmware table (FPDT)"
                                : window.boot.biosSource === "systemd" ? "Source: systemd firmware timestamp"
                                : "The firmware reported no timing data"
                        }
                    }
                }

                RowLayout {
                    spacing: 14
                    StatCard {
                        theme: colors
                        title: "Up time"
                        value: window.duration(window.backend.uptimeSec)
                        detail: "days:hours:minutes:seconds"
                    }
                    StatCard {
                        theme: colors
                        title: "Total boot time"
                        value: window.seconds(window.boot.totalSec)
                        detail: "Firmware to startup finished"
                    }
                    StatCard {
                        theme: colors
                        title: "Booted"
                        value: window.hasBoot ? Qt.formatDateTime(new Date(window.boot.bootedAtMs), "HH:mm:ss") : "—"
                        detail: window.hasBoot ? Qt.formatDateTime(new Date(window.boot.bootedAtMs), "dddd, dd.MM.yyyy") : ""
                    }
                }

                Card {
                    theme: colors
                    Layout.fillWidth: true
                    implicitHeight: breakdown.implicitHeight + 30
                    ColumnLayout {
                        id: breakdown
                        anchors { left: parent.left; right: parent.right; top: parent.top; margins: 15 }
                        spacing: 10
                        Text { text: "Boot breakdown"; color: colors.text; font { pixelSize: 14; weight: Font.DemiBold } }
                        Row {
                            id: bar
                            Layout.fillWidth: true
                            Layout.preferredHeight: 18
                            spacing: 2
                            readonly property real sum: window.phaseList.reduce((s, p) => s + (window.boot[p.key] || 0), 0)
                            readonly property int shown: window.phaseList.filter(p => window.boot[p.key] > 0).length
                            Repeater {
                                model: window.phaseList
                                Rectangle {
                                    required property var modelData
                                    required property int index
                                    readonly property real secs: window.boot[modelData.key] || 0
                                    visible: secs > 0
                                    width: bar.sum > 0 ? Math.max(3, (bar.width - 2 * (bar.shown - 1) - 3 * bar.shown) * secs / bar.sum + 3) : 0
                                    height: bar.height
                                    radius: 3
                                    color: colors.phases[index]
                                    HoverHandler { id: hover }
                                    ToolTip.visible: hover.hovered
                                    ToolTip.text: modelData.name + ": " + window.seconds(secs)
                                }
                            }
                        }
                        Flow {
                            Layout.fillWidth: true
                            spacing: 22
                            Repeater {
                                model: window.phaseList
                                Row {
                                    id: legend
                                    required property var modelData
                                    required property int index
                                    spacing: 6
                                    Rectangle { width: 10; height: 10; radius: 2; color: colors.phases[legend.index]; anchors.verticalCenter: parent.verticalCenter }
                                    Text { text: legend.modelData.name; color: colors.muted; font.pixelSize: 12 }
                                    Text { text: window.seconds(window.boot[legend.modelData.key]); color: colors.text; font.pixelSize: 12 }
                                }
                            }
                        }
                    }
                }

                Card {
                    theme: colors
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    ColumnLayout {
                        anchors { fill: parent; margins: 15 }
                        spacing: 8
                        RowLayout {
                            Text { text: "History  ·  BIOS time per boot"; color: colors.text; font { pixelSize: 14; weight: Font.DemiBold } }
                            Item { Layout.fillWidth: true }
                            Text {
                                color: colors.muted; font.pixelSize: 12
                                text: window.history.length + (window.history.length === 1 ? " boot recorded" : " boots recorded")
                            }
                        }
                        Text {
                            visible: window.history.length === 0
                            text: "No boots recorded yet."
                            color: colors.muted; font.pixelSize: 12
                        }
                        // BIOS time per boot; needs at least two boots to be a trend.
                        Row {
                            id: chart
                            visible: window.trend.length > 1
                            Layout.fillWidth: true
                            Layout.preferredHeight: 54
                            spacing: 2
                            Repeater {
                                model: window.trend
                                Item {
                                    id: column
                                    required property var modelData
                                    width: Math.min(24, (chart.width - 2 * (window.trend.length - 1)) / window.trend.length)
                                    height: chart.height
                                    Rectangle {
                                        anchors.bottom: parent.bottom
                                        width: parent.width
                                        height: Math.max(2, parent.height * Math.max(0, column.modelData.biosSec) / window.trendMax)
                                        radius: 2
                                        color: colors.accent
                                        opacity: columnHover.hovered || column.modelData.isCurrent ? 1 : 0.6
                                    }
                                    HoverHandler { id: columnHover }
                                    ToolTip.visible: columnHover.hovered
                                    ToolTip.text: window.when(modelData.bootedAtMs) + "\nBIOS time: " + window.seconds(modelData.biosSec)
                                }
                            }
                        }
                        component Cell: Text {
                            property bool wide: false
                            Layout.fillWidth: true
                            Layout.preferredWidth: wide ? 200 : 90
                            horizontalAlignment: wide ? Text.AlignLeft : Text.AlignRight
                            elide: Text.ElideRight
                            color: colors.text
                            font { pixelSize: 12; features: { "tnum": 1 } }
                        }
                        RowLayout {
                            visible: window.history.length > 0
                            Layout.rightMargin: 12
                            Cell { text: "Booted"; wide: true; color: colors.muted }
                            Cell { text: "Kernel"; wide: true; color: colors.muted }
                            Cell { text: "BIOS time"; color: colors.muted }
                            Cell { text: "Loader"; color: colors.muted }
                            Cell { text: "System"; color: colors.muted }
                            Cell { text: "Total"; color: colors.muted }
                        }
                        Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: colors.border; visible: window.history.length > 0 }
                        ListView {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            spacing: 7
                            boundsBehavior: Flickable.StopAtBounds
                            model: window.history
                            ScrollBar.vertical: ScrollBar {}
                            delegate: RowLayout {
                                id: line
                                required property var modelData
                                width: ListView.view.width - 12
                                Cell { text: window.when(line.modelData.bootedAtMs) + (line.modelData.isCurrent ? "  (current)" : ""); wide: true; font.bold: line.modelData.isCurrent }
                                Cell {
                                    text: line.modelData.kernel || "—"; wide: true
                                    // Hover shows which distribution release recorded the boot.
                                    HoverHandler { id: kernelHover }
                                    ToolTip.visible: kernelHover.hovered && !!line.modelData.os
                                    ToolTip.text: line.modelData.os + "  ·  Linux " + line.modelData.kernel
                                }
                                Cell { text: window.seconds(line.modelData.biosSec) }
                                Cell { text: window.seconds(line.modelData.loaderSec) }
                                Cell { text: window.seconds(line.modelData.kernelSec + line.modelData.initrdSec + line.modelData.userspaceSec) }
                                Cell { text: window.seconds(line.modelData.totalSec) }
                            }
                        }
                    }
                }
            }

            SystemPage {
                theme: colors
                sections: window.backend.specs
            }
        }
    }
}
