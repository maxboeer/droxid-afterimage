#include "ui/SettingsWindow.h"

#include <QLoggingCategory>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickWindow>

using namespace Qt::StringLiterals;

Q_DECLARE_LOGGING_CATEGORY(lcApp)

namespace dov {

SettingsWindow::SettingsWindow(QQmlEngine *engine, QObject *parent)
    : QObject(parent)
    , m_engine(engine)
{
}

SettingsWindow::~SettingsWindow()
{
    delete m_window;
}

bool SettingsWindow::isOpen() const
{
    return m_window && m_window->isVisible();
}

void SettingsWindow::show()
{
    if (!m_window) {
        QQmlComponent component(m_engine);
        component.loadFromModule("DiscordOverlay", "SettingsWindow");
        m_window = qobject_cast<QQuickWindow *>(component.create());
        if (!m_window) {
            qCWarning(lcApp).noquote() << "the settings window could not be created:" << component.errorString();
            return;
        }
        connect(m_window, &QQuickWindow::visibleChanged, this, [this](bool visible) {
            Q_EMIT openChanged(visible);
            // Closing destroys the window; reopening builds a fresh one.
            if (!visible && m_window)
                m_window->deleteLater();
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

} // namespace dov
