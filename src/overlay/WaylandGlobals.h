// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

namespace afterimage {

/// Answers "does the Wayland compositor offer protocol X?" without Qt.
///
/// The overlay backend has to be chosen before QGuiApplication exists (it
/// decides the platform plugin), and Qt has no API to list registry globals,
/// so this opens its own short-lived connection to the compositor.
class WaylandGlobals
{
public:
    /// True if the compositor named by $WAYLAND_DISPLAY advertises a global
    /// with this interface name, e.g. "zwlr_layer_shell_v1". False when there
    /// is no compositor or the program was built without libwayland-client.
    static bool isAdvertised(const char *interfaceName);
};

} // namespace afterimage
