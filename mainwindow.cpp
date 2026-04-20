#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QFileDialog>
#include <QDir>
#include <QMessageBox>
#include <QPushButton>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    m_timer = new QTimer(this);
    m_workerThread = nullptr;
    m_worker = nullptr;
    m_filesProcessed = 0;
    m_totalFiles = 0;

    ui->progressBar->setValue(0);
    ui->stop->setEnabled(false);

    connect(m_timer, &QTimer::timeout, this, &MainWindow::onTimer);
}

MainWindow::~MainWindow()
{
    if (m_workerThread && m_workerThread->isRunning()) {
        m_workerThread->quit();
        m_workerThread->wait();
    }
    delete ui;
}

void MainWindow::on_browseInput_clicked()
{
    QString dir = QFileDialog::getExistingDirectory(this, "Select Input Directory");
    if (!dir.isEmpty()) {
        ui->inputDir->setText(dir);
        m_inputDir = dir;
    }
}

void MainWindow::on_browseOutput_clicked()
{
    QString dir = QFileDialog::getExistingDirectory(this, "Select Output Directory");
    if (!dir.isEmpty()) {
        ui->outputDir->setText(dir);
        m_outputDir = dir;
    }
}

void MainWindow::on_start_clicked()
{
    m_inputDir = ui->inputDir->text();
    m_outputDir = ui->outputDir->text();
    m_mask = ui->mask->text();

    if (m_inputDir.isEmpty() || m_outputDir.isEmpty()) {
        QMessageBox::warning(this, "Error", "Select input and output directories");
        return;
    }

    if (m_mask.isEmpty()) {
        QMessageBox::warning(this, "Error", "Enter file mask");
        return;
    }

    bool ok;
    m_xorValue = ui->xorValue->text().toULongLong(&ok, 16);
    if (!ok) {
        QMessageBox::warning(this, "Error", "Invalid XOR value (8 bytes hex)");
        return;
    }

    m_deleteInput = ui->deleteInput->isChecked();
    m_overwrite = ui->overwrite->isChecked();
    m_timerMode = ui->timerMode->isChecked();
    m_renameMode = ui->renameMode->isChecked();
    m_period = ui->period->value();

    m_filesProcessed = 0;

    if (m_timerMode) {
        m_timer->start(m_period * 1000);
    } else {
        onTimer();
    }

    ui->start->setEnabled(false);
    ui->stop->setEnabled(true);
}

void MainWindow::on_stop_clicked()
{
    m_timer->stop();

    if (m_workerThread && m_workerThread->isRunning()) {
        m_workerThread->quit();
        m_workerThread->wait();
    }

    ui->start->setEnabled(true);
    ui->stop->setEnabled(false);
    ui->status->setText("Stopped");
}

void MainWindow::onTimer()
{
    QDir dir(m_inputDir);
    QStringList filters;
    filters << m_mask;
    QStringList files = dir.entryList(filters, QDir::Files);

    if (files.isEmpty()) {
        ui->status->setText("No files found");
        return;
    }

    m_totalFiles = files.size();
    m_filesProcessed = 0;
    ui->progressBar->setValue(0);

    for (const QString &fileName : files) {
        QString fullPath = m_inputDir + "/" + fileName;

        if (m_workerThread && m_workerThread->isRunning()) {
            m_workerThread->quit();
            m_workerThread->wait();
        }

        m_workerThread = new QThread(this);
        m_worker = new FileWorker();
        m_worker->moveToThread(m_workerThread);

        connect(m_workerThread, &QThread::started, m_worker, [=]() {
            m_worker->processFile(fullPath, m_outputDir, m_xorValue, m_overwrite, m_renameMode, m_deleteInput, m_inputDir);
        });
        connect(m_worker, &FileWorker::progressChanged, this, &MainWindow::onProgress);
        connect(m_worker, &FileWorker::statusChanged, this, &MainWindow::onStatus);
        connect(m_worker, &FileWorker::fileFinished, this, &MainWindow::onFileFinished);
        connect(m_worker, &FileWorker::allFinished, this, &MainWindow::onAllFinished);
        connect(m_workerThread, &QThread::finished, m_worker, &QObject::deleteLater);
        connect(m_workerThread, &QThread::finished, m_workerThread, &QObject::deleteLater);

        m_workerThread->start();

        while (m_workerThread->isRunning()) {
            QCoreApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
            if (!m_workerThread->isRunning()) break;
        }
    }

    if (!m_timerMode) {
        ui->start->setEnabled(true);
        ui->stop->setEnabled(false);
        ui->status->setText("All files processed");
    }
}

void MainWindow::onProgress(qint64 current, qint64 total)
{
    ui->progressBar->setMaximum(total);
    ui->progressBar->setValue(current);
}

void MainWindow::onStatus(const QString &message)
{
    ui->status->setText(message);
}

void MainWindow::onFileFinished(const QString &fileName, bool success)
{
    Q_UNUSED(fileName);
    if (success) {
        m_filesProcessed++;
    }
    ui->status->setText(QString("Processed %1 of %2").arg(m_filesProcessed).arg(m_totalFiles));
}

void MainWindow::onAllFinished()
{
    ui->start->setEnabled(true);
    ui->stop->setEnabled(false);
    ui->status->setText("Done");
}
