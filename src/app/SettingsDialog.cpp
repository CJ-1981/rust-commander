#include "SettingsDialog.h"

#include "Dialogs.h"
#include "MainWindow.h"
#include "Settings.h"
#include "Theme.h"
#include "ops/Shell.h"
#include "panels/PaneWidget.h"

#include <QAction>
#include <QActionGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollArea>
#include <QStackedWidget>
#include <QVBoxLayout>

#include <algorithm>

// @MX:NOTE: [SPEC-SETTINGS-001] Nothing in the dialog's path may call exec(); the strip swallows every key while armed (the Alt-mnemonic guard).
class SettingsDialog::CaptureStrip : public QWidget {
public:
    explicit CaptureStrip(QWidget *parent = nullptr)
        : QWidget(parent)
    {
        setFocusPolicy(Qt::StrongFocus);
        auto *layout = new QHBoxLayout(this);
        layout->setContentsMargins(6, 4, 6, 4);
        m_label = new QLabel(tr("Click a shortcut button to change it."), this);
        layout->addWidget(m_label);
        setVisible(false);
    }

    void arm(const QString &commandName,
             std::function<void(const QKeySequence &)> onCommit,
             std::function<void()> onCancel)
    {
        m_commandName = commandName;
        m_onCommit = std::move(onCommit);
        m_onCancel = std::move(onCancel);
        m_pending = QKeySequence();
        m_armed = true;
        m_label->setText(tr("Press new key for \"%1\", then Return (Esc cancels)…").arg(m_commandName));
        setVisible(true);
        setFocus(Qt::OtherFocusReason);
    }

    void disarm()
    {
        m_armed = false;
        m_pending = QKeySequence();
        setVisible(false);
    }

    bool isArmed() const { return m_armed; }

protected:
    void keyPressEvent(QKeyEvent *event) override
    {
        if (!m_armed) {
            QWidget::keyPressEvent(event);
            return;
        }
        event->accept();
        const int key = event->key();
        if (key == Qt::Key_Escape) {
            auto cb = m_onCancel;
            disarm();
            if (cb)
                cb();
            return;
        }
        if ((key == Qt::Key_Return || key == Qt::Key_Enter) && !m_pending.isEmpty()) {
            const QKeySequence seq = m_pending;
            auto cb = m_onCommit;
            disarm();
            if (cb)
                cb(seq);
            return;
        }
        if (key == Qt::Key_Control || key == Qt::Key_Shift || key == Qt::Key_Alt
            || key == Qt::Key_Meta || key == Qt::Key_AltGr) {
            return;
        }
        const Qt::KeyboardModifiers mods = event->modifiers() & ~Qt::KeypadModifier;
        m_pending = QKeySequence(static_cast<int>(mods) | key);
        m_label->setText(tr("\"%1\": %2 — press Return to apply, Esc to cancel")
                             .arg(m_commandName, m_pending.toString()));
    }

    void focusOutEvent(QFocusEvent *event) override
    {
        QWidget::focusOutEvent(event);
        if (m_armed) {
            auto cb = m_onCancel;
            disarm();
            if (cb)
                cb();
        }
    }

private:
    QLabel *m_label = nullptr;
    QString m_commandName;
    QKeySequence m_pending;
    bool m_armed = false;
    std::function<void(const QKeySequence &)> m_onCommit;
    std::function<void()> m_onCancel;
};

