// SPDX-License-Identifier: GPL-3.0-or-later
#include "shortcuts/GlobalShortcuts.h"

#ifdef DOV_HAVE_KGLOBALACCEL
#include "shortcuts/KdeGlobalShortcuts.h"
#endif

namespace dov {

GlobalShortcuts::GlobalShortcuts(QObject *parent)
    : QObject(parent)
{
}

GlobalShortcuts::~GlobalShortcuts() = default;

std::unique_ptr<GlobalShortcuts> GlobalShortcuts::create()
{
#ifdef DOV_HAVE_KGLOBALACCEL
    if (KdeGlobalShortcuts::isAvailable())
        return std::make_unique<KdeGlobalShortcuts>();
#endif
    return nullptr;
}

} // namespace dov
