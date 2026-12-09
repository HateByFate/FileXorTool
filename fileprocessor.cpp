#include "fileprocessor.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>

#include <cstdint>

namespace {

constexpr qint64 kChunkSize = 1024 * 1024; // 1 МиБ

//! Совпадают ли пути физически (с учётом симлинков и относительных путей).
//! Нужно, чтобы не затереть исходный файл выходным до чтения.
bool pointsToSameFile(const QString& inputPath, const QString& outputPath)
{
    const QFileInfo input(inputPath);
    if (!input.exists()) {
        return false;
    }

    const QString canonicalInput = input.canonicalFilePath();
    if (canonicalInput.isEmpty()) {
        return false;
    }

    const QFileInfo output(outputPath);
    QString candidate;
    if (output.exists()) {
        candidate = output.canonicalFilePath();
    } else {
        const QDir dir = output.absoluteDir();
        const QString canonicalDir = dir.canonicalPath();
        if (!canonicalDir.isEmpty()) {
            candidate = QDir::cleanPath(canonicalDir + QLatin1Char('/') + output.fileName());
        }
    }

    return !candidate.isEmpty() && candidate == canonicalInput;
}

} // namespace

FileProcessor::FileProcessor(const QString& inputPath,
                             const QString& outputPath,
                             const xorcodec::Key& xorKey,
                             bool deleteOriginal)
    : m_inputPath(inputPath)
    , m_outputPath(outputPath)
    , m_xorKey(xorKey)
    , m_deleteOriginal(deleteOriginal)
{
}

void FileProcessor::requestCancel()
{
    QMutexLocker locker(&m_mutex);
    m_cancelRequested = true;
}

bool FileProcessor::isCancelRequested()
{
    QMutexLocker locker(&m_mutex);
    return m_cancelRequested;
}

void FileProcessor::reportError(const QString& error)
{
    emit finished(m_inputPath, m_outputPath, false, error);
}

void FileProcessor::process()
{
    if (pointsToSameFile(m_inputPath, m_outputPath)) {
        reportError("Входной и выходной файлы совпадают. "
                    "Выберите другую папку результатов.");
        return;
    }

    QFile inFile(m_inputPath);
    if (!inFile.open(QIODevice::ReadOnly)) {
        reportError(QString("Не удалось открыть исходный файл: %1")
                        .arg(inFile.errorString()));
        return;
    }

    const QFileInfo outputInfo(m_outputPath);
    QDir outputDir = outputInfo.absoluteDir();
    if (!outputDir.exists() && !outputDir.mkpath(QStringLiteral("."))) {
        reportError(QString("Не удалось создать папку для результата: %1")
                        .arg(outputDir.absolutePath()));
        return;
    }

    QSaveFile outFile(m_outputPath);
    if (!outFile.open(QIODevice::WriteOnly)) {
        reportError(QString("Не удалось открыть выходной файл для записи: %1")
                        .arg(outFile.errorString()));
        return;
    }

    const qint64 totalBytes = inFile.size();
    qint64 bytesProcessed = 0;
    std::uint64_t streamOffset = 0;

    QByteArray buffer;
    buffer.resize(kChunkSize);

    while (true) {
        if (isCancelRequested()) {
            outFile.cancelWriting();
            reportError("Отменено пользователем.");
            return;
        }

        const qint64 read = inFile.read(buffer.data(), buffer.size());
        if (read < 0) {
            outFile.cancelWriting();
            reportError(QString("Ошибка чтения входного файла: %1")
                            .arg(inFile.errorString()));
            return;
        }
        if (read == 0) {
            break; // конец файла
        }

        xorcodec::applyXor(reinterpret_cast<unsigned char*>(buffer.data()),
                           static_cast<std::size_t>(read),
                           m_xorKey,
                           streamOffset);
        streamOffset += static_cast<std::uint64_t>(read);

        if (outFile.write(buffer.constData(), read) != read) {
            outFile.cancelWriting();
            reportError(QString("Ошибка записи в выходной файл: %1")
                            .arg(outFile.errorString()));
            return;
        }

        bytesProcessed += read;
        emit progressChanged(bytesProcessed, totalBytes);
    }

    // Закрываем вход до удаления: на Windows открытый файл не удаляется.
    inFile.close();

    if (!outFile.commit()) {
        reportError(QString("Не удалось сохранить результат: %1")
                        .arg(outFile.errorString()));
        return;
    }

    if (m_deleteOriginal && !QFile::remove(m_inputPath)) {
        reportError(QString("Файл обработан, но исходник удалить не удалось: %1")
                        .arg(m_inputPath));
        return;
    }

    emit finished(m_inputPath, m_outputPath, true, QString());
}
