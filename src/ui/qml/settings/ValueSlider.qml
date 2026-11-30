// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// A slider with its current value written next to it. `value` is only read;
// `moved` reports what the user chose.
RowLayout {
    id: root

    property alias from: slider.from
    property alias to: slider.to
    property real stepSize: 1
    property real value: 0
    // Turns the value into the text shown next to the slider.
    property var format: v => String(Math.round(v))
    signal moved(real value)

    spacing: 8

    Slider {
        id: slider
        Layout.preferredWidth: 160
        value: root.value
        onMoved: root.moved(Math.round(value / root.stepSize) * root.stepSize)
    }
    Label {
        Layout.preferredWidth: 56
        horizontalAlignment: Text.AlignRight
        text: root.format(root.value)
        font.features: { "tnum": 1 }
    }
}