SettingsDialog::SettingsDialog(MainWindow &window, Dialogs *dialogs, QWidget *parent)
    : QDialog(parent ? parent : &window)
    , m_window(window)
    , m_dialogs(dialogs)
{
    setObjectName(QStringLiteral("settingsDialog"));
    setWindowTitle(tr("Settings"));
    setModal(false);
    resize(680, 480);

    auto *root = new QVBoxLayout(this);
    m_search = new QLineEdit(this);
    m_search->setObjectName(QStringLiteral("settingsSearch"));
    m_search->setPlaceholderText(tr("Search settings…"));
    m_search->setClearButtonEnabled(true);
    root->addWidget(m_search);

    m_nothingMatches = new QLabel(tr("Nothing matches."), this);
    m_nothingMatches->setObjectName(QStringLiteral("settingsNothingMatches"));
    m_nothingMatches->setVisible(false);
    root->addWidget(m_nothingMatches);

    auto *body = new QHBoxLayout;
    m_nav = new QListWidget(this);
    m_nav->setObjectName(QStringLiteral("settingsNav"));
    m_nav->setFixedWidth(140);
    m_nav->addItems({tr("Appearance"), tr("Files"), tr("Updates"), tr("Terminal"), tr("Shortcuts")});
    body->addWidget(m_nav);

    m_stack = new QStackedWidget(this);
    m_stack->setObjectName(QStringLiteral("settingsStack"));
    body->addWidget(m_stack, 1);
    root->addLayout(body, 1);

    auto *footer = new QHBoxLayout;
    auto *exportBtn = new QPushButton(tr("Export…"), this);
    exportBtn->setObjectName(QStringLiteral("settingsExportButton"));
    connect(exportBtn, &QPushButton::clicked, this, [this] { m_window.exportSettings(); });
    auto *importBtn = new QPushButton(tr("Import…"), this);
    importBtn->setObjectName(QStringLiteral("settingsImportButton"));
    connect(importBtn, &QPushButton::clicked, this, [this] { m_window.importSettings(); });
    footer->addWidget(exportBtn);
    footer->addWidget(importBtn);
    footer->addStretch(1);
    root->addLayout(footer);

    buildRows();
    rebuildPages();

    connect(m_nav, &QListWidget::currentRowChanged, this, [this](int row) {
        if (row >= 0 && row < m_stack->count()) {
            m_stack->setCurrentIndex(row);
            if (row == Shortcuts)
                rebuildShortcutsPage();
        }
    });
    connect(m_search, &QLineEdit::textChanged, this, &SettingsDialog::applyFilter);

    m_nav->setCurrentRow(Appearance);
}

void SettingsDialog::openAndRaise()
{
    const QString savedSearch = m_search->text();
    rebuildPages();
    if (!savedSearch.isEmpty()) {
        m_search->setText(savedSearch);
        applyFilter(savedSearch);
    }
    show();
    raise();
    activateWindow();
    m_search->setFocus(Qt::OtherFocusReason);
}

void SettingsDialog::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape) {
        if (m_captureStrip && m_captureStrip->isArmed()) {
            m_captureStrip->disarm();
            event->accept();
            return;
        }
        reject();
        event->accept();
        return;
    }
    QDialog::keyPressEvent(event);
}

QVector<const SettingsDialog::Row *> SettingsDialog::matches(const QVector<Row> &rows, const QString &typed)
{
    const QStringList tokens = typed.trimmed().split(QLatin1Char(' '), Qt::SkipEmptyParts);
    QVector<const Row *> out;
    for (const Row &r : rows) {
        if (tokens.isEmpty()) {
            out.append(&r);
            continue;
        }
        const QString haystack = (r.label + QLatin1Char(' ') + r.words.join(QLatin1Char(' '))).toLower();
        bool ok = true;
        for (const QString &tok : tokens) {
            if (!haystack.contains(tok.toLower())) {
                ok = false;
                break;
            }
        }
        if (ok)
            out.append(&r);
    }
    return out;
}

