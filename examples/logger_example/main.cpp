// main.cpp - Logger library example
//
// Demonstrates the entire public API of the Logger library: a single
// shared, file-based logger any part of an application can write to.
// Logger::instance() is a Meyer's singleton - no setup call is required
// before first use.

#include <Logger.h>
#include <QCoreApplication>
#include <QDebug>
#include <QFile>
#include <QStandardPaths>
#include <QTextStream>

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    // Write a few entries at different levels. Level is just a free-text
    // label ("INFO"/"WARN"/"ERROR"/"DEBUG" are the conventions used
    // throughout this SDK, but Logger accepts any string).
    Logger::instance().write("INFO", "Application started.");
    Logger::instance().write("INFO", "Connected to database.");
    Logger::instance().write("WARN", "Configuration file not found, using defaults.");
    Logger::instance().write("ERROR", "Failed to bind port 80 (permission denied).");
    Logger::instance().write("DEBUG", "Cache hit ratio: 94.2%");

    // Logger writes to <AppDataLocation>/webserver.log - print that path
    // and echo the file's contents back, so this example is self-verifying.
    QString logPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/webserver.log";
    qInfo() << "Log file:" << logPath;

    QFile file(logPath);
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qInfo() << "--- last lines written by this run ---";
        QTextStream in(&file);
        while (!in.atEnd())
            qInfo().noquote() << in.readLine();
    } else {
        qWarning() << "Could not read back the log file.";
        return 1;
    }

    return 0;
}
