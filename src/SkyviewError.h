#pragma once

#include <exception>
#include <QByteArray>
#include <QString>

// Fehler mit Angabe der fehlerliefernden Funktion
// (Querschnitt Fehlerbehandlung, siehe specs/roadmap.md).
class SkyviewError : public std::exception
{
public:
    SkyviewError(QString function, QString message)
        : m_function(std::move(function))
        , m_message(std::move(message))
        , m_what(m_function.toUtf8() + ": " + m_message.toUtf8())
    {
    }

    const QString &function() const { return m_function; }
    const QString &message() const { return m_message; }
    const char *what() const noexcept override { return m_what.constData(); }

private:
    QString m_function;
    QString m_message;
    QByteArray m_what;
};
