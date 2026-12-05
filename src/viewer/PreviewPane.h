#pragma once

#include <QImage>
#include <QPointer>
#include <QString>
#include <QTimer>
#include <QWidget>

class Highlighter;
class QLabel;
class QPlainTextEdit;
class QResizeEvent;
class QStackedWidget;

// Live, read-only preview of a single file or folder:
// - Images: decoded off the GUI thread via Thumbnails::render and scaled to fit.
// - Text: bounded 64 KiB prefix with syntax highlighting and truncation notice.
// - Directories / binary / empty: concise status/metadata summary.
class PreviewPane : public QWidget {
    Q_OBJECT
public:
    enum Page {
        StatusPage = 0,
        ImagePage = 1,
        TextPage = 2,
    };

    static constexpr qint64 kMaxPreviewBytes = 64 * 1024;
    static constexpr int kDebounceMs = 50;

    explicit PreviewPane(QWidget *parent = nullptr);
    ~PreviewPane() override;

    void setPath(const QString &path);
    QString path() const { return m_path; }

    Page currentPage() const;
    QLabel *statusLabel() const { return m_statusLabel; }
    QLabel *imageLabel() const { return m_imageLabel; }
    QLabel *truncationLabel() const { return m_truncationLabel; }
    QPlainTextEdit *textEdit() const { return m_textEdit; }
    bool isTruncated() const { return m_truncated; }

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    void loadPreview();
    void updateScaledPixmap();

    QString m_path;
    quint64 m_requestId = 0;
    QTimer m_debounceTimer;
    bool m_truncated = false;
    QImage m_currentImage;

    QStackedWidget *m_stack = nullptr;
    QLabel *m_statusLabel = nullptr;
    QLabel *m_imageLabel = nullptr;
    QPlainTextEdit *m_textEdit = nullptr;
    QLabel *m_truncationLabel = nullptr;
    Highlighter *m_highlighter = nullptr;
};
