// The questions the app asks, answered from the keyboard: Return says yes
// (it is the default button), Esc says nothing was agreed to, and the letter
// keys sit on the buttons themselves — Y and Cmd+Y for yes, N for no, one
// letter per answer of the overwrite question. A key sent straight to the
// dialog is what QDialog itself answers on; the letter shortcuts belong to
// the shortcut map, and are checked on the buttons.
#include <QAbstractButton>
#include <QApplication>
#include <functional>
#include <QInputDialog>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTest>
#include <QTemporaryDir>
#include <QTimer>

#include "app/Dialogs.h"
#include "helpers.h"
#include "ops/FileOps.h"

namespace {

// The question comes up and is closed with a key QDialog answers itself.
Dialogs::Answer asked(GuiDialogs &dialogs, Qt::Key key)
{
    QTimer::singleShot(0, [key] {
        QWidget *dialog = QApplication::activeModalWidget();
        Q_ASSERT(dialog);
        QTest::keyClick(dialog, key);
    });
    return dialogs.ask(QStringLiteral("A question"), QStringLiteral("Yes or no?"));
}

// The overwrite question comes up; what its buttons are is looked at from a
// scheduled callback, and it is closed with Esc.
FileOps::Answer overwriteClosedWithEscape(GuiDialogs &dialogs,
                                          const std::function<void(QMessageBox *)> &inspect)
{
    QTimer::singleShot(0, [inspect] {
        auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
        Q_ASSERT(box);
        inspect(box);
        QTest::keyClick(box, Qt::Key_Escape);
    });
    return dialogs.askOverwrite(QStringLiteral("/tmp/some-file.txt"));
}

// The button of a QMessageBox by its caption.
QAbstractButton *buttonOf(QMessageBox *box, const QString &caption)
{
    const QList<QAbstractButton *> buttons = box->buttons();
    for (QAbstractButton *button : buttons) {
        if (button->text() == caption) {
            return button;
        }
    }
    return nullptr;
}

// One-sequence text of a button's shortcut, to compare against.
QString shortcutOf(QAbstractButton *button)
{
    return button->shortcut().toString(QKeySequence::PortableText);
}

}  // namespace

class TestDialogs : public QObject {
    Q_OBJECT

private slots:
    void returnIsYes();
    void escapeIsCancel();
    void theLetterKeysSitOnTheButtons();
    void theOverwriteKeysSitOnItsButtons();
    void aTakenNameIsAskedForAgain();
    void anInvalidNameIsAskedForAgain();
    void theFolderQuestionKeysSitOnItsButtons();
    void aSingleFileIsNotOfferedAll();
};

void TestDialogs::returnIsYes()
{
    GuiDialogs dialogs(nullptr);
    // Return goes to the default button, and the default button is Yes, so
    // that the keyboard goes along: Y, Cmd+Y or Return all say yes.
    QCOMPARE(asked(dialogs, Qt::Key_Return), Dialogs::Answer::Yes);
    QCOMPARE(asked(dialogs, Qt::Key_Enter), Dialogs::Answer::Yes);
}

void TestDialogs::escapeIsCancel()
{
    GuiDialogs dialogs(nullptr);
    QCOMPARE(asked(dialogs, Qt::Key_Escape), Dialogs::Answer::Cancel);
}

void TestDialogs::theLetterKeysSitOnTheButtons()
{
    GuiDialogs dialogs(nullptr);
    QTimer::singleShot(0, [] {
        auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
        Q_ASSERT(box);
        QAbstractButton *yes = buttonOf(box, QStringLiteral("&Yes"));
        QAbstractButton *no = buttonOf(box, QStringLiteral("&No"));
        QVERIFY(yes);
        QVERIFY(no);
        QCOMPARE(shortcutOf(yes), QStringLiteral("Y, Ctrl+Y"));
        QCOMPARE(shortcutOf(no), QStringLiteral("N, Ctrl+N"));
        QCOMPARE(box->defaultButton(), qobject_cast<QPushButton *>(yes));
        QTest::keyClick(box, Qt::Key_Escape);
    });
    QCOMPARE(dialogs.ask(QStringLiteral("A question"), QStringLiteral("Yes or no?")),
             Dialogs::Answer::Cancel);
}

