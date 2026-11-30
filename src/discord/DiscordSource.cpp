// SPDX-License-Identifier: GPL-3.0-or-later
#include "discord/DiscordSource.h"

namespace afterimage {

DiscordSource::DiscordSource(QObject *parent)
    : QObject(parent)
{
    qRegisterMetaType<afterimage::CallState>();
}

DiscordSource::~DiscordSource() = default;

void DiscordSource::setCaptureOptions(const CaptureOptions &options)
{
    if (m_options == options)
        return;
    m_options = options;
    captureOptionsChanged();
}

void DiscordSource::setStatus(Status status, const QString &text)
{
    if (m_status == status && m_statusText == text)
        return;
    m_status = status;
    m_statusText = text;
    Q_EMIT statusChanged(m_status, m_statusText);
}

} // namespace afterimage
