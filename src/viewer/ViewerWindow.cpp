#include "ViewerWindow.h"

#include "app/Dialogs.h"
#include "app/Theme.h"
#include "ops/Shell.h"
#include "viewer/Highlighter.h"
#include "viewer/NumberedTextEdit.h"

#include <QAction>
#include <QCloseEvent>
#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QStringDecoder>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>

namespace {

constexpr qsizetype kSniffBytes = 8192;  // this much is looked at to tell text from the rest

QString tr(const char *text)
{
    return QCoreApplication::translate("ViewerWindow", text);
}

// A zero byte in what was looked at: not text.
bool looksBinary(const QByteArray &bytes)
{
    return bytes.left(kSniffBytes).contains('\0');
}

// @MX:NOTE: [SPEC-EDIT-001] Esc here belongs to the bar, and only when the bar
// is closed does the key reach the window's close-on-Esc.
class FindField : public QLineEdit {
public:
    FindField(std::function<void()> onEscape,
              std::function<void(bool)> onReturn,
              QWidget *parent = nullptr)
        : QLineEdit(parent)
        , m_onEscape(std::move(onEscape))
        , m_onReturn(std::move(onReturn))
    {}

protected:
    void keyPressEvent(QKeyEvent *event) override
    {
        if (event->key() == Qt::Key_Escape && event->modifiers() == Qt::NoModifier) {
            m_onEscape();
            return;
        }
        if ((event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter)
            && (event->modifiers() == Qt::NoModifier || event->modifiers() == Qt::ShiftModifier)) {
            m_onReturn(event->modifiers() == Qt::ShiftModifier);
            return;
        }
        QLineEdit::keyPressEvent(event);
    }

private:
    std::function<void()> m_onEscape;
    std::function<void(bool)> m_onReturn;
};

}  // namespace

QString ViewerWindow::decode(const QByteArray &bytes, Encoding *encoding)
{
    QStringDecoder decoder(QStringDecoder::Utf8);
    const QString utf8 = decoder(bytes);
    if (!decoder.hasError()) {
        *encoding = Encoding::Utf8;
        return utf8;
    }
    // Taken byte for byte. Whatever the file's real encoding, nothing is
    // replaced: written back the same way, it is as it was. (The letters of
    // another encoding than Latin-1 just don't read right.)
    *encoding = Encoding::Latin1;
    return QString::fromLatin1(bytes);
}

ViewerWindow *ViewerWindow::open(const QString &path, Mode mode, Dialogs &dialogs, QWidget *parent)
{
    auto *window = new ViewerWindow(path, mode, dialogs, parent);
    window->show();
    return window;
}

