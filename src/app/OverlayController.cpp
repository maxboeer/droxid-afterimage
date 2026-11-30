#include "app/OverlayController.h"

#include <QJSEngine>
#include <QQmlEngine>

namespace dov {

namespace {
OverlayController *s_instance = nullptr;
}

OverlayController::OverlayController(QObject *parent)
    : QObject(parent)
{
    Q_ASSERT(!s_instance);
    s_instance = this;
}

OverlayController::~OverlayController()
{
    s_instance = nullptr;
}

OverlayController *OverlayController::create(QQmlEngine *, QJSEngine *)
{
    Q_ASSERT(s_instance);
    // The application owns the controller; the engine must not delete it.
    QJSEngine::setObjectOwnership(s_instance, QJSEngine::CppOwnership);
    return s_instance;
}

void OverlayController::setTileWidth(int width)
{
    if (m_tileWidth == width)
        return;
    m_tileWidth = width;
    Q_EMIT layoutChanged();
}

void OverlayController::setColumns(int columns)
{
    if (m_columns == columns)
        return;
    m_columns = columns;
    Q_EMIT layoutChanged();
}

void OverlayController::setSpacing(int spacing)
{
    if (m_spacing == spacing)
        return;
    m_spacing = spacing;
    Q_EMIT layoutChanged();
}

void OverlayController::setTileOpacity(double opacity)
{
    if (qFuzzyCompare(m_tileOpacity, opacity))
        return;
    m_tileOpacity = opacity;
    Q_EMIT layoutChanged();
}

void OverlayController::setShowNames(bool show)
{
    if (m_showNames == show)
        return;
    m_showNames = show;
    Q_EMIT layoutChanged();
}

void OverlayController::setEditMode(bool edit)
{
    if (m_editMode == edit)
        return;
    m_editMode = edit;
    Q_EMIT editModeChanged(edit);
}

void OverlayController::setStatusText(const QString &text)
{
    if (m_statusText == text)
        return;
    m_statusText = text;
    Q_EMIT statusTextChanged();
}

} // namespace dov
