#include "fileprocessor.h"

#include <QFile>
#include <QFileInfo>
#include <QDir>

FileProcessor::FileProcessor(const QString& inputPath,
                             const QString& outputPath,
                             const QByteArray& xorKey,
                             int overwriteMode,
                             bool deleteOrig)
    : m_inputPath(inputPath),
    m_outputPath(outputPath),
    m_xorKey(xorKey),
    m_overwriteMode(overwriteMode),
    m_deleteOrig(deleteOrig)
{
}

void FileProcessor::requestCancel()
{
    QMutexLocker locker(&m_mutex);
    m_cancelRequested = true;
}

void FileProcessor::reportError(const QString& err)
{
    emit finished(m_inputPath, m_outputPath, false, err);
}

void FileProcessor::process()
{
    // Открываем входной файл
    QFile inFile(m_inputPath);
    if (!inFile.open(QIODevice::ReadOnly)) {
        reportError(QString("Не удалось открыть исходный файл: %1").arg(inFile.errorString()));
        return;
    }

    // Убедимся, что папка для вывода существует (создадим, если нет)
    QFileInfo outFi(m_outputPath);
    QDir outDir = outFi.absoluteDir();
    if (!outDir.exists()) {
        if (!outDir.mkpath(outDir.absolutePath())) {
            reportError("Не удалось создать папку для результата.");
            return;
        }
    }

    // Открываем выходной файл на запись
    QFile outFile(m_outputPath);
    if (!outFile.open(QIODevice::WriteOnly)) {
        reportError(QString("Не удалось открыть выходной файл для записи: %1").arg(outFile.errorString()));
        return;
    }

    qint64 totalBytes = inFile.size();
    qint64 bytesProcessed = 0;
    const qint64 CHUNK_SIZE = 1024 * 1024; // читаем по 1 МБ
    QByteArray buffer;
    buffer.resize(CHUNK_SIZE);

    while (bytesProcessed < totalBytes) {
        { // Проверка флага отмены
            QMutexLocker locker(&m_mutex);
            if (m_cancelRequested) {
                inFile.close();
                outFile.close();
                outFile.remove(); // удаляем неполный результат
                reportError("Отменено пользователем.");
                return;
            }
        }

        qint64 toRead = qMin(CHUNK_SIZE, totalBytes - bytesProcessed);
        qint64 actuallyRead = inFile.read(buffer.data(), toRead);
        if (actuallyRead <= 0) {
            reportError(QString("Ошибка чтения входного файла: %1").arg(inFile.errorString()));
            inFile.close();
            outFile.close();
            return;
        }

        // Применяем XOR к каждому байту
        for (qint64 i = 0; i < actuallyRead; ++i) {
            buffer[i] = buffer[i] ^ m_xorKey.at(i % 8);
        }

        // Пишем зашифрованную порцию в выходной файл
        qint64 written = outFile.write(buffer.constData(), actuallyRead);
        if (written != actuallyRead) {
            reportError(QString("Ошибка записи в выходной файл: %1").arg(outFile.errorString()));
            inFile.close();
            outFile.close();
            return;
        }

        bytesProcessed += actuallyRead;
        emit progressChanged(bytesProcessed, totalBytes);
    }

    inFile.close();
    outFile.close();

    // Удаляем исходный файл, если нужно
    if (m_deleteOrig) {
        QFile::remove(m_inputPath);
    }

    emit finished(m_inputPath, m_outputPath, true, "");
}
