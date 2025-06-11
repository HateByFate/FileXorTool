#ifndef FILEPROCESSOR_H
#define FILEPROCESSOR_H

#include <QObject>
#include <QString>
#include <QByteArray>
#include <QMutex>

class FileProcessor : public QObject {
    Q_OBJECT
public:
    FileProcessor(const QString& inputPath,
                  const QString& outputPath,
                  const QByteArray& xorKey,
                  int overwriteMode, // 0 = Overwrite, 1 = AddCounter
                  bool deleteOrig);

    void process();             // запуск обработки (вызывается в отдельном потоке)
    void requestCancel();       // отметить флаг отмены

signals:
    void progressChanged(qint64 bytesProcessed, qint64 totalBytes);
    void finished(const QString& inputPath,
                  const QString& outputPath,
                  bool success,
                  const QString& errorString);

private:
    QString m_inputPath;
    QString m_outputPath;
    QByteArray m_xorKey; // ровно 8 байт
    int     m_overwriteMode;
    bool    m_deleteOrig;

    QMutex  m_mutex;
    bool    m_cancelRequested = false;

    void reportError(const QString& err);
};

#endif // FILEPROCESSOR_H
