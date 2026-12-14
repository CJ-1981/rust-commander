#include "NumberedTextEdit.h"

#include "app/Theme.h"

#include <QPainter>
#include <QPaintEvent>
#include <QResizeEvent>
#include <QTextBlock>
#include <QWidget>

#include <algorithm>

class NumberedTextEdit::LineNumberArea : public QWidget {
public:
    explicit LineNumberArea(NumberedTextEdit *editor)
        : QWidget(editor)
        , m_editor(editor)
    {
        setObjectName(QStringLiteral("lineNumberArea"));
    }

    QSize sizeHint() const override
    {
        return QSize(m_editor->lineNumberAreaWidth(), 0);
    }

protected:
    void paintEvent(QPaintEvent *event) override
    {
        m_editor->lineNumberAreaPaintEvent(event);
    }

private:
    NumberedTextEdit *m_editor;
};

NumberedTextEdit::NumberedTextEdit(QWidget *parent)
    : QPlainTextEdit(parent)
    , m_area(new LineNumberArea(this))
{
    connect(this, &QPlainTextEdit::blockCountChanged,
            this, &NumberedTextEdit::updateLineNumberAreaWidth);
    connect(this, &QPlainTextEdit::updateRequest,
            this, &NumberedTextEdit::updateLineNumberArea);
    connect(this, &QPlainTextEdit::cursorPositionChanged,
            this, [this] {
                if (m_numbersVisible) {
                    m_area->update();
                }
            });

    updateLineNumberAreaWidth(0);
}

int NumberedTextEdit::lineNumberAreaWidth() const
{
    if (!m_numbersVisible) {
        return 0;
    }
    int digits = 1;
    int max = std::max(1, blockCount());
    while (max >= 10) {
        max /= 10;
        ++digits;
    }
    constexpr int kPadding = 12;
    return kPadding + fontMetrics().horizontalAdvance(QLatin1Char('9')) * digits;
}

void NumberedTextEdit::setNumbersVisible(bool on)
{
    m_numbersVisible = on;
    m_area->setVisible(on);
    updateLineNumberAreaWidth(0);
}

QColor NumberedTextEdit::numberColorForLine(int blockNumber) const
{
    return blockNumber == textCursor().blockNumber() ? Theme::accent() : Theme::muted();
}

void NumberedTextEdit::updateLineNumberAreaWidth(int /*newBlockCount*/)
{
    setViewportMargins(lineNumberAreaWidth(), 0, 0, 0);
}

void NumberedTextEdit::updateLineNumberArea(const QRect &rect, int dy)
{
    if (!m_numbersVisible) {
        return;
    }
    if (dy != 0) {
        m_area->scroll(0, dy);
    } else {
        m_area->update(0, rect.y(), m_area->width(), rect.height());
    }
    if (rect.contains(viewport()->rect())) {
        updateLineNumberAreaWidth(0);
    }
}

void NumberedTextEdit::resizeEvent(QResizeEvent *event)
{
    QPlainTextEdit::resizeEvent(event);
    const QRect cr = contentsRect();
    m_area->setGeometry(QRect(cr.left(), cr.top(), lineNumberAreaWidth(), cr.height()));
}

// @MX:NOTE: [SPEC-EDIT-001] the margin is painting only: no digit is in the
// document, and lineNumberAreaWidth() is the one place the width is computed.
void NumberedTextEdit::lineNumberAreaPaintEvent(QPaintEvent *event)
{
    if (!m_numbersVisible) {
        return;
    }
    QPainter painter(m_area);
    painter.fillRect(event->rect(), palette().color(QPalette::Base));

    QTextBlock block = firstVisibleBlock();
    int blockNumber = block.blockNumber();
    int top = qRound(blockBoundingGeometry(block).translated(contentOffset()).top());
    int bottom = top + qRound(blockBoundingRect(block).height());

    while (block.isValid() && top <= event->rect().bottom()) {
        if (block.isVisible() && bottom >= event->rect().top()) {
            const QString number = QString::number(blockNumber + 1);
            painter.setPen(numberColorForLine(blockNumber));
            painter.drawText(0, top, m_area->width() - 6, fontMetrics().height(),
                             Qt::AlignRight | Qt::AlignVCenter, number);
        }
        block = block.next();
        top = bottom;
        bottom = top + qRound(blockBoundingRect(block).height());
        ++blockNumber;
    }
}