ViewerWindow::ViewerWindow(const QString &path, Mode mode, Dialogs &dialogs, QWidget *parent)
    : QWidget(parent, Qt::Window)
    , m_path(QFileInfo(path).absoluteFilePath())
    , m_mode(mode)
    , m_dialogs(dialogs)
{
    setAttribute(Qt::WA_DeleteOnClose);
    resize(760, 560);

    auto *layout = new QVBoxLayout(this);
    auto *numbered = new NumberedTextEdit;
    m_text = numbered;
    m_text->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    // Tab indents here, as in an editor; the cursor stays in the text.
    m_text->setTabChangesFocus(false);
    layout->addWidget(m_text, 1);

    m_findBar = new QWidget;
    m_findBar->setObjectName(QStringLiteral("findBar"));
    auto *findLayout = new QHBoxLayout(m_findBar);
    findLayout->setContentsMargins(0, 0, 0, 0);
    m_findField = new FindField(
            [this] { closeFindBar(); },
            [this](bool backward) { findNext(backward); });
    m_findField->setObjectName(QStringLiteral("findField"));
    m_findField->setPlaceholderText(tr("Find"));
    findLayout->addWidget(m_findField, 1);

    auto *prevBtn = new QToolButton;
    prevBtn->setObjectName(QStringLiteral("findPrev"));
    prevBtn->setText(tr("Previous"));
    connect(prevBtn, &QToolButton::clicked, this, [this] { findNext(true); });
    findLayout->addWidget(prevBtn);

    auto *nextBtn = new QToolButton;
    nextBtn->setObjectName(QStringLiteral("findNext"));
    nextBtn->setText(tr("Next"));
    connect(nextBtn, &QToolButton::clicked, this, [this] { findNext(false); });
    findLayout->addWidget(nextBtn);

    m_findCase = new QToolButton;
    m_findCase->setObjectName(QStringLiteral("findCase"));
    m_findCase->setText(tr("Aa"));
    m_findCase->setCheckable(true);
    connect(m_findCase, &QToolButton::toggled, this, [this] { updateFindWashes(); });
    findLayout->addWidget(m_findCase);

    m_findWords = new QToolButton;
    m_findWords->setObjectName(QStringLiteral("findWords"));
    m_findWords->setText(tr("Word"));
    m_findWords->setCheckable(true);
    connect(m_findWords, &QToolButton::toggled, this, [this] { updateFindWashes(); });
    findLayout->addWidget(m_findWords);

    if (m_mode == Mode::Edit) {
        m_findReplace = new QLineEdit;
        m_findReplace->setObjectName(QStringLiteral("findReplace"));
        m_findReplace->setPlaceholderText(tr("Replace"));
        findLayout->addWidget(m_findReplace, 1);

        auto *replaceBtn = new QToolButton;
        replaceBtn->setObjectName(QStringLiteral("findReplaceOne"));
        replaceBtn->setText(tr("Replace"));
        connect(replaceBtn, &QToolButton::clicked, this, [this] { replaceOne(); });
        findLayout->addWidget(replaceBtn);

        auto *replaceAllBtn = new QToolButton;
        replaceAllBtn->setObjectName(QStringLiteral("findReplaceAll"));
        replaceAllBtn->setText(tr("Replace All"));
        connect(replaceAllBtn, &QToolButton::clicked, this, [this] { replaceAll(); });
        findLayout->addWidget(replaceAllBtn);
    }

    connect(m_findField, &QLineEdit::textChanged, this, [this] { updateFindWashes(); });
    connect(m_text->document(), &QTextDocument::contentsChanged,
            this, [this] { updateFindWashes(); });
    m_findBar->hide();
    layout->addWidget(m_findBar);

    auto *row = new QHBoxLayout;
    auto *wrap = new QToolButton;
    wrap->setText(tr("Wrap long lines"));
    wrap->setCheckable(true);
    wrap->setChecked(mode == Mode::View);
    const auto setWrap = [this](bool on) {
        m_text->setLineWrapMode(on ? QPlainTextEdit::WidgetWidth : QPlainTextEdit::NoWrap);
    };
    setWrap(wrap->isChecked());
    connect(wrap, &QToolButton::toggled, this, setWrap);
    row->addWidget(wrap);
    m_note = new QLabel;
    row->addWidget(m_note, 1);
    layout->addLayout(row);

    // The file, read as it is encoded; saved the same way.
    QFile file(m_path);
    const bool opened = file.open(QIODevice::ReadOnly);
    const QByteArray bytes = opened ? file.readAll() : QByteArray();
    m_isText = opened && !looksBinary(bytes);
    if (m_isText) {
        m_text->setPlainText(decode(bytes, &m_encoding));
        if (bytes.contains("\r\n")) {
            m_lineEnding = "\r\n";
        }
        // @MX:WARN: [SPEC-VIEW-001] the highlighter is a child of the document
        // and lives with it; do not delete it by hand, and do not attach a
        // second one to the same document.
        Highlighter::forFile(m_path, m_text->document());

        m_watcher = new QFileSystemWatcher(this);
        m_watcher->addPath(m_path);
        m_changeTimer = new QTimer(this);
        m_changeTimer->setSingleShot(true);
        m_changeTimer->setInterval(150);
        connect(m_watcher, &QFileSystemWatcher::fileChanged, this, [this] {
            if (m_askingReload) {
                m_reloadStale = true;
            } else {
                m_changeTimer->start();
            }
        });
        connect(m_changeTimer, &QTimer::timeout, this, &ViewerWindow::handleFileChanged);
    } else {
        m_text->setPlainText(opened ? tr("(Not a text file: it is not shown.)")
                                    : tr("(The file could not be read.)"));
        if (opened) {
            auto *openWith = new QToolButton;
            openWith->setText(tr("Open it with its application"));
            connect(openWith, &QToolButton::clicked, this, [this] {
                Shell::open(m_path);
                close();
            });
            row->addWidget(openWith);
            m_note->setText(tr("This file is not text."));
        } else {
            m_note->setText(file.errorString());
        }
    }
    m_text->setReadOnly(!m_isText || m_mode == Mode::View);
    numbered->setNumbersVisible(m_isText);
    m_text->document()->setModified(false);
    m_text->moveCursor(QTextCursor::Start);
    if (m_isText && m_mode == Mode::View) {
        m_note->setText(tr("Read-only. To change the file, choose Edit (F4)."));
    }

    connect(m_text->document(), &QTextDocument::modificationChanged, this, &ViewerWindow::updateTitle);

    auto *save = new QAction(tr("Save"), this);
    save->setShortcut(QKeySequence::Save);
    connect(save, &QAction::triggered, this, [this] { ViewerWindow::save(); });
    addAction(save);

    auto *find = new QAction(tr("Find"), this);
    find->setShortcut(QKeySequence::Find);
    connect(find, &QAction::triggered, this, [this] { openFindBar(); });
    addAction(find);

    updateTitle();
    m_text->setFocus();
}

