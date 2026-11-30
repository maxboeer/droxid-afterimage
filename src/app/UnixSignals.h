// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QObject>
#include <QSocketNotifier>

#include <array>
#include <memory>

namespace afterimage {

/// Turns SIGINT and SIGTERM into a Qt signal.
///
/// Almost nothing may be called from inside a POSIX signal handler, certainly
/// not QCoreApplication::quit(). The handler installed here therefore only
/// writes one byte to a socket pair; the event loop notices the byte and emits
/// terminationRequested() from ordinary code.
class UnixSignals : public QObject
{
    Q_OBJECT
public:
    explicit UnixSignals(QObject *parent = nullptr);
    ~UnixSignals() override;

Q_SIGNALS:
    void terminationRequested();

private:
    void onActivated();

    std::array<int, 2> m_sockets{-1, -1};
    std::unique_ptr<QSocketNotifier> m_notifier;
};

} // namespace afterimage
