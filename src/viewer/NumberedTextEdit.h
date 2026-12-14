#pragma once

#include <QColor>
#include <QPlainTextEdit>

class QPaintEvent;
class QResizeEvent;
class QWidget;

// A plain-text edit with a line-number margin painted on the left of its viewport.
class NumberedTextEdit : public QPlainTextEdit {
public:
    explicit NumberedTextEdit(QWidget *parent = nullptr);

    int lineNumberAreaWidth() const;
    void setNumbersVisible(bool on);
    QColor numberColorForLine(int blockNumber) const;

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    class LineNumberArea;

    void updateLineNumberAreaWidth(int newBlockCount);
    void updateLineNumberArea(const QRect &rect, int dy);
    void lineNumberAreaPaintEvent(QPaintEvent *event);

    LineNumberArea *m_area = nullptr;
    bool m_numbersVisible = true;
};
