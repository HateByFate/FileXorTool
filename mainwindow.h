#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTimer>


QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE


struct Settings {
    QString sourceFolder;
    QString fileMask;
    QString outputFolder;
    enum OverwriteMode { Overwrite, AddCounter } overwriteMode;
    bool deleteOriginal;
    bool useTimer;
    int pollIntervalSec;
    QByteArray xorKey; // 8 байт
};


class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void on_btn_BrowseSource_clicked();
    void on_btn_BrowseOutput_clicked();
    void on_radio_Timer_toggled(bool checked);
    void on_btn_Start_clicked();
    void on_btn_Stop_clicked();

    // слот для обработки прогресса одного файла
    void onFileProgressChanged(qint64 bytesProcessed, qint64 totalBytes);
    // слот — файл закончился
    void onFileFinished(const QString& inputPath, const QString& outputPath, bool success, const QString& errorString);

    // слот «тик» таймера
    void onScanTimeout();

private:
    Ui::MainWindow *ui;
    Settings settings;
    QTimer* scanTimer = nullptr;
    // Для очереди обработки:
    QStringList pendingFiles;    // список полных путей, которые ещё не обработаны
    int currentFileIndex = 0;    // индекс текущего файла в pendingFiles
    // Хранить указатель на текущий активный обработчик (или nullptr, если свободно)
    class FileProcessor* currentWorker = nullptr;
    class QThread* currentThread = nullptr;
    QSet<QString> alreadyProcessed; // только в режиме таймера

    void startScanAndProcess();      // общий метод, вызывается и для разова, и таймера
    void startNextFileInQueue();     // начало обработки очередного файла
    void loadSettingsFromUi();       // перенос значений из ui → settings
    void updateStatus(const QString& text); // обновляет ui->label_Status
};
#endif // MAINWINDOW_H
