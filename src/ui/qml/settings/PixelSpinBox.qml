// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls

SpinBox {
    editable: true
    textFromValue: (v, locale) => qsTr("%1 px").arg(v)
    valueFromText: (text, locale) => {
        const n = parseInt(text)
        return isNaN(n) ? value : n
    }
}
