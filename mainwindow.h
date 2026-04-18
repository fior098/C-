#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTimer>
#include <QFileSystemWatcher>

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
    void updateProgress(qint64 current, qint64 total);

private:
    Ui::MainWindow *ui;
    QTimer *t1;
    QTimer *t2;
    QString m1;
    QString m2;
    bool d1;
    bool d2;
    int c1;
    quint64 v1;
    bool r1;
    bool r2;
    int p1;

    void processFile(const QString &path);
    QString makeName(const QString &orig);
    void xorFile(const QString &in, const QString &out);
};

#endif