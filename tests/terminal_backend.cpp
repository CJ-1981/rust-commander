#include "terminal/TerminalBackend.h"

#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

class TerminalBackendTest : public QObject
{
    Q_OBJECT

private slots:
    void startEchoResizeStop()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        auto backend = TerminalBackend::create();
        QVERIFY(backend != nullptr);
        QVERIFY(!backend->isRunning());

        QSignalSpy outputSpy(backend.get(), &TerminalBackend::outputReceived);
        QVERIFY(backend->start(dir.path(), 80, 24));
        QVERIFY(backend->isRunning());

        backend->resize(120, 40);
        backend->write("echo hello_pty_test\n");

        QByteArray allOutput;
        for (int i = 0; i < 40; ++i) {
            QTest::qWait(50);
            while (!outputSpy.isEmpty()) {
                allOutput.append(outputSpy.takeFirst().at(0).toByteArray());
            }
            if (allOutput.contains("hello_pty_test"))
                break;
        }
        QVERIFY2(allOutput.contains("hello_pty_test"), allOutput.constData());

        backend->stop();
        QVERIFY(!backend->isRunning());
    }
};

QTEST_MAIN(TerminalBackendTest)
#include "terminal_backend.moc"
