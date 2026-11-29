// FtpServerOptions.h
// Configurable "professional FTP server" settings: welcome banner and the
// passive-mode data port range (useful for operators who need to open a
// predictable, narrow range of ports through a firewall/NAT, rather than
// letting the OS hand out an arbitrary ephemeral port per transfer).
#pragma once

#include <QString>

struct FtpServerOptions
{
    /// Sent as the 220 greeting when a client connects, before login.
    QString welcomeBanner = "Custom FTP Server ready.";

    /// Passive-mode (PASV) data port range. 0,0 (the default) means "let the
    /// OS choose any free ephemeral port" - the simplest option and fine for
    /// most setups. Setting both to a real range confines every passive data
    /// connection to those ports, e.g. for punching a fixed hole in a firewall.
    quint16 passivePortMin = 0;
    quint16 passivePortMax = 0;

    bool hasPassivePortRange() const { return passivePortMin > 0 && passivePortMax >= passivePortMin; }
};
