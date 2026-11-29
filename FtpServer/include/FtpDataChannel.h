// FtpDataChannel.h
// Represents the FTP *data* connection for one transfer (LIST/RETR/STOR),
// as distinct from the control connection. Supports both passive mode
// (server listens, client connects in - firewall/NAT friendly) and active
// mode (server connects out to a client-specified address/port), matching
// the "Passive/Active Modes" requirement in the SSS.
//
// Phase 3: the data connection can also be TLS-encrypted (FTPS "PROT P"),
// independently of whether the control channel is encrypted.
#pragma once

#include <QHostAddress>
#include <QObject>
#include <QSslConfiguration>
#include <QSslSocket>
#include <QTcpServer>
#include <functional>

class FtpDataChannel : public QObject
{
    Q_OBJECT
public:
    explicit FtpDataChannel(QObject *parent = nullptr);
    ~FtpDataChannel() override;

    /// When set, the data socket is TLS-encrypted once established (FTPS "PROT P").
    /// Must be called before startPassive()/prepareActive().
    void setEncryption(bool enabled, const QSslConfiguration &sslConfiguration);

    /// Opens a listening port on bindAddress for passive mode - an ephemeral
    /// OS-chosen port by default, or a port within [rangeMin, rangeMax] if a
    /// range is supplied (tries each port in the range in turn).
    /// Returns the port number to report in the PASV reply, or 0 on failure.
    quint16 startPassive(const QHostAddress &bindAddress, quint16 rangeMin = 0, quint16 rangeMax = 0);

    /// Records the client-supplied address/port from a PORT command.
    /// The actual outbound connection is deferred until requestSocket()
    /// (i.e. until a transfer command is actually issued).
    void prepareActive(const QHostAddress &clientAddress, quint16 clientPort);

    bool isConfigured() const { return m_mode != Mode::None; }

    /// Asynchronously obtains a connected (and, if encryption is enabled,
    /// TLS-handshaked) QTcpSocket* for the transfer. onReady is called with
    /// a valid socket on success, or nullptr on failure/timeout.
    void requestSocket(std::function<void(QTcpSocket *)> onReady, int timeoutMs = 15000);

private:
    enum class Mode { None, Passive, Active };

    void finishWithEncryptionIfNeeded(QSslSocket *socket, bool weAreServer,
                                       std::function<void(QTcpSocket *)> deliver);

    Mode m_mode = Mode::None;
    QTcpServer *m_passiveServer = nullptr; // an SslCapableTcpServer under the hood
    QSslSocket *m_socket = nullptr;
    QHostAddress m_activeAddress;
    quint16 m_activePort = 0;

    bool m_encrypt = false;
    QSslConfiguration m_sslConfig;
};
