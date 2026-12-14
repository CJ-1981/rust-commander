#pragma once

#include <QString>

#include <optional>

#include "ops/FileOps.h"

class QWidget;

// The questions the app asks the user. The app shows window dialogs
// (GuiDialogs); tests answer from a script.
class Dialogs {
public:
    virtual ~Dialogs() = default;

    enum class Answer {
        Yes,
        No,
        Cancel,
    };

    // A text the user enters. Nothing when cancelled; an empty text is a text.
    virtual std::optional<QString> askText(const QString &title, const QString &label,
                                           const QString &value = {}) = 0;
    // A question with Yes / No / Cancel.
    virtual Answer ask(const QString &title, const QString &text) = 0;
    // Something to read, with an OK.
    virtual void tell(const QString &title, const QString &text) = 0;
    // What to do with a target that exists already; a Rename answer carries
    // the name to write under.
    virtual FileOps::Answer askOverwrite(const QString &target) = 0;
    // The same question; `canAskAgain` false leaves the "all" buttons out.
    virtual FileOps::Answer askOverwrite(const QString &target, bool canAskAgain)
    {
        Q_UNUSED(canAskAgain)
        return askOverwrite(target);
    }
    // A folder meeting a folder of the same name: Merge, Overwrite (Replace),
    // Skip or Cancel.
    virtual FileOps::Existing askMerge(const QString &folder) = 0;
};

// Window dialogs over `parent`.
class GuiDialogs : public Dialogs {
public:
    explicit GuiDialogs(QWidget *parent)
        : m_parent(parent)
    {
    }

    std::optional<QString> askText(const QString &title, const QString &label,
                                   const QString &value = {}) override;
    Answer ask(const QString &title, const QString &text) override;
    void tell(const QString &title, const QString &text) override;
    FileOps::Answer askOverwrite(const QString &target) override;
    FileOps::Answer askOverwrite(const QString &target, bool canAskAgain) override;
    FileOps::Existing askMerge(const QString &folder) override;

    bool askSftpHostKey(QWidget *parent, const QString &host, int port,
                        const QString &keyType, const QString &fingerprintSha256,
                        bool isMismatch);
    bool askSshPassphrase(QWidget *parent, const QString &keyPath, QString *passphrase);
    bool askSshPassword(QWidget *parent, const QString &user, const QString &host, QString *password);
    bool askSftpConnect(QWidget *parent, QString *sftpUrl);
    void installSftpPrompts(QWidget *parent);

private:
    // Asked until the name passes the validator and is free in the target's
    // folder, or cancelled; a refusal is shown and asked again.
    FileOps::Answer askForNewName(const QString &target);

    QWidget *m_parent;
};
