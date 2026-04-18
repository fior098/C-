#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QFileDialog>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMessageBox>
#include <QProgressBar>
#include <QLabel>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    t1 = new QTimer(this);
    t2 = new QTimer(this);

    c1 = 0;
    p1 = 0;

    ui->progressBar->setValue(0);

    connect(t1, &QTimer::timeout, this, &MainWindow::onTimer);
    connect(t2, &QTimer::timeout, this, &MainWindow::onTimer);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::on_browseInput_clicked()
{
    QString a = QFileDialog::getExistingDirectory(this, "Select Input Directory");
    if(!a.isEmpty()){
        ui->inputDir->setText(a);
        m1 = a;
    }
}

void MainWindow::on_browseOutput_clicked()
{
    QString a = QFileDialog::getExistingDirectory(this, "Select Output Directory");
    if(!a.isEmpty()){
        ui->outputDir->setText(a);
        m2 = a;
    }
}

void MainWindow::on_start_clicked()
{
    m1 = ui->inputDir->text();
    m2 = ui->outputDir->text();

    if(m1.isEmpty() || m2.isEmpty()){
        QMessageBox::warning(this, "Error", "Select input and output directories");
        return;
    }

    QString a = ui->mask->text();
    if(a.isEmpty()){
        QMessageBox::warning(this, "Error", "Enter file mask");
        return;
    }

    bool ok;
    v1 = ui->xorValue->text().toULongLong(&ok, 16);
    if(!ok){
        QMessageBox::warning(this, "Error", "Invalid XOR value (8 bytes hex)");
        return;
    }

    d1 = ui->deleteInput->isChecked();
    d2 = ui->overwrite->isChecked();
    r1 = ui->timerMode->isChecked();
    r2 = ui->renameMode->isChecked();
    p1 = ui->period->value();

    if(r1){
        t1->start(p1 * 1000);
    } else {
        onTimer();
    }

    ui->start->setEnabled(false);
    ui->stop->setEnabled(true);
}

void MainWindow::on_stop_clicked()
{
    t1->stop();
    t2->stop();
    ui->start->setEnabled(true);
    ui->stop->setEnabled(false);
    ui->status->setText("Stopped");
}

void MainWindow::onTimer()
{
    QString a = ui->mask->text();
    QDir b(m1);
    QStringList c;
    c << a;
    QStringList d = b.entryList(c, QDir::Files);

    for(const QString &e : d){
        QString f = m1 + "/" + e;
        processFile(f);
    }
}

void MainWindow::processFile(const QString &path)
{
    QFileInfo a(path);
    QString b = a.fileName();
    QString c = makeName(b);
    QString d = m2 + "/" + c;

    xorFile(path, d);

    if(d1){
        QFile::remove(path);
    }

    ui->status->setText("Processed: " + b);
}

QString MainWindow::makeName(const QString &orig)
{
    if(d2){
        return orig;
    }

    if(r2){
        QFileInfo a(m2 + "/" + orig);
        if(!a.exists()){
            return orig;
        }

        QString b = a.baseName();
        QString c = a.suffix();
        QString d;
        int e = c1;
        do{
            d = QString("%1_%2.%3").arg(b).arg(e).arg(c);
            e++;
        } while(QFile::exists(m2 + "/" + d));
        c1 = e;
        return d;
    }

    return orig;
}

void MainWindow::xorFile(const QString &in, const QString &out)
{
    QFile a(in);
    QFile b(out);

    if(!a.open(QIODevice::ReadOnly)){
        ui->status->setText("Cannot open: " + in);
        return;
    }

    if(b.exists() && !d2){
        if(!r2){
            ui->status->setText("Skip exists: " + out);
            a.close();
            return;
        }
    }

    if(!b.open(QIODevice::WriteOnly)){
        ui->status->setText("Cannot write: " + out);
        a.close();
        return;
    }

    qint64 f = a.size();
    qint64 g = 0;
    const int h = 1024 * 1024;
    char i[h];
    quint64 j = v1;

    ui->progressBar->setMaximum(f);
    ui->progressBar->setValue(0);

    while(g < f){
        qint64 k = qMin((qint64)h, f - g);
        qint64 l = a.read(i, k);
        if(l <= 0) break;

        for(qint64 m = 0; m < l; m++){
            i[m] = i[m] ^ ((char*)(&j))[m % 8];
        }

        b.write(i, l);
        g += l;
        ui->progressBar->setValue(g);
        QCoreApplication::processEvents();
    }

    a.close();
    b.close();
    ui->progressBar->setValue(f);
}

void MainWindow::updateProgress(qint64 current, qint64 total)
{
    ui->progressBar->setMaximum(total);
    ui->progressBar->setValue(current);
}