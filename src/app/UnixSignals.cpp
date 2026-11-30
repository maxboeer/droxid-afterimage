// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/UnixSignals.h"

#include <atomic>
#include <csignal>

#include <sys/socket.h>
#include <unistd.h>

namespace afterimage {

namespace {

// The write end of the socket pair, for the signal handler. An atomic int is
// one of the few things a handler may read.
std::atomic<int> s_writeEnd{-1};

extern "C" void forwardSignal(int)
{
    const int fd = s_writeEnd.load();
    if (fd < 0)
        return;
    const char byte = 1;
    // write() is async-signal-safe. If the socket buffer is full, a wake-up
    // is already pending and the result does not matter.
    [[maybe_unused]] const ssize_t written = ::write(fd, &byte, 1);
}

} // namespace

UnixSignals::UnixSignals(QObject *parent)
    : QObject(parent)
{
    if (::socketpair(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC | SOCK_NONBLOCK, 0, m_sockets.data()) != 0) {
        m_sockets = {-1, -1};
        return; // the default action (terminate without clean-up) stays in place
    }
    s_writeEnd.store(m_sockets[0]);

    m_notifier = std::make_unique<QSocketNotifier>(m_sockets[1], QSocketNotifier::Read);
    connect(m_notifier.get(), &QSocketNotifier::activated, this, &UnixSignals::onActivated);

    struct sigaction action {};
    action.sa_handler = forwardSignal;
    sigemptyset(&action.sa_mask);
    action.sa_flags = SA_RESTART;
    // sigaction only fails for invalid arguments, which these are not; if it
    // did, the signal would simply keep its default action.
    [[maybe_unused]] const int interrupt = sigaction(SIGINT, &action, nullptr);
    [[maybe_unused]] const int terminate = sigaction(SIGTERM, &action, nullptr);
}

UnixSignals::~UnixSignals()
{
    if (m_sockets[0] < 0)
        return;
    std::signal(SIGINT, SIG_DFL);
    std::signal(SIGTERM, SIG_DFL);
    s_writeEnd.store(-1);
    m_notifier.reset();
    ::close(m_sockets[0]);
    ::close(m_sockets[1]);
}

void UnixSignals::onActivated()
{
    std::array<char, 16> drained{};
    while (::read(m_sockets[1], drained.data(), drained.size()) > 0) { }
    Q_EMIT terminationRequested();
}

} // namespace afterimage
