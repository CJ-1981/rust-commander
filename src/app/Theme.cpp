#include "Theme.h"

#include "Icons.h"

#include <QApplication>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QPalette>
#include <QStyleFactory>
#include <QWidget>
#include <QStyleHints>

namespace {

struct Colors {
    QColor window;
    QColor base;
    QColor alternate;
    QColor text;
    QColor muted;
    QColor border;
    QColor accent;
    QColor hover;
    QColor pressed;
    QColor menu;
};

Colors colorsFor(bool dark)
{
    // Colors are given as text so that style sheets and palettes agree.
    if (dark) {
        return {
            QColor(0x1b1d21),  // window
            QColor(0x141619),  // base
            QColor(0x191b1f),  // alternate rows
            QColor(0xe5e7ea),  // text
            QColor(0x9aa1ab),  // muted text
            QColor(0x2c3037),  // borders
            QColor(0x3b82f6),  // accent
            QColor(255, 255, 255, 18),  // hover
            QColor(255, 255, 255, 31),  // pressed
            QColor(0x22252a),  // menus, tooltips
        };
    }
    return {
        QColor(0xf2f3f5),
        QColor(0xffffff),
        QColor(0xf5f6f8),
        QColor(0x1f2329),
        QColor(0x6b7280),
        QColor(0xd9dce1),
        QColor(0x2563eb),
        QColor(0, 0, 0, 16),
        QColor(0, 0, 0, 26),
        QColor(0xffffff),
    };
}

// The two sets the five syntax colors come in. Each one is checked to be
// readable on the base of every scheme it serves (contrast 4.5:1 or more).
Theme::SyntaxColors syntaxFor(bool dark)
{
    if (dark) {
        return {
            QColor(0xc678dd),  // keyword
            QColor(0x98c379),  // string
            QColor(0x9aa1ab),  // comment
            QColor(0xd19a66),  // number
            QColor(0x56b6c2),  // preprocessor
        };
    }
    return {
        QColor(0xa626a4),
        QColor(0x2f7d32),
        QColor(0x59626e),
        QColor(0x986801),
        QColor(0x0b7285),
    };
}

QPalette makePalette(const Colors &c)
{
    QPalette p;
    p.setColor(QPalette::Window, c.window);
    p.setColor(QPalette::WindowText, c.text);
    p.setColor(QPalette::Base, c.base);
    p.setColor(QPalette::AlternateBase, c.alternate);
    p.setColor(QPalette::ToolTipBase, c.menu);
    p.setColor(QPalette::ToolTipText, c.text);
    p.setColor(QPalette::Text, c.text);
    p.setColor(QPalette::Button, c.base);
    p.setColor(QPalette::ButtonText, c.text);
    p.setColor(QPalette::BrightText, Qt::white);
    p.setColor(QPalette::Light, c.alternate);
    p.setColor(QPalette::Midlight, c.window);
    p.setColor(QPalette::Mid, c.border);
    p.setColor(QPalette::Dark, c.muted);
    p.setColor(QPalette::Shadow, c.muted);
    p.setColor(QPalette::Highlight, c.accent);
    p.setColor(QPalette::HighlightedText, Qt::white);
    p.setColor(QPalette::Link, c.accent);
    p.setColor(QPalette::PlaceholderText, c.muted);
    for (auto role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText, QPalette::Highlight}) {
        p.setColor(QPalette::Disabled, role, c.border);
    }
    return p;
}

QString fillIn(const QString &spec, const Colors &c)
{
    QString s = spec;
    s.replace("@window@", c.window.name());
    s.replace("@base@", c.base.name());
    s.replace("@alternate@", c.alternate.name());
    s.replace("@text@", c.text.name());
    s.replace("@muted@", c.muted.name());
    s.replace("@border@", c.border.name());
    s.replace("@accent@", c.accent.name());
    s.replace("@hover@", c.hover.name(QColor::HexArgb));
    s.replace("@pressed@", c.pressed.name(QColor::HexArgb));
    s.replace("@menu@", c.menu.name());
    // A fainter selection for the pane that is not the active one.
    QColor dim = c.accent;
    dim.setAlpha(c.window.lightness() > 128 ? 60 : 84);
    s.replace("@dimSelection@", dim.name(QColor::HexArgb));
    return s;
}