void SettingsDialog::buildRows()
{
    // @MX:ANCHOR: [SPEC-SETTINGS-001]
    // @MX:REASON: The one definition of "what the dialog holds": a setting appears here iff it has a row; a later SPEC registers by adding one Row, not by editing pages.
    m_rows = {
        {tr("Theme mode"),
         {QStringLiteral("theme"), QStringLiteral("dark"), QStringLiteral("light"), QStringLiteral("system"), QStringLiteral("appearance")},
         Appearance,
         [this]() -> QWidget * {
             auto *w = new QWidget;
             auto *l = new QHBoxLayout(w);
             l->setContentsMargins(0, 0, 0, 0);
             const Theme::Mode current = Settings::themeMode();
             auto *light = new QRadioButton(tr("Light"), w);
             auto *dark = new QRadioButton(tr("Dark"), w);
             auto *sys = new QRadioButton(tr("System"), w);
             light->setChecked(current == Theme::Mode::Light);
             dark->setChecked(current == Theme::Mode::Dark);
             sys->setChecked(current == Theme::Mode::System);
             auto applyMode = [this](Theme::Mode m) {
                 Settings::setThemeMode(m);
                 Theme::apply(m, Settings::scheme());
             };
             connect(light, &QRadioButton::toggled, w, [applyMode](bool on) {
                 if (on) applyMode(Theme::Mode::Light);
             });
             connect(dark, &QRadioButton::toggled, w, [applyMode](bool on) {
                 if (on) applyMode(Theme::Mode::Dark);
             });
             connect(sys, &QRadioButton::toggled, w, [applyMode](bool on) {
                 if (on) applyMode(Theme::Mode::System);
             });
             l->addWidget(light);
             l->addWidget(dark);
             l->addWidget(sys);
             l->addStretch();
             return w;
         }},
        {tr("Colour scheme"),
         {QStringLiteral("scheme"), QStringLiteral("colors"), QStringLiteral("colours"), QStringLiteral("palette"), QStringLiteral("monokai")},
         Appearance,
         []() -> QWidget * {
             auto *combo = new QComboBox;
             const QStringList names = {QStringLiteral("default"),
                                        QStringLiteral("dracula"),
                                        QStringLiteral("nord"),
                                        QStringLiteral("monokai"),
                                        QStringLiteral("solarized-dark"),
                                        QStringLiteral("solarized-light"),
                                        QStringLiteral("gruvbox-dark"),
                                        QStringLiteral("one-dark")};
             for (const QString &n : names)
                 combo->addItem(n, n);
             const int idx = combo->findData(Settings::scheme());
             if (idx >= 0)
                 combo->setCurrentIndex(idx);
             connect(combo, &QComboBox::currentIndexChanged, combo, [combo](int i) {
                 const QString s = combo->itemData(i).toString();
                 Settings::setScheme(s);
                 Theme::apply(Settings::themeMode(), s);
             });
             return combo;
         }},
        {tr("Text size"),
         {QStringLiteral("font"), QStringLiteral("zoom"), QStringLiteral("size"), QStringLiteral("scale")},
         Appearance,
         []() -> QWidget * {
             auto *w = new QWidget;
             auto *l = new QHBoxLayout(w);
             l->setContentsMargins(0, 0, 0, 0);
             auto *smaller = new QPushButton(QStringLiteral("-"), w);
             auto *val = new QLabel(QString::number(qRound(Settings::textScale() * 100)) + QStringLiteral("%"), w);
             auto *bigger = new QPushButton(QStringLiteral("+"), w);
             auto step = [val](double factor) {
                 const double next = std::clamp(Settings::textScale() * factor, 0.5, 3.0);
                 Settings::setTextScale(next);
                 Theme::applyTextScale(next);
                 val->setText(QString::number(qRound(next * 100)) + QStringLiteral("%"));
             };
             connect(smaller, &QPushButton::clicked, w, [step] { step(1.0 / 1.1); });
             connect(bigger, &QPushButton::clicked, w, [step] { step(1.1); });
             l->addWidget(smaller);
             l->addWidget(val);
             l->addWidget(bigger);
             l->addStretch();
             return w;
         }},
        {tr("Show hidden files"),
         {QStringLiteral("hidden"), QStringLiteral("dotfiles"), QStringLiteral("trash")},
         Files,
         [this]() -> QWidget * {
             auto *cb = new QCheckBox(tr("Show hidden files"));
             if (PaneWidget *p = m_window.activePane())
                 cb->setChecked(p->showsHidden());
             connect(cb, &QCheckBox::toggled, cb, [this](bool on) {
                 if (m_window.actions().hidden && m_window.actions().hidden->isChecked() != on)
                     m_window.actions().hidden->trigger();
             });
             return cb;
         }},
        {tr("Show folder sizes"),
         {QStringLiteral("folder"), QStringLiteral("sizes"), QStringLiteral("directory")},
         Files,
         [this]() -> QWidget * {
             auto *cb = new QCheckBox(tr("Show folder sizes"));
             if (m_window.actions().folderSizes)
                 cb->setChecked(m_window.actions().folderSizes->isChecked());
             connect(cb, &QCheckBox::toggled, cb, [this](bool on) {
                 if (m_window.actions().folderSizes && m_window.actions().folderSizes->isChecked() != on)
                     m_window.actions().folderSizes->trigger();
             });
             return cb;
         }},
        {tr("Show folder tree"),
         {QStringLiteral("tree"), QStringLiteral("sidebar"), QStringLiteral("folders")},
         Files,
         [this]() -> QWidget * {
             auto *cb = new QCheckBox(tr("Show folder tree"));
             cb->setChecked(Settings::folderTree());
             connect(cb, &QCheckBox::toggled, cb, [this](bool on) {
                 if (m_window.actions().folderTree && m_window.actions().folderTree->isChecked() != on)
                     m_window.actions().folderTree->trigger();
             });
             return cb;
         }},
        {tr("Check for updates at startup"),
         {QStringLiteral("updates"), QStringLiteral("startup"), QStringLiteral("check"), QStringLiteral("version")},
         Updates,
         [this]() -> QWidget * {
             auto *cb = new QCheckBox(tr("Check for updates at startup"));
             cb->setChecked(Settings::updatesAtStart());
             connect(cb, &QCheckBox::toggled, cb, [this](bool on) {
                 Settings::setUpdatesAtStart(on);
                 if (m_window.actions().hidden) {
                     // updater action syncs on menu show
                 }
             });
             return cb;
         }},
        {tr("Terminal app"),
         {QStringLiteral("terminal"), QStringLiteral("shell"), QStringLiteral("console")},
         Terminal,
         []() -> QWidget * {
             auto *combo = new QComboBox;
             const QList<Shell::TerminalChoice> choices = Shell::terminalChoices();
             for (const Shell::TerminalChoice &c : choices)
                 combo->addItem(c.name, c.id);
             const int idx = combo->findData(Settings::terminalApp());
             if (idx >= 0)
                 combo->setCurrentIndex(idx);
             connect(combo, &QComboBox::currentIndexChanged, combo, [combo](int i) {
                 Settings::setTerminalApp(combo->itemData(i).toString());
             });
             return combo;
         }},
    };
}

