import QtQuick

QtObject {
    property bool dark: true
    readonly property color background: dark ? "#16181d" : "#f4f5f7"
    readonly property color surface: dark ? "#1f2229" : "#ffffff"
    readonly property color border: dark ? "#2e323c" : "#dde0e6"
    readonly property color text: dark ? "#eceef2" : "#1b1d22"
    readonly property color muted: dark ? "#9aa1ae" : "#5d6470"
    readonly property color accent: dark ? "#4cc2ff" : "#0067c0"
    readonly property color warning: dark ? "#f0b45a" : "#8a5300"
    // Firmware, loader, kernel, initrd, userspace.
    readonly property var phases: dark
        ? ["#3987e5", "#d95926", "#199e70", "#c98500", "#9085e9"]
        : ["#2a78d6", "#eb6834", "#1baf7a", "#eda100", "#4a3aa7"]
}
