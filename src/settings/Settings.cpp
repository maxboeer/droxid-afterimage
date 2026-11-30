// SPDX-License-Identifier: GPL-3.0-or-later
#include "settings/Settings.h"

#include <QFileInfo>
#include <QJSEngine>
#include <QQmlEngine>
#include <QSettings>
#include <QStandardPaths>

#include <chrono>

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

namespace afterimage {

namespace {
Settings *s_instance = nullptr;
}

Settings::Settings(const QString &filePath, QObject *parent)
    : QObject(parent)
    , m_filePath(filePath)
{
    s_instance = this;

    // Sliders produce a burst of changes; one write after it settles is enough.
    m_saveTimer.setSingleShot(true);
    m_saveTimer.setInterval(400ms);
    connect(&m_saveTimer, &QTimer::timeout, this, &Settings::flush);

    for (SettingsGroup *group : groups()) {
        connect(group, &SettingsGroup::changed, this, [this] {
            if (!m_loading)
                m_saveTimer.start();
            Q_EMIT changed();
        });
    }

    if (QFileInfo::exists(m_filePath)) {
        m_loading = true;
        const QSettings file(m_filePath, QSettings::IniFormat);
        for (SettingsGroup *group : groups())
            group->load(file);
        m_loading = false;
    }
}

Settings::~Settings()
{
    if (m_saveTimer.isActive())
        flush();
    if (s_instance == this)
        s_instance = nullptr;
}

Settings *Settings::create(QQmlEngine *, QJSEngine *)
{
    Q_ASSERT(s_instance);
    QJSEngine::setObjectOwnership(s_instance, QJSEngine::CppOwnership);
    return s_instance;
}

QString Settings::defaultFilePath()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
        + "/droxid-afterimage/droxid-afterimage.conf"_L1;
}

std::array<SettingsGroup *, 5> Settings::groups()
{
    return {&m_layout, &m_appearance, &m_participants, &m_video, &m_shortcuts};
}

void Settings::resetAll()
{
    for (SettingsGroup *group : groups())
        group->resetToDefaults();
}

void Settings::flush()
{
    m_saveTimer.stop();
    QSettings file(m_filePath, QSettings::IniFormat);
    for (SettingsGroup *group : groups())
        group->save(file);
}

} // namespace afterimage
