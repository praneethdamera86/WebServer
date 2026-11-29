// Logger header

#pragma once
#include <QString>

class Logger {
public:
    static Logger& instance();
    void write(const QString& level, const QString& message);

private:
    Logger() = default;
};

