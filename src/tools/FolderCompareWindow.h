#pragma once

#include "FolderCompare.h"

#include <QDialog>
#include <QFutureWatcher>

#include <atomic>
#include <memory>

class QCheckBox;
class QLabel;
class QLineEdit;
class QProgressBar;
class QPushButton;
class QTableView;

class Dialogs;

class FolderCompareWindow final : public QDialog
{
    Q_OBJECT
public:
    explicit FolderCompareWindow(const QString &leftFolder, const QString &rightFolder,
                                 Dialogs &dialogs, QWidget *parent = nullptr);
    ~FolderCompareWindow() override;

    static FolderCompareWindow *open(const QString &leftFolder, const QString &rightFolder,
                                     Dialogs &dialogs, QWidget *parent = nullptr);

    QLineEdit *leftField() const { return m_leftField; }
    QLineEdit *rightField() const { return m_rightField; }
    QCheckBox *contentCheckBox() const { return m_contentCheck; }
    QPushButton *compareButton() const { return m_compareBtn; }
    QPushButton *stopButton() const { return m_stopBtn; }
    QPushButton *markButton() const { return m_markBtn; }
    QTableView *table() const { return m_table; }
    QLabel *statusLabel() const { return m_status; }
    bool isComparing() const { return m_comparing; }

public slots:
    void startCompare();
    void stopCompare();
    void markInPanes();

signals:
    void applyRequested(const QStringList &leftPaths, const QStringList &rightPaths);
    void compareFinished();

private:
    void browseLeft();
    void browseRight();
    void showProgress(const FolderCompare::Progress &progress);
    void finishCompare(const FolderCompare::Result &result);
    void updateButtons();

    class Model;

    Dialogs &m_dialogs;
    QLineEdit *m_leftField = nullptr;
    QLineEdit *m_rightField = nullptr;
    QCheckBox *m_contentCheck = nullptr;
    QPushButton *m_compareBtn = nullptr;
    QPushButton *m_stopBtn = nullptr;
    QPushButton *m_markBtn = nullptr;
    QProgressBar *m_progress = nullptr;
    QTableView *m_table = nullptr;
    QLabel *m_status = nullptr;
    Model *m_model = nullptr;

    FolderCompare::Result m_lastResult;
    bool m_hasResult = false;
    bool m_comparing = false;
    std::shared_ptr<std::atomic<bool>> m_stopFlag;
    QFutureWatcher<FolderCompare::Result> *m_watcher = nullptr;
};