// The stylesheet restyles the chrome around the content (toolbars, tab bars,
// table headers); text and selection colors come from the palette.
const char *kStyleSheet = R"(
QToolBar { border: none; padding: 4px 6px; spacing: 2px; background: transparent; }
QToolButton { border: 1px solid transparent; border-radius: 6px; padding: 5px; background: transparent; }
QToolButton:hover { background: @hover@; }
QToolButton:pressed, QToolButton:checked { background: @pressed@; }
QToolButton::menu-indicator { image: none; }
QToolBar#paneToolBar { padding: 2px 0; }
QToolBar#paneToolBar QToolButton { padding: 2px; }
QToolBar#paneToolBar::separator { width: 1px; background: @border@; margin: 4px; }
QToolButton#newTabButton { padding: 2px; }

QTabBar::tab { background: transparent; color: @muted@; padding: 5px 10px; margin-right: 2px;
               border: 1px solid transparent; border-bottom: none;
               border-top-left-radius: 6px; border-top-right-radius: 6px; }
QTabBar::tab:hover { background: @hover@; }
QTabBar::tab:selected { background: @base@; border-color: @border@; color: @text@; }
#paneMark { background: transparent; }
#paneMark[active="true"] { background: @accent@; }
QToolButton#tabClose { padding: 0; border-radius: 3px; color: @muted@; }

QTableView { background: @base@; alternate-background-color: @alternate@; border: none;
             gridline-color: transparent; selection-background-color: @dimSelection@;
             selection-color: @text@; outline: none; }
QTableView[active="true"] { selection-background-color: @accent@; selection-color: #ffffff; }
QTableView::item { padding: 0 6px; border: none; }
QHeaderView::section { background: @base@; color: @muted@; border: none;
                       border-bottom: 1px solid @border@; padding: 6px; }
QTableCornerButton::section { background: @base@; border: none; }

QSplitter::handle:horizontal { width: 7px; background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
        stop:0 @window@, stop:0.5 @border@, stop:0.64 @border@, stop:0.64 @window@); }
QSplitter::handle:horizontal:hover { background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
        stop:0 @window@, stop:0.4 @accent@, stop:0.6 @accent@, stop:0.6 @window@); }
QSplitter::handle:vertical { height: 7px; background: @border@; }

QLineEdit { border: 1px solid @border@; border-radius: 6px; padding: 4px 8px;
            background: @base@; selection-background-color: @accent@; selection-color: #ffffff; }
QLineEdit:focus { border-color: @accent@; }
QComboBox { border: 1px solid @border@; border-radius: 6px; padding: 4px 8px; background: @base@; }
QComboBox:focus { border-color: @accent@; }
QPlainTextEdit#licenseText { border: 1px solid @border@; border-radius: 6px; padding: 4px; background: @base@; }

QMenuBar { background: transparent; }
QMenuBar::item { padding: 4px 8px; border-radius: 4px; }
QMenuBar::item:selected { background: @hover@; }
QMenu { background: @menu@; border: 1px solid @border@; border-radius: 6px; padding: 4px; }
QMenu::item { padding: 5px 24px 5px 12px; border-radius: 4px; }
QMenu::item:selected { background: @accent@; color: #ffffff; }
QMenu::separator { height: 1px; background: @border@; margin: 4px 8px; }
QFrame#commandPalette { background: @menu@; border: 1px solid @border@; border-radius: 6px; }
QFrame#commandPalette QListWidget { background: transparent; border: none; outline: none; }
QFrame#commandPalette QListWidget::item { padding: 2px 4px; border-radius: 4px; }
QFrame#commandPalette QListWidget::item:selected { background: @accent@; color: #ffffff; }

#keyRow { border-top: 1px solid @border@; }
#keyRow QToolButton { padding: 4px 8px; color: @text@; }
#paneStatus { color: @muted@; border-top: 1px solid @border@; }
QStatusBar::item { border: none; }

QProgressBar { border: none; border-radius: 4px; background: @alternate@; height: 8px; }
QProgressBar::chunk { border-radius: 4px; background: @accent@; }

QToolTip { background: @menu@; color: @text@; border: 1px solid @border@; padding: 4px 6px; }
QCheckBox, QLabel, QRadioButton { background: transparent; }
QDialog { background: @window@; }
QScrollBar:vertical { background: transparent; width: 10px; margin: 2px; }
QScrollBar::handle:vertical { background: @border@; border-radius: 3px; min-height: 30px; }
QScrollBar::handle:vertical:hover { background: @muted@; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; }
QScrollBar:horizontal { background: transparent; height: 10px; margin: 2px; }
QScrollBar::handle:horizontal { background: @border@; border-radius: 3px; min-width: 30px; }
QScrollBar::handle:horizontal:hover { background: @muted@; }
QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }
QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal { background: transparent; }
)";

