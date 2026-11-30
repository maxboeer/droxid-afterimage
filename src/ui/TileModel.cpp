// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/TileModel.h"

#include <QHash>
#include <QSet>

namespace afterimage {

TileModel::TileModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int TileModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_tiles.size());
}

QVariant TileModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_tiles.size())
        return {};
    const Tile &t = m_tiles.at(index.row());
    switch (role) {
    case TileIdRole: return t.tileId;
    case ParticipantIdRole: return t.participantId;
    case DisplayNameRole: return t.displayName;
    case AvatarUrlRole: return t.avatarUrl;
    case SpeakingRole: return t.speaking;
    case MutedRole: return t.muted;
    case DeafenedRole: return t.deafened;
    case IsSelfRole: return t.isSelf;
    case StreamKeyRole: return t.streamKey;
    case HasVideoRole: return !t.streamKey.isEmpty();
    case IsScreenRole: return t.isScreen;
    default: return {};
    }
}

QHash<int, QByteArray> TileModel::roleNames() const
{
    return {
        {TileIdRole, "tileId"},
        {ParticipantIdRole, "participantId"},
        {DisplayNameRole, "displayName"},
        {AvatarUrlRole, "avatarUrl"},
        {SpeakingRole, "speaking"},
        {MutedRole, "muted"},
        {DeafenedRole, "deafened"},
        {IsSelfRole, "isSelf"},
        {StreamKeyRole, "streamKey"},
        {HasVideoRole, "hasVideo"},
        {IsScreenRole, "isScreen"},
    };
}

void TileModel::setCallState(const CallState &state)
{
    m_state = state;
    applyTiles(buildTiles(m_state));
}

void TileModel::setShowParticipantsWithoutVideo(bool show)
{
    if (m_showWithoutVideo == show)
        return;
    m_showWithoutVideo = show;
    applyTiles(buildTiles(m_state));
}

QList<QString> TileModel::streamKeys() const
{
    QList<QString> keys;
    for (const Tile &t : m_tiles) {
        if (!t.streamKey.isEmpty())
            keys.append(t.streamKey);
    }
    return keys;
}

QList<TileModel::Tile> TileModel::buildTiles(const CallState &state) const
{
    QList<Tile> tiles;
    for (const Participant &p : state.participants) {
        Tile person;
        person.tileId = QStringLiteral("user:") + p.id;
        person.participantId = p.id;
        person.displayName = p.displayName;
        person.avatarUrl = p.avatarUrl;
        person.speaking = p.speaking;
        person.muted = p.muted;
        person.deafened = p.deafened;
        person.isSelf = p.isSelf;
        for (const VideoStream &s : p.streams) {
            if (s.kind == StreamKind::Camera) {
                person.streamKey = s.key;
                break;
            }
        }
        if (m_showWithoutVideo || !person.streamKey.isEmpty())
            tiles.append(person);

        for (const VideoStream &s : p.streams) {
            if (s.kind != StreamKind::Screen)
                continue;
            Tile screen = person;
            screen.tileId = QStringLiteral("screen:") + s.key;
            screen.streamKey = s.key;
            screen.isScreen = true;
            tiles.append(screen);
        }
    }
    return tiles;
}

void TileModel::applyTiles(const QList<Tile> &tiles)
{
    const int oldCount = count();

    QSet<QString> wanted;
    for (const Tile &t : tiles)
        wanted.insert(t.tileId);

    // Remove vanished rows back to front so indices stay valid.
    for (int i = int(m_tiles.size()) - 1; i >= 0; --i) {
        if (wanted.contains(m_tiles.at(i).tileId))
            continue;
        beginRemoveRows({}, i, i);
        m_tiles.removeAt(i);
        endRemoveRows();
    }

    // Walk the target order: move or insert whatever is not already in place.
    for (int i = 0; i < tiles.size(); ++i) {
        const Tile &target = tiles.at(i);
        if (i < m_tiles.size() && m_tiles.at(i).tileId == target.tileId)
            continue;

        int from = -1;
        for (int j = i + 1; j < m_tiles.size(); ++j) {
            if (m_tiles.at(j).tileId == target.tileId) {
                from = j;
                break;
            }
        }
        if (from >= 0) {
            beginMoveRows({}, from, from, {}, i);
            m_tiles.move(from, i);
            endMoveRows();
        } else {
            beginInsertRows({}, i, i);
            m_tiles.insert(i, target);
            endInsertRows();
        }
    }

    // Rows are now in the right order; update the data that differs.
    for (int i = 0; i < tiles.size(); ++i) {
        const Tile &old = m_tiles.at(i);
        const Tile &t = tiles.at(i);
        if (old == t)
            continue;

        QList<int> roles;
        if (old.displayName != t.displayName)
            roles << DisplayNameRole;
        if (old.avatarUrl != t.avatarUrl)
            roles << AvatarUrlRole;
        if (old.speaking != t.speaking)
            roles << SpeakingRole;
        if (old.muted != t.muted)
            roles << MutedRole;
        if (old.deafened != t.deafened)
            roles << DeafenedRole;
        if (old.isSelf != t.isSelf)
            roles << IsSelfRole;
        if (old.streamKey != t.streamKey)
            roles << StreamKeyRole << HasVideoRole;
        if (old.participantId != t.participantId)
            roles << ParticipantIdRole;
        m_tiles[i] = t;
        if (!roles.isEmpty())
            Q_EMIT dataChanged(index(i), index(i), roles);
    }

    if (count() != oldCount)
        Q_EMIT countChanged();
}

} // namespace afterimage
