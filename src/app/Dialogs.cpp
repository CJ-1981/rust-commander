#include "Dialogs.h"
#include "ops/Sftp.h"

#include <QThread>

#include <QAbstractButton>
#include <QCoreApplication>
#include <QFileInfo>
#include <QInputDialog>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QWidget>

#include <filesystem>
#include <system_error>

namespace fs = std::filesystem;

namespace {

QString tr(const char *text)
{
    return QCoreApplication::translate("Dialogs", text);
}

// The spelling FileOps uses, so that a path is seen the same way here.
fs::path toPath(const QString &text)
{
#ifdef Q_OS_WIN
    return fs::path(text.toStdWString());
#else
    return fs::path(text.toStdString());
#endif
}

}  // namespace

std::optional<QString> GuiDialogs::askText(const QString &title, const QString &label,
                                            const QString &value)
{
    bool ok = false;
    const QString text = QInputDialog::getText(m_parent, title, label, QLineEdit::Normal, value, &ok);
    if (!ok) {
        return std::nullopt;
    }
    return text;
}

Dialogs::Answer GuiDialogs::ask(const QString &title, const QString &text)
{
    QMessageBox box(m_parent);
    box.setIcon(QMessageBox::Question);
    box.setWindowTitle(title);
    box.setText(text);
    auto *yes = box.addButton(QMessageBox::Yes);
    auto *no = box.addButton(QMessageBox::No);
    auto *cancel = box.addButton(QMessageBox::Cancel);
    // Yes is what the keys say: Y, Cmd+Y, or plain Return. N says no, and
    // Esc stays where it always was, on Cancel. The shortcuts are the
    // dialog's alone, so they stand in no one's way elsewhere.
    yes->setShortcut(QKeySequence(QStringLiteral("Y, Ctrl+Y")));
    no->setShortcut(QKeySequence(QStringLiteral("N, Ctrl+N")));
    box.setDefaultButton(yes);
    box.exec();

    QAbstractButton *clicked = box.clickedButton();
    if (clicked == yes) {
        return Answer::Yes;
    }
    if (clicked == no) {
        return Answer::No;
    }
    Q_UNUSED(cancel)
    return Answer::Cancel;
}

void GuiDialogs::tell(const QString &title, const QString &text)
{
    QMessageBox::warning(m_parent, title, text);
}

FileOps::Answer GuiDialogs::askOverwrite(const QString &target)
{
    return askOverwrite(target, true);
}

// `canAskAgain` false: the job is one plain file, so Replace all and Skip
// all are left out; they could only ever apply to this one question.
FileOps::Answer GuiDialogs::askOverwrite(const QString &target, bool canAskAgain)
{
    QMessageBox box(m_parent);
    box.setIcon(QMessageBox::Question);
    box.setWindowTitle(tr("Already there"));
    box.setText(tr("Something with this name is already there. Replace it?"));
    box.setInformativeText(target);
    box.setStandardButtons(QMessageBox::Cancel);
    QAbstractButton *replace = box.addButton(tr("Replace"), QMessageBox::ActionRole);
    QAbstractButton *skip = box.addButton(tr("Skip"), QMessageBox::ActionRole);
    QAbstractButton *keepBoth = box.addButton(tr("Keep both"), QMessageBox::ActionRole);
    QAbstractButton *rename = box.addButton(tr("Rename…"), QMessageBox::ActionRole);
    QAbstractButton *replaceAll = nullptr;
    QAbstractButton *skipAll = nullptr;
    if (canAskAgain) {
        replaceAll = box.addButton(tr("Replace all"), QMessageBox::ActionRole);
        skipAll = box.addButton(tr("Skip all"), QMessageBox::ActionRole);
    }
    // One letter per answer, Esc for Cancel; the shortcuts live only while
    // the question is up.
    replace->setShortcut(QKeySequence(QStringLiteral("R, Ctrl+R")));
    skip->setShortcut(QKeySequence(QStringLiteral("S, Ctrl+S")));
    keepBoth->setShortcut(QKeySequence(QStringLiteral("K, Ctrl+K")));
    rename->setShortcut(QKeySequence(QStringLiteral("N, Ctrl+N")));
    if (replaceAll && skipAll) {
        replaceAll->setShortcut(QKeySequence(QStringLiteral("A, Ctrl+A")));
        skipAll->setShortcut(QKeySequence(QStringLiteral("L, Ctrl+L")));
    }
    if (auto *pushReplace = qobject_cast<QPushButton *>(replace)) {
        box.setDefaultButton(pushReplace);
    }
    box.exec();

    QAbstractButton *clicked = box.clickedButton();
    if (clicked == replace) {
        return FileOps::Existing::Overwrite;
    }
    if (clicked == skip) {
        return FileOps::Existing::Skip;
    }
    if (clicked == keepBoth) {
        return FileOps::Existing::KeepBoth;
    }
    if (clicked == rename) {
        return askForNewName(target);
    }
    if (clicked == replaceAll) {
        return FileOps::Existing::OverwriteAll;
    }
    if (clicked == skipAll) {
        return FileOps::Existing::SkipAll;
    }
    return FileOps::Existing::Cancel;
}

