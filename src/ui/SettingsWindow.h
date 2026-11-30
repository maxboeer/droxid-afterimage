// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QObject>

#include <memory>

class QQmlEngine;
class QQuickWindow;

namespace afterimage {

/// The settings window: an ordinary application window whose content is the
/// QML type DroxidAfterimage.SettingsWindow. It is created the first time it is
/// shown and destroyed when closed, so an idle overlay carries no settings UI.
class SettingsWindow : public QObject
{
    Q_OBJECT
public:
    explicit SettingsWindow(QQmlEngine *engine, QObject *parent = nullptr);
    ~SettingsWindow() override;

    /// Opens the window, or brings it to the front if it is already open.
    void show();
    void close();
    bool isOpen() const;

Q_SIGNALS:
    void openChanged(bool open);

private:
    QQmlEngine *m_engine;
    std::unique_ptr<QQuickWindow> m_window;
};

} // namespace afterimage
