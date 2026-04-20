#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTimer>
#include <QThread>
#include "fileworker.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void on_browseInput_clicked();
    void on_browseOutput_clicked();
    void on_start_clicked();
    void on_stop_clicked();
    void onTimer();
    void onProgress(qint64 current, qint64 total);
    void onStatus(const QString &message);
    void onFileFinished(const QString &fileName, bool success);
    void onAllFinished();

private:
    Ui::MainWindow *ui;
    QTimer *m_timer;
    QThread *m_workerThread;
    FileWorker *m_worker;
    QString m_inputDir;
    QString m_outputDir;
    QString m_mask;
    bool m_deleteInput;
    bool m_overwrite;
    bool m_renameMode;
    bool m_timerMode;
    quint64 m_xorValue;
    int m_period;
    int m_filesProcessed;
    int m_totalFiles;
};

#endif
