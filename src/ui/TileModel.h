// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "core/CallState.h"

#include <QAbstractListModel>
#include <QtQml/qqmlregistration.h>

namespace afterimage {

/// The tiles shown in the overlay, derived from a CallState.
///
/// There is one "person" tile per participant, which shows the camera when
/// there is one and the avatar otherwise, plus one extra tile per screen
/// share. Tile ids are stable across updates, so the model only ever inserts,
/// removes, moves and changes rows; delegates (and their video sinks) survive
/// everything else that happens in the call.
class TileModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Provided by Overlay.tiles")
    Q_PROPERTY(int count READ count NOTIFY countChanged FINAL)
public:
    enum Role {
        TileIdRole = Qt::UserRole + 1, ///< "user:<id>" or "screen:<streamKey>"
        ParticipantIdRole,
        DisplayNameRole,
        AvatarUrlRole,
        SpeakingRole,
        MutedRole,
        DeafenedRole,
        IsSelfRole,
        StreamKeyRole, ///< Empty when the tile has no video.
        HasVideoRole,
        IsScreenRole,
    };
    Q_ENUM(Role)

    struct Tile {
        QString tileId;
        QString participantId;
        QString displayName;
        QUrl avatarUrl;
        bool speaking = false;
        bool muted = false;
        bool deafened = false;
        bool isSelf = false;
        QString streamKey;
        bool isScreen = false;

        bool operator==(const Tile &) const = default;
    };

    explicit TileModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const { return int(m_tiles.size()); }

    /// Replaces the model content with the tiles for @p state, applying the
    /// smallest set of row changes.
    void setCallState(const CallState &state);

    /// When false, participants without a camera get no tile.
    void setShowParticipantsWithoutVideo(bool show);
    bool showParticipantsWithoutVideo() const { return m_showWithoutVideo; }

    /// Stream keys of all tiles currently in the model.
    QList<QString> streamKeys() const;

Q_SIGNALS:
    void countChanged();

private:
    QList<Tile> buildTiles(const CallState &state) const;
    void applyTiles(const QList<Tile> &tiles);

    QList<Tile> m_tiles;
    CallState m_state;
    bool m_showWithoutVideo = true;
};

} // namespace afterimage