// The name for a Rename, asked until it passes and is free, or cancelled.
// The folder the checks run against is the folder of the target the
// question carries; taken is what the file system says, so a name that
// differs only by case counts as taken there too.
FileOps::Answer GuiDialogs::askForNewName(const QString &target)
{
    const QString folder = QFileInfo(target).absolutePath();
    QString name = QFileInfo(target).fileName();
    QString reason;
    while (true) {
        bool ok = false;
        name = QInputDialog::getText(m_parent, tr("Rename"),
                                     reason.isEmpty() ? tr("The new name:") : reason,
                                     QLineEdit::Normal, name, &ok);
        if (!ok) {
            return {FileOps::Existing::Cancel};
        }
        if (!FileOps::isAllowedName(name, &reason)) {
            continue;  // the reason is the label of the next ask
        }
        std::error_code ec;
        if (fs::exists(fs::symlink_status(toPath(folder + QLatin1Char('/') + name), ec))) {
            reason = tr("Something with this name is already there.");
            continue;
        }
        return {FileOps::Existing::Rename, name};
    }
}

// The folder question: a small modal of its own, since a folder meeting a
// folder has other answers than a file has. Merge is the default button, so
// Return says Merge; Esc stays on Cancel.
FileOps::Existing GuiDialogs::askMerge(const QString &folder)
{
    QMessageBox box(m_parent);
    box.setIcon(QMessageBox::Question);
    box.setWindowTitle(tr("Already there"));
    box.setText(tr("A folder with this name is already there."));
    box.setInformativeText(folder);
    box.setStandardButtons(QMessageBox::Cancel);
    QAbstractButton *merge = box.addButton(tr("Merge"), QMessageBox::ActionRole);
    QAbstractButton *replace = box.addButton(tr("Replace"), QMessageBox::ActionRole);
    QAbstractButton *skip = box.addButton(tr("Skip"), QMessageBox::ActionRole);
    replace->setShortcut(QKeySequence(QStringLiteral("R, Ctrl+R")));
    skip->setShortcut(QKeySequence(QStringLiteral("S, Ctrl+S")));
    if (auto *pushMerge = qobject_cast<QPushButton *>(merge)) {
        box.setDefaultButton(pushMerge);
    }
    box.exec();

    QAbstractButton *clicked = box.clickedButton();
    if (clicked == merge) {
        return FileOps::Existing::Merge;
    }
    if (clicked == replace) {
        return FileOps::Existing::Overwrite;
    }
    if (clicked == skip) {
        return FileOps::Existing::Skip;
    }
    return FileOps::Existing::Cancel;
}

