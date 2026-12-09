#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QElapsedTimer>
#include <QHash>
#include <QMainWindow>
#include <QPair>
#include <QStringList>
#include <QTimer>

#include "xorcodec.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class QFileInfo;
class QThread;
class FileProcessor;

struct Settings
{
    QString sourceFolder;
    QString fileMask;
    QString outputFolder;
    enum OverwriteMode { Overwrite, AddCounter };
    OverwriteMode overwriteMode = Overwrite;
    bool deleteOriginal = false;
    bool useTimer = false;
    int pollIntervalSec = 0;
    xorcodec::Key xorKey{};
    bool xorKeyValid = false;
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

private slots:
    void on_btn_BrowseSource_clicked();
    void on_btn_BrowseOutput_clicked();
    void on_radio_Timer_toggled(bool checked);
    void on_btn_Start_clicked();
    void on_btn_Stop_clicked();

    void onFileProgressChanged(qint64 bytesProcessed, qint64 totalBytes);
    void onFileFinished(const QString& inputPath,
                        const QString& outputPath,
                        bool success,
                        const QString& errorString);
    void onScanTimeout();

private:
    Ui::MainWindow* ui;
    Settings settings;
    QTimer* scanTimer = nullptr;

    // Очередь обработки
    QStringList pendingFiles;
    int currentFileIndex = 0;

    // Только в режиме таймера: путь -> (время изменения, размер) на момент
    // успешной обработки. Файл с тем же именем и новым содержимым обработается
    // снова.
    QHash<QString, QPair<qint64, qint64>> alreadyProcessed;

    class FileProcessor* currentWorker = nullptr;
    QThread* currentThread = nullptr;

    bool m_running = false;       // сессия запущена (Start нажат, Stop ещё нет)
    bool m_stopRequested = false; // Stop нажат, ждём завершения текущего файла

    QElapsedTimer m_progressThrottle;

    void startScanAndProcess();
    void startNextFileInQueue();
    void onQueueDrained(const QString& idleText = QString());
    void finishRun(const QString& text);
    QString buildOutputPath(const QFileInfo& source) const;

    bool isAlreadyProcessed(const QString& path) const;
    void markProcessed(const QString& path);

    void loadSettingsFromUi();
    void updateStatus(const QString& text);
};

#endif // MAINWINDOW_H
