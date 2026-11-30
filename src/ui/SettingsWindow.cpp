// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/SettingsWindow.h"

#include <QFile>
#include <QLoggingCategory>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <algorithm>

using namespace Qt::StringLiterals;

Q_DECLARE_LOGGING_CATEGORY(lcApp)

namespace afterimage {

namespace {

/// The native-looking KDE style when it is installed, otherwise Fusion, which
/// follows the system palette everywhere. Must run before the first Qt Quick
/// Controls item exists; the overlay itself uses none. An explicit choice
/// through QT_QUICK_CONTROLS_STYLE is left alone.
void selectControlsStyle(const QQmlEngine *engine)
{
    if (!qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE"))
        return;
    const auto paths = engine->importPathList();
    const bool kdeInstalled = std::any_of(paths.begin(), paths.end(), [](const QString &path) {
        return QFile::exists(path + u"/org/kde/desktop/qmldir"_s);
    });
    QQuickStyle::setStyle(kdeInstalled ? u"org.kde.desktop"_s : u"Fusion"_s);
}

} // namespace

SettingsWindow::SettingsWindow(QQmlEngine *engine, QObject *parent)
    : QObject(parent)
    , m_engine(engine)
{
}

SettingsWindow::~SettingsWindow() = default;

bool SettingsWindow::isOpen() const
{
    return m_window && m_window->isVisible();
}

void SettingsWindow::show()
{
    if (!m_window) {
        static const bool styleSelected = (selectControlsStyle(m_engine), true);
        Q_UNUSED(styleSelected)
        QQmlComponent component(m_engine);
        component.loadFromModule("DroxidAfterimage", "SettingsWindow");
        std::unique_ptr<QObject> root(component.create());
        if (!qobject_cast<QQuickWindow *>(root.get())) {
            qCWarning(lcApp).noquote() << "the settings window could not be created:" << component.errorString();
            return;
        }
        m_window.reset(static_cast<QQuickWindow *>(root.release()));
        connect(m_window.get(), &QQuickWindow::visibleChanged, this, [this](bool visible) {
            Q_EMIT openChanged(visible);
            // Closing destroys the window; reopening builds a fresh one. The
            // window is in the middle of handling its own event here, so its
            // deletion is deferred to the event loop.
            if (!visible && m_window)
                m_window.release()->deleteLater();
        });
    }
    m_window->show();
    m_window->raise();
    m_window->requestActivate();
}

void SettingsWindow::close()
{
    if (m_window)
        m_window->close();
}

} // namespace afterimage
