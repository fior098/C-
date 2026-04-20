#ifndef FILEWORKER_H
#define FILEWORKER_H

#include <QObject>
#include <QString>

class FileWorker : public QObject
{
    Q_OBJECT

public:
    explicit FileWorker(QObject *parent = nullptr);

public slots:
    void processFile(const QString &inPath,
                     const QString &outPath,
                     quint64 xorValue,
                     bool overwrite,
                     bool renameMode,
                     bool deleteInput,
                     const QString &inputDir);

signals:
    void progressChanged(qint64 current, qint64 total);
    void statusChanged(const QString &message);
    void fileFinished(const QString &fileName, bool success);
    void allFinished();

private:
    QString makeUniqueName(const QString &origPath, const QString &outputDir, int &counter);
    void xorFile(const QString &in, const QString &out, quint64 xorValue, bool overwrite, bool renameMode, int &counter);
    volatile bool m_cancelled;
};

#endif
