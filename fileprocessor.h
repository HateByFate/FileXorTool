#ifndef FILEPROCESSOR_H
#define FILEPROCESSOR_H

#include <QObject>
#include <QMutex>
#include <QString>

#include "xorcodec.h"

/*! Обрабатывает один файл в отдельном потоке: читает блоками по 1 МиБ,
 *  применяет XOR и пишет результат.
 *
 *  Запись идёт через QSaveFile, то есть во временный файл с последующей
 *  атомарной подменой. Поэтому при ошибке или отмене недописанный результат
 *  не остаётся на диске, а существующий файл не портится до успешного
 *  завершения.
 */
class FileProcessor : public QObject
{
    Q_OBJECT

public:
    FileProcessor(const QString& inputPath,
                  const QString& outputPath,
                  const xorcodec::Key& xorKey,
                  bool deleteOriginal);

    //! Запуск обработки. Вызывается в рабочем потоке.
    void process();

    //! Потокобезопасный запрос отмены: обработка остановится на границе блока.
    void requestCancel();

signals:
    void progressChanged(qint64 bytesProcessed, qint64 totalBytes);
    void finished(const QString& inputPath,
                  const QString& outputPath,
                  bool success,
                  const QString& errorString);

private:
    QString m_inputPath;
    QString m_outputPath;
    xorcodec::Key m_xorKey;
    bool m_deleteOriginal;

    QMutex m_mutex;
    bool m_cancelRequested = false;

    bool isCancelRequested();
    void reportError(const QString& error);
};

#endif // FILEPROCESSOR_H
