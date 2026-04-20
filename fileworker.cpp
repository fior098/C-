#include "fileworker.h"
#include <QFile>
#include <QFileInfo>
#include <QDir>

FileWorker::FileWorker(QObject *parent)
    : QObject(parent)
    , m_cancelled(false)
{
}

void FileWorker::processFile(const QString &inPath,
                             const QString &outPath,
                             quint64 xorValue,
                             bool overwrite,
                             bool renameMode,
                             bool deleteInput,
                             const QString &inputDir)
{
    QFileInfo inInfo(inPath);
    QString fileName = inInfo.fileName();
    QString outFilePath = outPath + "/" + fileName;
    int counter = 0;

    emit statusChanged("Processing: " + fileName);

    xorFile(inPath, outFilePath, xorValue, overwrite, renameMode, counter);

    if (deleteInput) {
        QFile::remove(inPath);
        emit statusChanged("Deleted input: " + fileName);
    }

    emit fileFinished(fileName, true);
}

QString FileWorker::makeUniqueName(const QString &origPath, const QString &outputDir, int &counter)
{
    QFileInfo info(origPath);
    QString baseName = info.baseName();
    QString suffix = info.suffix();
    QString newName;

    do {
        newName = QString("%1_%2.%3").arg(baseName).arg(counter).arg(suffix);
        counter++;
    } while (QFile::exists(outputDir + "/" + newName));

    return newName;
}

void FileWorker::xorFile(const QString &in, const QString &out, quint64 xorValue, bool overwrite, bool renameMode, int &counter)
{
    QFile inFile(in);
    QFile outFile(out);

    if (!inFile.open(QIODevice::ReadOnly)) {
        emit statusChanged("Cannot open: " + in);
        return;
    }

    QString finalOutPath = out;

    if (outFile.exists()) {
        if (overwrite) {
            outFile.remove();
        } else if (renameMode) {
            QString dir = QFileInfo(out).absolutePath();
            QString newName = makeUniqueName(out, dir, counter);
            finalOutPath = dir + "/" + newName;
            outFile.setFileName(finalOutPath);
        } else {
            emit statusChanged("Skip exists: " + out);
            inFile.close();
            return;
        }
    }

    if (!outFile.open(QIODevice::WriteOnly)) {
        emit statusChanged("Cannot write: " + finalOutPath);
        inFile.close();
        return;
    }

    qint64 totalSize = inFile.size();
    qint64 processed = 0;
    const int bufferSize = 1024 * 1024;
    char buffer[bufferSize];

    while (processed < totalSize) {
        if (m_cancelled) {
            emit statusChanged("Cancelled");
            break;
        }

        qint64 toRead = qMin((qint64)bufferSize, totalSize - processed);
        qint64 bytesRead = inFile.read(buffer, toRead);

        if (bytesRead <= 0) break;

        for (qint64 i = 0; i < bytesRead; i++) {
            buffer[i] = buffer[i] ^ ((char*)(&xorValue))[i % 8];
        }

        outFile.write(buffer, bytesRead);
        processed += bytesRead;
        emit progressChanged(processed, totalSize);
    }

    inFile.close();
    outFile.close();
}