void SettingsDialog::rebuildPages()
{
    const int prevIndex = m_stack->currentIndex();
    while (m_stack->count() > 0) {
        QWidget *w = m_stack->widget(0);
        m_stack->removeWidget(w);
        w->deleteLater();
    }

    for (int p = Appearance; p <= Terminal; ++p) {
        auto *scroll = new QScrollArea(m_stack);
        scroll->setWidgetResizable(true);
        auto *container = new QWidget(scroll);
        auto *layout = new QVBoxLayout(container);
        for (const Row &r : m_rows) {
            if (r.page != p)
                continue;
            auto *rowWidget = new QWidget(container);
            rowWidget->setProperty("settingsRowLabel", r.label);
            auto *rowLayout = new QHBoxLayout(rowWidget);
            rowLayout->setContentsMargins(0, 4, 0, 4);
            auto *lbl = new QLabel(r.label, rowWidget);
            lbl->setMinimumWidth(180);
            rowLayout->addWidget(lbl);
            rowLayout->addWidget(r.make(), 1);
            layout->addWidget(rowWidget);
        }
        layout->addStretch();
        scroll->setWidget(container);
        m_stack->addWidget(scroll);
    }

    m_shortcutPage = new QWidget(m_stack);
    auto *scLayout = new QVBoxLayout(m_shortcutPage);
    m_captureStrip = new CaptureStrip(m_shortcutPage);
    scLayout->addWidget(m_captureStrip);

    auto *scScroll = new QScrollArea(m_shortcutPage);
    scScroll->setWidgetResizable(true);
    auto *scContainer = new QWidget(scScroll);
    m_shortcutRowsLayout = new QVBoxLayout(scContainer);
    scScroll->setWidget(scContainer);
    scLayout->addWidget(scScroll, 1);

    auto *bottomRow = new QHBoxLayout;
    bottomRow->addStretch();
    m_resetAllBtn = new QPushButton(tr("Reset all"), m_shortcutPage);
    m_resetAllBtn->setObjectName(QStringLiteral("resetAllShortcuts"));
    connect(m_resetAllBtn, &QPushButton::clicked, this, &SettingsDialog::resetAllShortcuts);
    bottomRow->addWidget(m_resetAllBtn);
    scLayout->addLayout(bottomRow);

    m_stack->addWidget(m_shortcutPage);
    rebuildShortcutsPage();

    if (prevIndex >= 0 && prevIndex < m_stack->count())
        m_stack->setCurrentIndex(prevIndex);
}

