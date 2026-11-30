// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "ui/TileModel.h"

#include <QObject>
#include <QSize>
#include <QtQml/qqmlregistration.h>

class QJSEngine;
class QQmlEngine;

namespace afterimage {

/// The overlay's runtime state, exposed to the QML scene as the `Overlay`
/// singleton: which tiles to draw and what mode the overlay is in. How things
/// look is not here but in Settings. It is deliberately free of any Discord
/// or window system knowledge.
class OverlayController : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Overlay)
    QML_SINGLETON
    Q_PROPERTY(afterimage::TileModel *tiles READ tiles CONSTANT FINAL)
    Q_PROPERTY(bool editMode READ editMode WRITE setEditMode NOTIFY editModeChanged FINAL)
    Q_PROPERTY(QSize editArea READ editArea NOTIFY editAreaChanged FINAL)
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusTextChanged FINAL)
public:
    /// Not default-constructible on purpose: a default-constructible QML
    /// singleton type is instantiated by the QML engine itself, bypassing
    /// create() and the instance owned by the application.
    explicit OverlayController(QObject *parent);
    ~OverlayController() override;

    /// Hands the application's instance to the QML engine (QML_SINGLETON hook).
    static OverlayController *create(QQmlEngine *qmlEngine, QJSEngine *jsEngine);

    TileModel *tiles() { return &m_tiles; }

    /// While true the overlay covers its whole screen and accepts input, so
    /// the tiles can be dragged anywhere and resized.
    bool editMode() const { return m_editMode; }
    void setEditMode(bool edit);
    Q_INVOKABLE void toggleEditMode() { setEditMode(!m_editMode); }

    /// Size of the screen the overlay is on: the room available for
    /// arranging the tiles in edit mode.
    QSize editArea() const { return m_editArea; }
    void setEditArea(const QSize &area);

    /// A short note about the connection, empty when everything works.
    QString statusText() const { return m_statusText; }
    void setStatusText(const QString &text);

Q_SIGNALS:
    void editModeChanged(bool editMode);
    void editAreaChanged();
    void statusTextChanged();

private:
    TileModel m_tiles;
    bool m_editMode = false;
    QSize m_editArea;
    QString m_statusText;
};

} // namespace afterimage