void TestDialogs::theOverwriteKeysSitOnItsButtons()
{
    GuiDialogs dialogs(nullptr);
    const FileOps::Answer answer = overwriteClosedWithEscape(dialogs, [](QMessageBox *box) {
        QAbstractButton *replace = buttonOf(box, QStringLiteral("Replace"));
        QVERIFY(replace);
        QCOMPARE(shortcutOf(replace), QStringLiteral("R, Ctrl+R"));
        QCOMPARE(shortcutOf(buttonOf(box, QStringLiteral("Skip"))), QStringLiteral("S, Ctrl+S"));
        QCOMPARE(shortcutOf(buttonOf(box, QStringLiteral("Replace all"))),
                 QStringLiteral("A, Ctrl+A"));
        QCOMPARE(shortcutOf(buttonOf(box, QStringLiteral("Skip all"))),
                 QStringLiteral("L, Ctrl+L"));
        QAbstractButton *keepBoth = buttonOf(box, QStringLiteral("Keep both"));
        QVERIFY2(keepBoth, "the Keep both button is missing");
        QCOMPARE(shortcutOf(keepBoth), QStringLiteral("K, Ctrl+K"));
        QAbstractButton *rename = buttonOf(box, QStringLiteral("Rename…"));
        QVERIFY2(rename, "the Rename… button is missing");
        QCOMPARE(shortcutOf(rename), QStringLiteral("N, Ctrl+N"));
        QCOMPARE(box->defaultButton(), qobject_cast<QPushButton *>(replace));
    });
    QCOMPARE(answer.choice, FileOps::Existing::Cancel);
}

// The name typed for a Rename is checked where it is typed. A name that is
// taken in the target's folder comes back with a reason and asks again; Esc
// there is a Cancel for the caller.
void TestDialogs::aTakenNameIsAskedForAgain()
{
    QTemporaryDir root;
    const QString folder = root.path() + "/dst";
    makeFolder(folder);
    writeFile(folder + "/taken.txt", "taken");

    bool nameWasAskedFor = false;
    std::optional<QString> labelAfterReturn;
    QTimer::singleShot(0, [&] {
        auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
        Q_ASSERT(box);
        // The button, clicked: a synthesized letter key sits in the shortcut
        // system as the first half of "N, Ctrl+N" and never arrives.
        QAbstractButton *rename = buttonOf(box, QStringLiteral("Rename…"));
        Q_ASSERT(rename);
        rename->click();  // the box closes, a name is asked for
        QTimer::singleShot(0, [&] {
            auto *input = qobject_cast<QInputDialog *>(QApplication::activeModalWidget());
            if (!input) {
                // No name was asked for: out of the question, and the checks
                // below the call say what missed.
                if (QWidget *modal = QApplication::activeModalWidget()) {
                    QTest::keyClick(modal, Qt::Key_Escape);
                }
                return;
            }
            nameWasAskedFor = true;
            // The keys go to the line edit: a key sent to the dialog itself
            // is only answered on Return and Esc, as in any QDialog.
            auto *edit = input->findChild<QLineEdit *>();
            Q_ASSERT(edit);
            edit->selectAll();
            QTest::keyClicks(edit, QStringLiteral("taken.txt"));
            QTest::keyClick(edit, Qt::Key_Return);  // taken: asked again
            QTimer::singleShot(0, [&] {
                auto *again = qobject_cast<QInputDialog *>(QApplication::activeModalWidget());
                if (again) {
                    labelAfterReturn = again->labelText();
                    QTest::keyClick(again, Qt::Key_Escape);  // the loop answers Cancel
                } else if (QWidget *modal = QApplication::activeModalWidget()) {
                    QTest::keyClick(modal, Qt::Key_Escape);
                }
            });
        });
    });
    GuiDialogs dialogs(nullptr);
    const FileOps::Answer answer =
            dialogs.askOverwrite(folder + QStringLiteral("/some-file.txt"));
    QVERIFY(nameWasAskedFor);
    QVERIFY(labelAfterReturn.has_value());
    QVERIFY2(labelAfterReturn->contains(QStringLiteral("already there")),
             qPrintable(*labelAfterReturn));
    QCOMPARE(answer.choice, FileOps::Existing::Cancel);
}