void SettingsDialog::applyFilter(const QString &text)
{
    const QVector<const Row *> matched = matches(m_rows, text);
    const bool empty = text.trimmed().isEmpty();
    m_nothingMatches->setVisible(!empty && matched.isEmpty());

    for (int p = Appearance; p <= Terminal; ++p) {
        auto *scroll = qobject_cast<QScrollArea *>(m_stack->widget(p));
        if (!scroll || !scroll->widget())
            continue;
        for (QObject *child : scroll->widget()->children()) {
            auto *rw = qobject_cast<QWidget *>(child);
            if (!rw)
                continue;
            const QString label = rw->property("settingsRowLabel").toString();
            if (label.isEmpty())
                continue;
            bool vis = empty;
            if (!vis) {
                for (const Row *r : matched) {
                    if (r->label == label) {
                        vis = true;
                        break;
                    }
                }
            }
            rw->setVisible(vis);
        }
    }

    if (!empty && !matched.isEmpty()) {
        const Page targetPage = matched.first()->page;
        if (m_stack->currentIndex() != targetPage) {
            m_nav->setCurrentRow(targetPage);
        }
    }
}

void SettingsDialog::rebuildShortcutsPage()
{
    if (!m_shortcutRowsLayout)
        return;
    while (QLayoutItem *item = m_shortcutRowsLayout->takeAt(0)) {
        if (QWidget *w = item->widget())
            w->deleteLater();
        delete item;
    }

    const QVector<CommandPalette::Command> cmds = m_window.gatherCommands();
    for (const CommandPalette::Command &cmd : cmds) {
        if (cmd.keys.isEmpty() || !cmd.action)
            continue;
        auto *row = new QWidget;
        row->setProperty("shortcutActionId", cmd.action->objectName());
        auto *hl = new QHBoxLayout(row);
        hl->setContentsMargins(0, 2, 0, 2);

        auto *nameLbl = new QLabel(cmd.text, row);
        nameLbl->setToolTip(cmd.action->toolTip());
        hl->addWidget(nameLbl, 1);

        auto *keyBtn = new QPushButton(cmd.keys, row);
        keyBtn->setObjectName(QStringLiteral("shortcutKey_") + cmd.action->objectName());
        QAction *act = cmd.action;
        connect(keyBtn, &QPushButton::clicked, this, [this, act, cmd] {
            m_capturingAction = act;
            m_captureStrip->arm(
                cmd.text,
                [this, act](const QKeySequence &seq) {
                    m_capturingAction = nullptr;
                    applyShortcutOverride(act, seq);
                },
                [this] { m_capturingAction = nullptr; });
        });
        hl->addWidget(keyBtn);

        auto *resetBtn = new QPushButton(tr("Reset"), row);
        resetBtn->setObjectName(QStringLiteral("shortcutReset_") + cmd.action->objectName());
        connect(resetBtn, &QPushButton::clicked, this, [this, act] { resetShortcut(act); });
        hl->addWidget(resetBtn);

        m_shortcutRowsLayout->addWidget(row);
    }
    m_shortcutRowsLayout->addStretch();
}

