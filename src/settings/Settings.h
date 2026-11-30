// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "settings/AppearanceSettings.h"
#include "settings/LayoutSettings.h"
#include "settings/ParticipantSettings.h"
#include "settings/ShortcutSettings.h"
#include "settings/VideoSettings.h"

#include <QObject>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

#include <array>

class QJSEngine;
class QQmlEngine;

namespace afterimage {

/// All user settings: the single source of truth that the overlay scene, the
/// settings window and the application logic read from and write to.
///
/// Settings are organised in groups (see SettingsGroup). Every change is
/// applied immediately by whoever listens to the group, and written to the
/// config file shortly afterwards; there is no "apply" step and no need to
/// edit the file by hand (a hand-edited file is read, with its values clamped
/// like any others).
class Settings : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(afterimage::LayoutSettings *layout READ layout CONSTANT FINAL)
    Q_PROPERTY(afterimage::AppearanceSettings *appearance READ appearance CONSTANT FINAL)
    Q_PROPERTY(afterimage::ParticipantSettings *participants READ participants CONSTANT FINAL)
    Q_PROPERTY(afterimage::VideoSettings *video READ video CONSTANT FINAL)
    Q_PROPERTY(afterimage::ShortcutSettings *shortcuts READ shortcuts CONSTANT FINAL)
public:
    /// Loads @p filePath if it exists. Not default-constructible on purpose:
    /// a default-constructible QML singleton type is instantiated by the QML
    /// engine itself, which would bypass create() and the instance owned by
    /// the application.
    explicit Settings(const QString &filePath, QObject *parent = nullptr);
    ~Settings() override;

    /// Hands the application's instance to the QML engine (QML_SINGLETON hook).
    static Settings *create(QQmlEngine *qmlEngine, QJSEngine *jsEngine);

    /// $XDG_CONFIG_HOME/droxid-afterimage/droxid-afterimage.conf, normally under
    /// ~/.config. The --config option overrides it.
    static QString defaultFilePath();
    QString filePath() const { return m_filePath; }

    LayoutSettings *layout() { return &m_layout; }
    AppearanceSettings *appearance() { return &m_appearance; }
    ParticipantSettings *participants() { return &m_participants; }
    VideoSettings *video() { return &m_video; }
    ShortcutSettings *shortcuts() { return &m_shortcuts; }

    Q_INVOKABLE void resetAll();

    /// Writes pending changes now instead of after the usual short delay.
    void flush();

Q_SIGNALS:
    /// Any setting of any group changed.
    void changed();

private:
    std::array<SettingsGroup *, 5> groups();

    QString m_filePath;
    LayoutSettings m_layout;
    AppearanceSettings m_appearance;
    ParticipantSettings m_participants;
    VideoSettings m_video;
    ShortcutSettings m_shortcuts;
    QTimer m_saveTimer;
    bool m_loading = false;
};

} // namespace afterimage