// The same, with a name the validator refuses: the reason shown is the
// validator's own, and it asks again.
void TestDialogs::anInvalidNameIsAskedForAgain()
{
    GuiDialogs dialogs(nullptr);
    bool nameWasAskedFor = false;
    std::optional<QString> labelAfterReturn;
    QTimer::singleShot(0, [&] {
        auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
        Q_ASSERT(box);
        QAbstractButton *rename = buttonOf(box, QStringLiteral("Rename…"));
        Q_ASSERT(rename);
        rename->click();  // the box closes, a name is asked for
        QTimer::singleShot(0, [&] {
            auto *input = qobject_cast<QInputDialog *>(QApplication::activeModalWidget());
            if (!input) {
                if (QWidget *modal = QApplication::activeModalWidget()) {
                    QTest::keyClick(modal, Qt::Key_Escape);
                }
                return;
            }
            nameWasAskedFor = true;
            auto *edit = input->findChild<QLineEdit *>();
            Q_ASSERT(edit);
            edit->selectAll();
            QTest::keyClicks(edit, QStringLiteral("a/b"));  // the validator refuses a "/"
            QTest::keyClick(edit, Qt::Key_Return);          // refused: asked again
            QTimer::singleShot(0, [&] {
                auto *again = qobject_cast<QInputDialog *>(QApplication::activeModalWidget());
                if (again) {
                    labelAfterReturn = again->labelText();
                    QTest::keyClick(again, Qt::Key_Escape);  // the loop answers Cancel
                } else if (QWidget *modal = QApplication::activeModalWidget()) {
                    QTest::keyClick(modal, Qt::Key_Escape);
                }
            });
        });
    });
    const FileOps::Answer answer = dialogs.askOverwrite(QStringLiteral("/tmp/some-file.txt"));
    QVERIFY(nameWasAskedFor);
    QVERIFY(labelAfterReturn.has_value());
    QVERIFY2(labelAfterReturn->contains(QStringLiteral("can't contain")),
             qPrintable(*labelAfterReturn));
    QCOMPARE(answer.choice, FileOps::Existing::Cancel);
}

// The folder question: its own small modal with Merge, Replace, Skip and the
// standard Cancel. Merge is the default button, so Return says Merge, and
// Esc says Cancel; Replace and Skip sit on R and S.
void TestDialogs::theFolderQuestionKeysSitOnItsButtons()
{
    GuiDialogs dialogs(nullptr);

    // First box: what its buttons are, answered with Return (the default).
    bool mergeWasTheDefault = false;
    QTimer::singleShot(0, [&] {
        auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
        if (!box) {
            return;  // no question came up: the checks below say what missed
        }
        QAbstractButton *merge = buttonOf(box, QStringLiteral("Merge"));
        QVERIFY2(merge, "the Merge button is missing");
        QCOMPARE(shortcutOf(buttonOf(box, QStringLiteral("Replace"))), QStringLiteral("R, Ctrl+R"));
        QCOMPARE(shortcutOf(buttonOf(box, QStringLiteral("Skip"))), QStringLiteral("S, Ctrl+S"));
        QVERIFY(box->button(QMessageBox::Cancel));  // the standard Cancel is there
        mergeWasTheDefault = box->defaultButton() == qobject_cast<QPushButton *>(merge);
        QTest::keyClick(box, Qt::Key_Return);
    });
    QCOMPARE(dialogs.askMerge(QStringLiteral("/tmp/some-folder")), FileOps::Existing::Merge);
    QVERIFY(mergeWasTheDefault);

    // A fresh box, closed with Esc.
    QTimer::singleShot(0, [&] {
        auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
        if (!box) {
            return;
        }
        QTest::keyClick(box, Qt::Key_Escape);
    });
    QCOMPARE(dialogs.askMerge(QStringLiteral("/tmp/some-folder")), FileOps::Existing::Cancel);
}

// A job that can ask once has no use for Replace all or Skip all: with
// `canAskAgain` false the question leaves the two buttons out.
void TestDialogs::aSingleFileIsNotOfferedAll()
{
    GuiDialogs dialogs(nullptr);
    QTimer::singleShot(0, [] {
        auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
        Q_ASSERT(box);
        QVERIFY(buttonOf(box, QStringLiteral("Replace")));
        QVERIFY(buttonOf(box, QStringLiteral("Skip")));
        QVERIFY(buttonOf(box, QStringLiteral("Keep both")));
        QVERIFY(buttonOf(box, QStringLiteral("Rename…")));
        QVERIFY(!buttonOf(box, QStringLiteral("Replace all")));
        QVERIFY(!buttonOf(box, QStringLiteral("Skip all")));
        QTest::keyClick(box, Qt::Key_Escape);
    });
    const FileOps::Answer answer =
            dialogs.askOverwrite(QStringLiteral("/tmp/some-file.txt"), false);
    QCOMPARE(answer.choice, FileOps::Existing::Cancel);
}

QTEST_MAIN(TestDialogs)
#include "dialogs.moc"
