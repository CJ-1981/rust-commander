#pragma once

#include <QColor>
#include <QString>

class QPalette;

// The app's look: one flat design with a light and a dark theme.
namespace Theme {

enum class Mode {
    System,  // follow the operating system
    Light,
    Dark,
};

QString modeName(Mode mode);
Mode modeFromName(const QString &name, Mode fallback);

// Whether the operating system currently asks for a dark color scheme.
bool systemIsDark();

// Installs the style, palette and stylesheet for `mode` ("System" resolves to
// the operating system's current color scheme).
void apply(Mode mode);
// The named color scheme in use: "default", or one of the famous ones.
// An empty `scheme` means "default".
void apply(Mode mode, const QString &scheme);
QString scheme();
// Sizes the application's text by `factor` against the system's own size.
// 1.0 is as the system set it.
void applyTextScale(double factor);

// Re-apply after the system's color scheme changed. Returns true if something
// changed.
bool refreshSystem();

// The five colors code is painted with. One set per scheme darkness, the
// light one for light schemes and the dark one for dark schemes.
struct SyntaxColors {
    QColor keyword;
    QColor string;
    QColor comment;
    QColor number;
    QColor preprocessor;  // and metadata lines (Markdown headings and such)
};

// Colors of the current theme, for code that paints by hand.
QColor accent();
QColor muted();
// A faint wash for what the pointer is over, or was just clicked.
QColor hover();

SyntaxColors syntaxColors();

}  // namespace Theme