bool ViewerWindow::isModified() const
{
    return m_text->document()->isModified() && !m_text->isReadOnly();
}

bool ViewerWindow::save()
{
    if (!isModified()) {
        return true;
    }
    // The text shows every line ending the same way; the file gets its own back.
    QByteArray bytes;
    const QString text = m_text->toPlainText();
    if (m_encoding == Encoding::Latin1
        && std::any_of(text.begin(), text.end(), [](QChar c) { return c.unicode() > 0xff; })) {
        // Something was typed that the file's own encoding has no byte for.
        // Rather than lose it, the file becomes UTF-8.
        m_encoding = Encoding::Utf8;
        m_note->setText(tr("Saved as UTF-8: the new text does not fit the encoding the file had."));
        bytes = text.toUtf8();
    } else if (m_encoding == Encoding::Latin1) {
        bytes = text.toLatin1();
    } else {
        bytes = text.toUtf8();
    }
    if (m_lineEnding == QByteArrayLiteral("\r\n")) {
        bytes.replace("\n", "\r\n");
    }
    QFile file(m_path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate) || file.write(bytes) == -1) {
        m_dialogs.tell(tr("Save"), tr("%1 could not be saved: %2").arg(m_path, file.errorString()));
        return false;
    }
    m_text->document()->setModified(false);
    updateTitle();
    return true;
}

bool ViewerWindow::saveIfAsked()
{
    if (!isModified()) {
        return true;
    }
    const Dialogs::Answer answer = m_dialogs.ask(
            tr("Save changes?"), tr("%1 was changed. Save it?").arg(QFileInfo(m_path).fileName()));
    switch (answer) {
    case Dialogs::Answer::Yes:
        return save();
    case Dialogs::Answer::No:
        return true;
    case Dialogs::Answer::Cancel:
        return false;
    }
    return false;
}

void ViewerWindow::closeEvent(QCloseEvent *event)
{
    if (!saveIfAsked()) {
        event->ignore();
        return;
    }
    event->accept();
}

// This window is no QDialog, so Esc would reach it and do nothing. It closes
// like every other window of the app; with changes, the editor asks first,
// as a close with the mouse does.
void ViewerWindow::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape && event->modifiers() == Qt::NoModifier) {
        close();
        return;
    }
    QWidget::keyPressEvent(event);
}