// The named schemes: the colors they draw with, and whether they are dark.
// "default" stands for the light and dark pair above, chosen by the mode.
struct NamedScheme {
    const char *name;
    bool dark;
    Colors colors;
};

Colors defaultColors(bool dark) { return colorsFor(dark); }

const NamedScheme kSchemes[] = {
    {"default", false, defaultColors(false)},
    {"default-dark", true, defaultColors(true)},
    {"solarized-light",
     false,
     {QColor(0xeee8d5), QColor(0xfdf6e3), QColor(0xeee8d5), QColor(0x657b83),
      QColor(0x93a1a1), QColor(0xd8d2bd), QColor(0x268bd2), QColor(0, 0, 0, 16),
      QColor(0, 0, 0, 26), QColor(0xf7f0e0)}},
    {"solarized-dark",
     true,
     {QColor(0x073642), QColor(0x002b36), QColor(0x0a3c48), QColor(0x839496),
      QColor(0x586e75), QColor(0x0e4653), QColor(0x268bd2), QColor(255, 255, 255, 14),
      QColor(255, 255, 255, 28), QColor(0x04303a)}},
    {"monokai",
     true,
     {QColor(0x1e1f1c), QColor(0x272822), QColor(0x2d2e28), QColor(0xf8f8f2),
      QColor(0x90918b), QColor(0x3b3a35), QColor(0xfd971f), QColor(255, 255, 255, 18),
      QColor(255, 255, 255, 31), QColor(0x1e1f1c)}},
    {"gruvbox-dark",
     true,
     {QColor(0x32302f), QColor(0x282828), QColor(0x2e2e2b), QColor(0xebdbb2),
      QColor(0xa89984), QColor(0x3c3836), QColor(0xfabd2f), QColor(255, 255, 255, 16),
      QColor(255, 255, 255, 28), QColor(0x242422)}},
    {"dracula",
     true,
     {QColor(0x21222c), QColor(0x282a36), QColor(0x2d2f3d), QColor(0xf8f8f2),
      QColor(0x6272a4), QColor(0x3b3d51), QColor(0xbd93f9), QColor(255, 255, 255, 16),
      QColor(255, 255, 255, 30), QColor(0x22242e)}},
    {"nord",
     true,
     {QColor(0x2e3440), QColor(0x292e39), QColor(0x313845), QColor(0xd8dee9),
      QColor(0x7b88a1), QColor(0x3b4252), QColor(0x88c0d0), QColor(255, 255, 255, 16),
      QColor(255, 255, 255, 30), QColor(0x272c37)}},
    {"one-dark",
     true,
     {QColor(0x21252b), QColor(0x282c34), QColor(0x2d323a), QColor(0xabb2bf),
      QColor(0x7f848e), QColor(0x3a3f4b), QColor(0x61afef), QColor(255, 255, 255, 16),
      QColor(255, 255, 255, 30), QColor(0x21252b)}},
};

