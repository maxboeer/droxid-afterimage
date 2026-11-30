// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "overlay/OverlayWindow.h"

namespace afterimage {

/// An ordinary decorated window showing the overlay scene. It is neither
/// always-on-top nor click-through; it exists for development ("--backend
/// window") and as a last resort where no real overlay technique is available.
class PlainOverlayWindow : public OverlayWindow
{
    Q_OBJECT
public:
    explicit PlainOverlayWindow(QQmlEngine *engine);

    QString backendName() const override;

protected:
    void platformSetup() override;
    void applyPlacement(const OverlayPlacement &placement, const QSize &size) override;
    void applyInteractive(bool interactive) override;
};

} // namespace afterimage
