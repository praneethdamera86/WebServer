// FtpDataChannel.cpp
#include "FtpDataChannel.h"
#include "SslCapableTcpServer.h"
#include <QTimer>
#include <memory>

FtpDataChannel::FtpDataChannel(QObject *parent)
    : QObject(parent)
{
}

FtpDataChannel::~FtpDataChannel()
{
    if (m_passiveServer)
        m_passiveServer->close();
    if (m_socket && m_socket->state() != QAbstractSocket::UnconnectedState)
        m_socket->disconnectFromHost();
}

void FtpDataChannel::setEncryption(bool enabled, const QSslConfiguration &sslConfiguration)
{
    m_encrypt = enabled;
    m_sslConfig = sslConfiguration;
}

quint16 FtpDataChannel::startPassive(const QHostAddress &bindAddress, quint16 rangeMin, quint16 rangeMax)
{
    m_mode = Mode::Passive;
    m_passiveServer = new SslCapableTcpServer();
    m_passiveServer->setParent(this);

    if (rangeMin > 0 && rangeMax >= rangeMin) {
        // Try each port in the configured range in turn (e.g. for a fixed
        // firewall hole), falling back to failure only if all are in use.
        for (quint32 p = rangeMin; p <= rangeMax; ++p) {
            if (m_passiveServer->listen(bindAddress, static_cast<quint16>(p)))
                return m_passiveServer->serverPort();
        }
        return 0;
    }

    // No range configured: let the OS pick any free ephemeral port - the
    // simplest, most portable default.
    if (!m_passiveServer->listen(bindAddress, 0))
        return 0;

    return m_passiveServer->serverPort();
}

void FtpDataChannel::prepareActive(const QHostAddress &clientAddress, quint16 clientPort)
{
    m_mode = Mode::Active;
    m_activeAddress = clientAddress;
    m_activePort = clientPort;
}

void FtpDataChannel::finishWithEncryptionIfNeeded(QSslSocket *socket, bool weAreServer,
                                                   std::function<void(QTcpSocket *)> deliver)
{
    if (!m_encrypt) {
        deliver(socket);
        return;
    }

    auto delivered = std::make_shared<bool>(false);
    auto safeDeliver = [deliver, delivered](QTcpSocket *s) {
        if (*delivered) return;
        *delivered = true;
        deliver(s);
    };

    auto encConn = std::make_shared<QMetaObject::Connection>();
    auto errConn = std::make_shared<QMetaObject::Connection>();

    *encConn = connect(socket, &QSslSocket::encrypted, this, [socket, safeDeliver, encConn, errConn]() {
        QObject::disconnect(*encConn);
        QObject::disconnect(*errConn);
        safeDeliver(socket);
    });

    *errConn = connect(socket, &QSslSocket::errorOccurred, this,
                        [safeDeliver, encConn, errConn](QAbstractSocket::SocketError) {
                            QObject::disconnect(*encConn);
                            QObject::disconnect(*errConn);
                            safeDeliver(nullptr);
                        });

    socket->setSslConfiguration(m_sslConfig);
    if (weAreServer)
        socket->startServerEncryption();
    else
        socket->startClientEncryption();
}

void FtpDataChannel::requestSocket(std::function<void(QTcpSocket *)> onReady, int timeoutMs)
{
    // Guarantees onReady() fires exactly once, no matter how many signals
    // (connected/errorOccurred/newConnection/timeout) end up racing each
    // other - a late/spurious signal after the transfer already completed
    // must never re-invoke the caller's completion logic.
    auto delivered = std::make_shared<bool>(false);
    auto deliver = [onReady, delivered](QTcpSocket *socket) {
        if (*delivered)
            return;
        *delivered = true;
        onReady(socket);
    };

    if (m_mode == Mode::Passive) {
        auto onAccepted = [this, deliver]() {
            m_socket = qobject_cast<QSslSocket *>(m_passiveServer->nextPendingConnection());
            // We (the server) accepted the connection, so we are the TLS server side.
            finishWithEncryptionIfNeeded(m_socket, /*weAreServer=*/true, deliver);
        };

        if (m_passiveServer->hasPendingConnections()) {
            onAccepted();
            return;
        }

        auto *timer = new QTimer(this);
        timer->setSingleShot(true);

        auto conn = std::make_shared<QMetaObject::Connection>();
        *conn = connect(m_passiveServer, &QTcpServer::newConnection, this, [timer, conn, onAccepted]() {
            QObject::disconnect(*conn);
            timer->stop();
            timer->deleteLater();
            onAccepted();
        });

        connect(timer, &QTimer::timeout, this, [deliver, conn]() {
            QObject::disconnect(*conn);
            deliver(nullptr);
        });

        timer->start(timeoutMs);
        return;
    }

    if (m_mode == Mode::Active) {
        m_socket = new QSslSocket(this);

        auto connectedConn = std::make_shared<QMetaObject::Connection>();
        auto errorConn = std::make_shared<QMetaObject::Connection>();

        *connectedConn = connect(m_socket, &QSslSocket::connected, this,
                                  [this, deliver, connectedConn, errorConn]() {
                                      QObject::disconnect(*connectedConn);
                                      QObject::disconnect(*errorConn);
                                      // We initiated the connection, so we are the TLS client side.
                                      finishWithEncryptionIfNeeded(m_socket, /*weAreServer=*/false, deliver);
                                  });

        *errorConn = connect(m_socket, &QSslSocket::errorOccurred, this,
                              [deliver, connectedConn, errorConn](QAbstractSocket::SocketError) {
                                  QObject::disconnect(*connectedConn);
                                  QObject::disconnect(*errorConn);
                                  deliver(nullptr);
                              });

        m_socket->connectToHost(m_activeAddress, m_activePort);
        return;
    }

    deliver(nullptr); // no PASV/PORT was issued
}
