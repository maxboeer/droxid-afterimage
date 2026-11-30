#pragma once

#include "ui/TileModel.h"

#include <QObject>
#include <QtQml/qqmlregistration.h>

class QJSEngine;
class QQmlEngine;

namespace dov {

/// The overlay's runtime state, exposed to the QML scene as the `Overlay`
/// singleton: which tiles to draw and what mode the overlay is in. How things
/// look is not here but in Settings. It is deliberately free of any Discord
/// or window system knowledge.
class OverlayController : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Overlay)
    QML_SINGLETON
    Q_PROPERTY(dov::TileModel *tiles READ tiles CONSTANT FINAL)
    Q_PROPERTY(bool editMode READ editMode WRITE setEditMode NOTIFY editModeChanged FINAL)
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusTextChanged FINAL)
public:
    /// Deliberately not default-constructible: the QML engine would otherwise
    /// construct its own instance instead of calling create().
    explicit OverlayController(QObject *parent);
    ~OverlayController() override;

    /// Hands the application's instance to the QML engine (QML_SINGLETON hook).
    static OverlayController *create(QQmlEngine *qmlEngine, QJSEngine *jsEngine);

    TileModel *tiles() { return &m_tiles; }

    /// While true the overlay accepts input so it can be rearranged.
    bool editMode() const { return m_editMode; }
    void setEditMode(bool edit);

    /// A short note about the connection, empty when everything works.
    QString statusText() const { return m_statusText; }
    void setStatusText(const QString &text);

Q_SIGNALS:
    void editModeChanged(bool editMode);
    void statusTextChanged();

private:
    TileModel m_tiles;
    bool m_editMode = false;
    QString m_statusText;
};

} // namespace dov
