#pragma once

#include <QProcess>
#include <QProcessEnvironment>
#include <QTimer>
#include <functional>

// A single in-flight, read-only helper. A cancelled reply must never overwrite
// a newer value, even if the panel reopens before the old process exits.
class StatusQuery final : public QObject
{
public:
    using Reply = std::function<void(int, const QString &)>;

    void run(const QString &program, const QStringList &args, Reply reply, int timeoutMs = 1500)
    {
        if (m_pending) return;
        auto *proc = new QProcess(this);
        m_pending = proc;
        auto env = QProcessEnvironment::systemEnvironment();
        env.insert("LC_ALL", "C");
        proc->setProcessEnvironment(env);
        proc->setStandardInputFile(QProcess::nullDevice());

        auto finish = [this, proc, reply = std::move(reply)](int code) {
            proc->deleteLater();
            if (m_pending != proc) return;
            m_pending = nullptr;
            reply(code, QString::fromUtf8(proc->readAllStandardOutput()).trimmed());
        };
        connect(proc, &QProcess::finished, this, [finish](int code, QProcess::ExitStatus status) {
            finish(status == QProcess::NormalExit ? code : -1);
        });
        connect(proc, &QProcess::errorOccurred, this, [finish](QProcess::ProcessError error) {
            if (error == QProcess::FailedToStart) finish(-1);
        });
        QTimer::singleShot(timeoutMs, proc, &QProcess::kill);
        proc->start(program, args);
    }

    void cancel()
    {
        if (m_pending) {
            auto *proc = m_pending;
            m_pending = nullptr;
            proc->kill();
        }
    }

private:
    QProcess *m_pending = nullptr;
};
