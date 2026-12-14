#pragma once

#include <QWidget>

class Dialogs;
class HexModel;
class QLabel;
class QPushButton;
class QTableView;

// Standalone read-only hex viewer window, sibling of ViewerWindow and ImageViewerWindow.
class HexWindow : public QWidget {
    Q_OBJECT

public:
    static constexpr int kMaxCopyRows = 4096;

    static HexWindow *open(const QString &path, Dialogs &dialogs, QWidget *parent = nullptr);
    explicit HexWindow(const QString &path, Dialogs &dialogs, QWidget *parent = nullptr);

    QString filePath() const { return m_path; }
    QTableView *table() const { return m_table; }
    HexModel *model() const { return m_model; }

    // @MX:NOTE: [AUTO] Restates ViewerWindow::looksBinary's 8 KiB zero-byte rule (ViewerWindow.cpp:34-37) because ViewerWindow::looksBinary is private.
    static bool looksText(const QString &path);

protected:
    void keyPressEvent(QKeyEvent *event) override;

private slots:
    void copySelection();
    void switchToText();

private:
    QString m_path;
    Dialogs &m_dialogs;
    QWidget *m_parentWindow = nullptr;
    HexModel *m_model = nullptr;
    QTableView *m_table = nullptr;
    QPushButton *m_textButton = nullptr;
    QPushButton *m_hexButton = nullptr;
    QPushButton *m_openWithButton = nullptr;
    QLabel *m_noteLabel = nullptr;
    QLabel *m_fallbackLabel = nullptr;
};
