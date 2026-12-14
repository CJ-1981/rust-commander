#pragma once

#include <QString>
#include <QStringList>
#include <QWidget>

#include <functional>

class ClipboardHistory;
class Dialogs;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;

// Non-modal window listing the in-memory clipboard history (newest first),
// with plain substring search, per-item actions, and privacy switches.
class ClipboardHistoryWindow : public QWidget {
    Q_OBJECT
public:
    ClipboardHistoryWindow(ClipboardHistory *history, Dialogs &dialogs, QWidget *parent = nullptr);

    void setFolderSource(std::function<QString()> source);
    void setPasteFiles(std::function<void(const QStringList &)> paste);

signals:
    void folderMayHaveChanged();

private:
    void rebuild();
    void updateButtons();
    int selectedHistoryIndex() const;

    void copySelectedAgain();
    void pasteSelectedIntoPane();
    void saveSelectedAsFile();
    void deleteSelected();
    void clearAll();

    ClipboardHistory *m_history = nullptr;
    Dialogs &m_dialogs;
    std::function<QString()> m_folderSource;
    std::function<void(const QStringList &)> m_pasteFiles;

    QLineEdit *m_search = nullptr;
    QListWidget *m_list = nullptr;
    QLabel *m_status = nullptr;

    QPushButton *m_copyAgainBtn = nullptr;
    QPushButton *m_pasteIntoPaneBtn = nullptr;
    QPushButton *m_saveAsFileBtn = nullptr;
    QPushButton *m_deleteBtn = nullptr;
    QPushButton *m_clearAllBtn = nullptr;
    QPushButton *m_pauseBtn = nullptr;
    QPushButton *m_onlyThisAppBtn = nullptr;
};