bool GuiDialogs::askSftpHostKey(QWidget *parent, const QString &host, int port,
                             const QString &keyType, const QString &fingerprintSha256,
                             bool isMismatch) {
    const QString title = isMismatch
                              ? QObject::tr("Host Key Changed")
                              : QObject::tr("Unknown Host Key");
    const QString body = isMismatch
                             ? QObject::tr("WARNING: The host key for %1:%2 has changed!\n"
                                           "Key type: %3\nFingerprint: %4\n\n"
                                           "Do you trust this new key and want to update known_hosts?")
                                   .arg(host).arg(port).arg(keyType, fingerprintSha256)
                             : QObject::tr("The authenticity of host %1:%2 cannot be established.\n"
                                           "Key type: %3\nFingerprint: %4\n\n"
                                           "Are you sure you want to trust this host and save its key?")
                                   .arg(host).arg(port).arg(keyType, fingerprintSha256);
    return QMessageBox::question(parent, title, body, QMessageBox::Yes | QMessageBox::No,
                                 QMessageBox::No) == QMessageBox::Yes;
}

bool GuiDialogs::askSshPassphrase(QWidget *parent, const QString &keyPath, QString *passphrase) {
    if (!passphrase) return false;
    bool ok = false;
    const QString res = QInputDialog::getText(
        parent, QObject::tr("SSH Key Passphrase"),
        QObject::tr("Enter passphrase for %1:").arg(keyPath),
        QLineEdit::Password, QString(), &ok);
    if (ok) *passphrase = res;
    return ok;
}

bool GuiDialogs::askSshPassword(QWidget *parent, const QString &user, const QString &host, QString *password) {
    if (!password) return false;
    bool ok = false;
    const QString res = QInputDialog::getText(
        parent, QObject::tr("SSH Password"),
        QObject::tr("Enter password for %1@%2:").arg(user, host),
        QLineEdit::Password, QString(), &ok);
    if (ok) *password = res;
    return ok;
}

bool GuiDialogs::askSftpConnect(QWidget *parent, QString *sftpUrl) {
    if (!sftpUrl) return false;
    bool ok = false;
    const QString initial = sftpUrl->isEmpty() ? QStringLiteral("sftp://") : *sftpUrl;
    const QString res = QInputDialog::getText(
        parent, QObject::tr("Connect to SFTP"),
        QObject::tr("Enter SFTP location (e.g. sftp://user@host:22/path):"),
        QLineEdit::Normal, initial, &ok);
    if (!ok || res.trimmed().isEmpty()) return false;
    QString trimmed = res.trimmed();
    if (!Sftp::SftpPath::isSftpPath(trimmed)) {
        trimmed.prepend(QStringLiteral("sftp://"));
    }
    *sftpUrl = trimmed;
    return true;
}

void GuiDialogs::installSftpPrompts(QWidget *parent) {
    Sftp::PromptCallbacks cbs;
    cbs.confirmHostKey = [this, parent](const QString &host, int port, const QString &keyType,
                                        const QString &fp, bool isMismatch) -> bool {
        if (QThread::currentThread() == qApp->thread()) {
            return askSftpHostKey(parent, host, port, keyType, fp, isMismatch);
        }
        bool result = false;
        QMetaObject::invokeMethod(
            qApp,
            [&]() { result = askSftpHostKey(parent, host, port, keyType, fp, isMismatch); },
            Qt::BlockingQueuedConnection);
        return result;
    };
    cbs.askPassphrase = [this, parent](const QString &keyPath, QString *passphrase) -> bool {
        if (QThread::currentThread() == qApp->thread()) {
            return askSshPassphrase(parent, keyPath, passphrase);
        }
        bool result = false;
        QMetaObject::invokeMethod(
            qApp,
            [&]() { result = askSshPassphrase(parent, keyPath, passphrase); },
            Qt::BlockingQueuedConnection);
        return result;
    };
    cbs.askPassword = [this, parent](const QString &user, const QString &host, QString *password) -> bool {
        if (QThread::currentThread() == qApp->thread()) {
            return askSshPassword(parent, user, host, password);
        }
        bool result = false;
        QMetaObject::invokeMethod(
            qApp,
            [&]() { result = askSshPassword(parent, user, host, password); },
            Qt::BlockingQueuedConnection);
        return result;
    };
    Sftp::setPromptCallbacks(std::move(cbs));
}