QString g_scheme = "default";

bool schemeIsDark(const QString &scheme, bool fallbackDark)
{
    for (const NamedScheme &named : kSchemes) {
        if (scheme == named.name) {
            return named.dark;
        }
    }
    return fallbackDark;
}

Theme::Mode g_mode = Theme::Mode::System;
bool g_dark = false;
Colors g_colors = colorsFor(false);

}  // namespace

namespace Theme {

QString modeName(Mode mode)
{
    switch (mode) {
    case Mode::Light:
        return "light";
    case Mode::Dark:
        return "dark";
    default:
        return "system";
    }
}

Mode modeFromName(const QString &name, Mode fallback)
{
    if (name == "light") {
        return Mode::Light;
    }
    if (name == "dark") {
        return Mode::Dark;
    }
    if (name == "system") {
        return Mode::System;
    }
    return fallback;
}

bool systemIsDark()
{
    return QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark;
}

void apply(Mode mode)
{
    apply(mode, g_scheme);
}

QString scheme()
{
    return g_scheme;
}

void apply(Mode mode, const QString &scheme)
{
    g_mode = mode;
    g_scheme = scheme.isEmpty() ? QStringLiteral("default") : scheme;
    g_dark = schemeIsDark(g_scheme, mode == Mode::Dark || (mode == Mode::System && systemIsDark()));
    g_colors = colorsFor(g_dark);
    for (const NamedScheme &named : kSchemes) {
        if (g_scheme == named.name && !(named.name == QStringLiteral("default")
                                        || named.name == QStringLiteral("default-dark"))) {
            g_colors = named.colors;
            break;
        }
    }

    // Fusion takes the palette everywhere the same way, on every platform.
    if (auto *style = QStyleFactory::create("Fusion")) {
        QApplication::setStyle(style);
    }
    QApplication::setPalette(makePalette(g_colors));
    qApp->setStyleSheet(fillIn(QString::fromUtf8(kStyleSheet), g_colors));
    // The parts of the window the system draws, above all the title bar, keep
    // following the system appearance unless the app says which one it wants.
    // An explicit choice pins them to it; "like the system" hands them back.
    if (mode == Mode::System && g_scheme == QStringLiteral("default")) {
        QGuiApplication::styleHints()->unsetColorScheme();
    } else {
        QGuiApplication::styleHints()->setColorScheme(g_dark ? Qt::ColorScheme::Dark
                                                             : Qt::ColorScheme::Light);
    }
    // The icons have the theme's colors in their pixmaps, so they are drawn again.
    Icons::reload();
}

void applyTextScale(double factor)
{
    QFont app = QFontDatabase::systemFont(QFontDatabase::GeneralFont);
    app.setPointSizeF(qBound(6.0, app.pointSizeF() * factor, 48.0));
    QApplication::setFont(app);
    // The platform answers an application font with one of its own before
    // long, so the size is also said on every widget that exists — widgets
    // with fonts of their own (the monospaced views) keep those, and their
    // children inherit the scaled one.
    for (QWidget *widget : QApplication::allWidgets()) {
        widget->setFont(app);
    }
}

bool refreshSystem()
{
    if (g_mode != Mode::System || g_scheme != QStringLiteral("default")) {
        return false;
    }
    const bool dark = systemIsDark();
    if (dark == g_dark) {
        return false;
    }
    apply(Mode::System);
    return true;
}

QColor accent()
{
    return g_colors.accent;
}

QColor muted()
{
    return g_colors.muted;
}

QColor hover()
{
    return g_colors.hover;
}

// @MX:NOTE: [SPEC-VIEW-001] chosen by the scheme's darkness only; a window that
// is open keeps the set it was opened with (a theme change recolors nothing).
// Readable on every scheme's base is checked by the tests, not promised here.
SyntaxColors syntaxColors()
{
    return syntaxFor(g_dark);
}

}  // namespace Theme