void ViewerWindow::updateTitle()
{
    setWindowTitle(QStringLiteral("%1%2 \u2014 %3")
                           .arg(isModified() ? QStringLiteral("* ") : QString(),
                                QFileInfo(m_path).fileName(),
                                m_mode == Mode::View ? tr("Viewer") : tr("Editor")));
}

void ViewerWindow::openFindBar()
{
    if (!m_isText) {
        return;
    }
    m_findBar->show();
    m_findField->setFocus();
    m_findField->selectAll();
    updateFindWashes();
}

void ViewerWindow::closeFindBar()
{
    m_findBar->hide();
    m_text->setExtraSelections({});
    m_text->setFocus();
}

// @MX:WARN: [SPEC-EDIT-001] positions after an edit are stale by definition;
// recompute from the current text, never shift by an offset.
void ViewerWindow::updateFindWashes()
{
    if (!m_findBar || !m_findBar->isVisible() || m_findField->text().isEmpty()) {
        m_text->setExtraSelections({});
        return;
    }

    QTextDocument::FindFlags flags;
    if (m_findCase->isChecked()) {
        flags |= QTextDocument::FindCaseSensitively;
    }
    if (m_findWords->isChecked()) {
        flags |= QTextDocument::FindWholeWords;
    }

    const QString query = m_findField->text();
    QTextDocument *doc = m_text->document();
    const QTextCursor current = m_text->textCursor();
    QList<QTextEdit::ExtraSelection> selections;

    QTextCursor cursor(doc);
    while (true) {
        QTextCursor found = doc->find(query, cursor, flags);
        if (found.isNull()) {
            break;
        }
        const bool isCurrent = current.hasSelection()
                && found.selectionStart() == current.selectionStart()
                && found.selectionEnd() == current.selectionEnd();
        QTextEdit::ExtraSelection sel;
        sel.cursor = found;
        sel.format.setBackground(isCurrent ? Theme::accent() : Theme::hover());
        selections.append(sel);
        cursor = found;
    }

    m_text->setExtraSelections(selections);
}

void ViewerWindow::findNext(bool backward)
{
    if (!m_isText || m_findField->text().isEmpty()) {
        return;
    }

    QTextDocument::FindFlags flags;
    if (m_findCase->isChecked()) {
        flags |= QTextDocument::FindCaseSensitively;
    }
    if (m_findWords->isChecked()) {
        flags |= QTextDocument::FindWholeWords;
    }
    if (backward) {
        flags |= QTextDocument::FindBackward;
    }

    const QString query = m_findField->text();
    QTextDocument *doc = m_text->document();
    QTextCursor found = doc->find(query, m_text->textCursor(), flags);
    if (found.isNull()) {
        QTextCursor wrap(doc);
        if (backward) {
            wrap.movePosition(QTextCursor::End);
        }
        found = doc->find(query, wrap, flags);
    }
    if (!found.isNull()) {
        m_text->setTextCursor(found);
        updateFindWashes();
    }
}

void ViewerWindow::replaceOne()
{
    if (m_mode != Mode::Edit || !m_isText || m_findField->text().isEmpty()) {
        return;
    }

    const QString query = m_findField->text();
    QTextCursor cur = m_text->textCursor();
    const Qt::CaseSensitivity cs = m_findCase->isChecked() ? Qt::CaseSensitive : Qt::CaseInsensitive;
    if (!cur.hasSelection() || QString::compare(cur.selectedText(), query, cs) != 0) {
        findNext(false);
        cur = m_text->textCursor();
        if (!cur.hasSelection() || QString::compare(cur.selectedText(), query, cs) != 0) {
            return;
        }
    }

    cur.insertText(m_findReplace->text());
    m_text->setTextCursor(cur);
    findNext(false);
}

