// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

namespace afterimage {

/// The "--setup" / "--remove-setup" command line actions: make the installed
/// Discord client(s) start with a DevTools port, or undo that. They only edit
/// the launcher's flags file; nothing in Discord itself is modified.
class SetupCommand
{
public:
    /// Both return the process exit code and print what they did.
    static int configure();
    static int remove();
};

} // namespace afterimage
