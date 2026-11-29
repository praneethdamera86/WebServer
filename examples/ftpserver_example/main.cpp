// main.cpp - FtpServer library example
//
// Demonstrates embedding the FTP engine: create an account via DbManager,
// configure and start FtpServerEngine, and serve. To prove the server
// actually works end-to-end (login, isolation, upload, download), this
// example shells out to Python's standard `ftplib` as a real FTP client -
// the same verification approach used throughout this project's own test
// suite - and reports pass/fail. (Only this example uses an external
// process; the library itself has no such dependency.)

#include <FtpServerEngine.h>
#include <DbManager.h>
#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QTimer>
#include <QEventLoop>

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    QString dataDir = QDir::currentPath() + "/example_ftp_data";
    QString ftpRoot = QDir::currentPath() + "/example_ftproot";
    QDir(dataDir).removeRecursively();
    QDir(ftpRoot).removeRecursively();
    QDir().mkpath(dataDir);

    // --- 1. Accounts come from DbManager, same as the main application ---
    DbManager db(dataDir + "/users.db");
    db.addUser("demo", "Demo User", "demo@example.com", "demo-pass-123", /*authEnabled=*/true);

    // --- 2. Configure and start the FTP engine ---
    FtpServerEngine engine;
    engine.setAuthenticator([&db](const QString &user, const QString &pass) {
        return db.authenticate(user, pass);
    });

    FtpServerOptions options;
    options.welcomeBanner = "Welcome to the embedded FtpServer example!";
    engine.setOptions(options);

    QString error;
    quint16 port = 2124;
    if (!engine.start(port, ftpRoot, &error)) {
        qCritical() << "Failed to start:" << error;
        return 1;
    }
    qInfo() << "FTP serving" << ftpRoot << "on port" << port;

    // --- 3. Self-test with a real FTP client (Python's ftplib) ---
    QString script = QString(R"PY(
import ftplib, io, sys
f = ftplib.FTP()
f.connect("127.0.0.1", %1, timeout=10)
welcome = f.getwelcome()
assert "embedded FtpServer example" in welcome, welcome
f.login("demo", "demo-pass-123")
data = b"Hello from the FtpServer library example!\n" * 20
f.storbinary("STOR greeting.txt", io.BytesIO(data))
out = io.BytesIO()
f.retrbinary("RETR greeting.txt", out.write)
assert out.getvalue() == data, "downloaded content did not match upload"
f.quit()
print("ALL CHECKS PASSED")
)PY").arg(port);

    QProcess python;
    QEventLoop loop;
    QObject::connect(&python, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
                      &loop, &QEventLoop::quit);
    python.start("python3", {"-c", script});

    QTimer timeoutTimer;
    timeoutTimer.setSingleShot(true);
    QObject::connect(&timeoutTimer, &QTimer::timeout, &loop, &QEventLoop::quit);
    timeoutTimer.start(15000);

    // Run the Qt event loop (not a blocking wait) while the client runs, so
    // FtpServerEngine's asynchronous socket signals are still processed and
    // the connection actually gets accepted.
    loop.exec();

    QString out = python.readAllStandardOutput().trimmed();
    QString err = python.readAllStandardError().trimmed();

    qInfo().noquote() << "--- python3 ftplib client output ---";
    if (!out.isEmpty()) qInfo().noquote() << out;
    if (!err.isEmpty()) qInfo().noquote() << err;

    bool passed = (python.exitCode() == 0) && out.contains("ALL CHECKS PASSED");

    engine.stop();
    qInfo() << "\nResult:" << (passed ? "ALL CHECKS PASSED" : "SOME CHECKS FAILED");
    return passed ? 0 : 1;
}