// @MX:WARN: [SPEC-EDIT-001] the ranges are computed first and replaced
// back-to-front inside one edit block; replacing forward through live
// searches loops when the replacement contains the query.
void ViewerWindow::replaceAll()
{
    if (m_mode != Mode::Edit || !m_isText || m_findField->text().isEmpty()) {
        return;
    }

    QTextDocument::FindFlags flags;
    if (m_findCase->isChecked()) {
        flags |= QTextDocument::FindCaseSensitively;
    }
    if (m_findWords->isChecked()) {
        flags |= QTextDocument::FindWholeWords;
    }

    const QString query = m_findField->text();
    const QString replacement = m_findReplace->text();
    QTextDocument *doc = m_text->document();
    QList<QTextCursor> matches;

    QTextCursor cursor(doc);
    while (true) {
        QTextCursor found = doc->find(query, cursor, flags);
        if (found.isNull()) {
            break;
        }
        matches.append(found);
        cursor = found;
    }
    if (matches.isEmpty()) {
        return;
    }

    QTextCursor editCursor(doc);
    editCursor.beginEditBlock();
    for (int i = matches.size() - 1; i >= 0; --i) {
        matches[i].insertText(replacement);
    }
    editCursor.endEditBlock();
    updateFindWashes();
}

// @MX:ANCHOR: [SPEC-EDIT-001] the order of its steps is the contract: decode
// first, the would-save bytes equal to the file's bytes is the no-op the
// window's own save takes, ask only when modified, never re-enter while the
// question is open, re-add the watch in every case that touched the file.
void ViewerWindow::handleFileChanged()
{
    if (!m_isText) {
        return;
    }
    QFile file(m_path);
    if (!file.open(QIODevice::ReadOnly)) {
        return;
    }
    const QByteArray diskBytes = file.readAll();
    if (m_watcher && !m_watcher->files().contains(m_path)) {
        m_watcher->addPath(m_path);
    }

    // @MX:WARN: [SPEC-EDIT-001] the encode/ending rules mirror save()'s
    // (ViewerWindow.cpp:154-169) because save() is frozen and is not called
    // for a comparison; if save()'s rules ever change, both places change together.
    QByteArray wouldSave;
    const QString text = m_text->toPlainText();
    if (m_encoding == Encoding::Latin1
        && std::any_of(text.begin(), text.end(), [](QChar c) { return c.unicode() > 0xff; })) {
        wouldSave = text.toUtf8();
    } else if (m_encoding == Encoding::Latin1) {
        wouldSave = text.toLatin1();
    } else {
        wouldSave = text.toUtf8();
    }
    if (m_lineEnding == QByteArrayLiteral("\r\n")) {
        wouldSave.replace("\n", "\r\n");
    }
    if (wouldSave == diskBytes) {
        return;
    }

    if (isModified()) {
        m_askingReload = true;
        m_reloadStale = false;
        const Dialogs::Answer answer = m_dialogs.ask(
                tr("File changed"),
                tr("%1 was changed outside this window. Reload it?").arg(QFileInfo(m_path).fileName()));
        m_askingReload = false;
        if (answer != Dialogs::Answer::Yes) {
            if (m_reloadStale) {
                m_reloadStale = false;
                m_changeTimer->start();
            }
            return;
        }
    }

    const int blockNum = m_text->textCursor().blockNumber();
    m_text->setPlainText(decode(diskBytes, &m_encoding));
    m_lineEnding = diskBytes.contains("\r\n") ? QByteArrayLiteral("\r\n") : QByteArrayLiteral("\n");
    m_text->document()->setModified(false);
    const int maxBlock = std::max(0, m_text->document()->blockCount() - 1);
    const QTextBlock targetBlock = m_text->document()->findBlockByNumber(std::clamp(blockNum, 0, maxBlock));
    m_text->setTextCursor(QTextCursor(targetBlock));
    updateFindWashes();

    if (m_reloadStale) {
        m_reloadStale = false;
        m_changeTimer->start();
    }
}