bool SettingsDialog::isFixedKey(const QKeySequence &seq, QString *reason) const
{
    if (seq.isEmpty()) {
        if (reason) *reason = tr("Empty shortcut.");
        return true;
    }
    const QKeyCombination comb = seq[0];
    const Qt::Key key = comb.key();
    const Qt::KeyboardModifiers mods = comb.keyboardModifiers();

    if (key == Qt::Key_Tab || key == Qt::Key_Backtab) {
        if (reason) *reason = tr("Tab and Shift+Tab switch panes.");
        return true;
    }
    if (mods == Qt::NoModifier) {
        switch (key) {
        case Qt::Key_Space:
        case Qt::Key_Insert:
        case Qt::Key_Return:
        case Qt::Key_Enter:
        case Qt::Key_Backspace:
        case Qt::Key_Escape:
        case Qt::Key_Left:
        case Qt::Key_Right:
        case Qt::Key_Up:
        case Qt::Key_Down:
        case Qt::Key_PageUp:
        case Qt::Key_PageDown:
        case Qt::Key_Home:
        case Qt::Key_End:
            if (reason) *reason = tr("This key is reserved by the file list.");
            return true;
        default:
            break;
        }
        if ((key >= Qt::Key_A && key <= Qt::Key_Z) || (key >= Qt::Key_0 && key <= Qt::Key_9)) {
            if (reason) *reason = tr("Bare letters and digits are used by quick search.");
            return true;
        }
    }
#ifdef Q_OS_MACOS
    if (seq == QKeySequence(QStringLiteral("Ctrl+H"))
        || seq == QKeySequence(QStringLiteral("Ctrl+Tab"))
        || seq == QKeySequence(QStringLiteral("Ctrl+Shift+Tab"))
        || seq == QKeySequence(QStringLiteral("Ctrl+Space"))) {
        if (reason) *reason = tr("This key is reserved by macOS.");
        return true;
    }
#endif
#ifdef Q_OS_WIN
    if (seq == QKeySequence(QStringLiteral("Alt+F4"))
        || seq == QKeySequence(QStringLiteral("Alt+Tab"))
        || seq == QKeySequence(QStringLiteral("Alt+Escape"))
        || seq == QKeySequence(Qt::Key_F10)) {
        if (reason) *reason = tr("This key is reserved by Windows.");
        return true;
    }
#endif
    return false;
}

void SettingsDialog::tellUser(const QString &title, const QString &body)
{
    if (m_dialogs)
        m_dialogs->tell(title, body);
    else
        QMessageBox::information(this, title, body);
}

bool SettingsDialog::applyShortcutOverride(QAction *action, const QKeySequence &seq)
{
    if (!action || seq.isEmpty())
        return false;

    if (action->shortcuts().size() == 1 && action->shortcuts().first() == seq)
        return true;

    QString fixedReason;
    if (isFixedKey(seq, &fixedReason)) {
        tellUser(tr("Cannot use shortcut"), fixedReason);
        return false;
    }

    // @MX:WARN: [SPEC-SETTINGS-001]
    // @MX:REASON: Qt's own behaviour on duplicate keys is ambiguous activation, not refusal; this check is the only thing keeping the map conflict-free, and it walks every shortcut of the window, menuless ones included — every new key must cross it.
    const auto entries = m_window.windowShortcuts();
    for (const auto &entry : entries) {
        if (entry.action == action)
            continue;
        for (const QKeySequence &existing : entry.shortcuts) {
            if (existing == seq) {
                tellUser(tr("Shortcut in use"),
                         tr("%1 is already used by %2.").arg(seq.toString(), entry.text));
                return false;
            }
        }
    }

    action->setShortcuts({seq});
    m_window.refreshKeyedSurfaces(action);
    Settings::setShortcutOverride(action->objectName(), seq);
    rebuildShortcutsPage();
    return true;
}

void SettingsDialog::resetShortcut(QAction *action)
{
    if (!action)
        return;
    const QString id = action->objectName();
    const QList<QKeySequence> born = m_window.bornShortcuts().value(id);
    action->setShortcuts(born);
    m_window.refreshKeyedSurfaces(action);
    Settings::setShortcutOverride(id, QKeySequence());
    rebuildShortcutsPage();
}

void SettingsDialog::resetAllShortcuts()
{
    const auto &born = m_window.bornShortcuts();
    for (auto it = born.cbegin(); it != born.cend(); ++it) {
        if (QAction *act = m_window.findChild<QAction *>(it.key())) {
            act->setShortcuts(it.value());
            m_window.refreshKeyedSurfaces(act);
        }
    }
    Settings::clearShortcutOverrides();
    rebuildShortcutsPage();
}
