#pragma once

#include "ui/TileModel.h"

#include <QObject>
#include <QtQml/qqmlregistration.h>

class QJSEngine;
class QQmlEngine;

namespace dov {

/// Everything the QML scene needs to know, exposed as the `Overlay` singleton:
/// the tiles to draw and how to draw them. It is deliberately free of any
/// Discord or window system knowledge.
class OverlayController : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Overlay)
    QML_SINGLETON
    Q_PROPERTY(dov::TileModel *tiles READ tiles CONSTANT FINAL)
    Q_PROPERTY(int tileWidth READ tileWidth WRITE setTileWidth NOTIFY layoutChanged FINAL)
    Q_PROPERTY(int columns READ columns WRITE setColumns NOTIFY layoutChanged FINAL)
    Q_PROPERTY(int spacing READ spacing WRITE setSpacing NOTIFY layoutChanged FINAL)
    Q_PROPERTY(double tileOpacity READ tileOpacity WRITE setTileOpacity NOTIFY layoutChanged FINAL)
    Q_PROPERTY(bool showNames READ showNames WRITE setShowNames NOTIFY layoutChanged FINAL)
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

    int tileWidth() const { return m_tileWidth; }
    void setTileWidth(int width);
    int columns() const { return m_columns; }
    void setColumns(int columns);
    int spacing() const { return m_spacing; }
    void setSpacing(int spacing);
    double tileOpacity() const { return m_tileOpacity; }
    void setTileOpacity(double opacity);
    bool showNames() const { return m_showNames; }
    void setShowNames(bool show);

    /// While true the overlay accepts input so it can be rearranged.
    bool editMode() const { return m_editMode; }
    void setEditMode(bool edit);

    /// A short note about the connection, empty when everything works.
    QString statusText() const { return m_statusText; }
    void setStatusText(const QString &text);

Q_SIGNALS:
    void layoutChanged();
    void editModeChanged(bool editMode);
    void statusTextChanged();

private:
    TileModel m_tiles;
    int m_tileWidth = 240;
    int m_columns = 1;
    int m_spacing = 8;
    double m_tileOpacity = 0.95;
    bool m_showNames = true;
    bool m_editMode = false;
    QString m_statusText;
};

} // namespace dov
