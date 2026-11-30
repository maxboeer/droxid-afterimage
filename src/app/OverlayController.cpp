// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/OverlayController.h"

#include <QJSEngine>
#include <QQmlEngine>

namespace afterimage {

namespace {
OverlayController *s_instance = nullptr;
}

OverlayController::OverlayController(QObject *parent)
    : QObject(parent)
{
    s_instance = this;
}

OverlayController::~OverlayController()
{
    if (s_instance == this)
        s_instance = nullptr;
}

OverlayController *OverlayController::create(QQmlEngine *, QJSEngine *)
{
    Q_ASSERT(s_instance);
    // The application owns the controller; the engine must not delete it.
    QJSEngine::setObjectOwnership(s_instance, QJSEngine::CppOwnership);
    return s_instance;
}

void OverlayController::setEditMode(bool edit)
{
    if (m_editMode == edit)
        return;
    m_editMode = edit;
    Q_EMIT editModeChanged(edit);
}

void OverlayController::setEditArea(const QSize &area)
{
    if (m_editArea == area)
        return;
    m_editArea = area;
    Q_EMIT editAreaChanged();
}

void OverlayController::setStatusText(const QString &text)
{
    if (m_statusText == text)
        return;
    m_statusText = text;
    Q_EMIT statusTextChanged();
}

} // namespace afterimage
