#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "fileprocessor.h"

#include <QFileDialog>
#include <QDir>
#include <QFileInfo>
#include <QThread>
#include <QRegularExpressionValidator>
#include <QTimer>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    // Установим валидатор для HEX-ключа (ровно 16 шестнадцатеричных символов)
    // Вместо QRegExpValidator используем QRegularExpressionValidator
    QRegularExpression rx("^[0-9A-Fa-f]{16}$");
    ui->lineEdit_KeyHex->setValidator(new QRegularExpressionValidator(rx, this));

    // По умолчанию «Разовый запуск», поэтому блокируем поле интервала
    ui->radio_OneShot->setChecked(true);
    ui->spin_PollInterval->setEnabled(false);

    // По умолчанию «Перезаписать»
    ui->radio_Overwrite->setChecked(true);

    // Таймер для периодического сканирования (пока не запущен)
    scanTimer = new QTimer(this);
    connect(scanTimer, &QTimer::timeout, this, &MainWindow::onScanTimeout);

    // Изначально кнопка «Остановить» неактивна
    ui->btn_Stop->setEnabled(false);

    updateStatus("Ожидаю запуска...");
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::on_btn_BrowseSource_clicked()
{
    QString dir = QFileDialog::getExistingDirectory(this, "Выберите папку с исходниками");
    if (!dir.isEmpty()) {
        ui->lineEdit_SourceFolder->setText(dir);
    }
}

void MainWindow::on_btn_BrowseOutput_clicked()
{
    QString dir = QFileDialog::getExistingDirectory(this, "Выберите папку для результатов");
    if (!dir.isEmpty()) {
        ui->lineEdit_OutputFolder->setText(dir);
    }
}

void MainWindow::on_radio_Timer_toggled(bool checked)
{
    // Если включён таймерный режим, активируем поле интервала
    ui->spin_PollInterval->setEnabled(checked);
}

void MainWindow::on_btn_Start_clicked()
{
    // Считываем настройки с UI
    loadSettingsFromUi();

    // Проверяем валидность
    if (settings.sourceFolder.isEmpty() || settings.outputFolder.isEmpty()) {
        updateStatus("Ошибка: укажите исходную и выходную папки.");
        return;
    }
    if (settings.fileMask.isEmpty()) {
        updateStatus("Ошибка: укажите маску файлов.");
        return;
    }
    if (settings.xorKey.size() != 8) {
        updateStatus("Ошибка: ключ должен состоять из 16 hex-символов (8 байт).");
        return;
    }

    // Блокируем Start, активируем Stop
    ui->btn_Start->setEnabled(false);
    ui->btn_Stop->setEnabled(true);

    alreadyProcessed.clear();
    pendingFiles.clear();
    currentFileIndex = 0;

    if (settings.useTimer) {
        // Запускаем таймер
        scanTimer->start(settings.pollIntervalSec * 1000);
        updateStatus(QString("Таймер запущен. Следующий запуск через %1 сек.")
                         .arg(settings.pollIntervalSec));
    } else {
        // Разовый запуск
        startScanAndProcess();
    }
}

void MainWindow::on_btn_Stop_clicked()
{
    // Остановим таймер, если он активен
    if (settings.useTimer && scanTimer->isActive()) {
        scanTimer->stop();
    }
    // Пометим текущую обработку как отменённую
    if (currentWorker) {
        currentWorker->requestCancel();
    }
    ui->btn_Start->setEnabled(true);
    ui->btn_Stop->setEnabled(false);
    updateStatus("Остановлено по запросу пользователя.");
}

void MainWindow::loadSettingsFromUi()
{
    settings.sourceFolder   = ui->lineEdit_SourceFolder->text();
    settings.fileMask       = ui->lineEdit_FileMask->text();
    settings.outputFolder   = ui->lineEdit_OutputFolder->text();
    settings.deleteOriginal = ui->check_DeleteOriginal->isChecked();

    // Режим перезаписи
    if (ui->radio_Overwrite->isChecked()) {
        settings.overwriteMode = Settings::Overwrite;
    } else {
        settings.overwriteMode = Settings::AddCounter;
    }

    // Режим работы: разовый или таймер
    if (ui->radio_Timer->isChecked()) {
        settings.useTimer       = true;
        settings.pollIntervalSec = ui->spin_PollInterval->value();
    } else {
        settings.useTimer = false;
        settings.pollIntervalSec = 0;
    }

    // Разбор HEX-строки в QByteArray (8 байт)
    QString hexString = ui->lineEdit_KeyHex->text();
    QByteArray keyBytes;
    keyBytes.reserve(8);
    for (int i = 0; i < 16; i += 2) {
        bool ok = false;
        QByteArray byteHex = hexString.mid(i, 2).toUtf8();
        char byteValue = static_cast<char>(byteHex.toInt(&ok, 16));
        if (!ok) {
            keyBytes.clear();
            break;
        }
        keyBytes.append(byteValue);
    }
    settings.xorKey = keyBytes;
}

void MainWindow::startScanAndProcess()
{
    // Сканируем каталог по маске
    QDir dir(settings.sourceFolder);
    QStringList filters;
    filters << settings.fileMask;
    QStringList names = dir.entryList(filters, QDir::Files | QDir::NoSymLinks);

    pendingFiles.clear();
    for (const QString& fname : names) {
        QString fullPath = dir.absoluteFilePath(fname);
        if (settings.useTimer) {
            if (!alreadyProcessed.contains(fullPath)) {
                pendingFiles.append(fullPath);
            }
        } else {
            pendingFiles.append(fullPath);
        }
    }

    if (pendingFiles.isEmpty()) {
        updateStatus("Файлов для обработки не найдено.");
        ui->btn_Start->setEnabled(true);
        ui->btn_Stop->setEnabled(false);
        return;
    }

    currentFileIndex = 0;
    startNextFileInQueue();
}

void MainWindow::onScanTimeout()
{
    updateStatus(QString("Таймер: сканирование папки %1 …").arg(settings.sourceFolder));
    startScanAndProcess();
}

void MainWindow::startNextFileInQueue()
{
    if (currentFileIndex >= pendingFiles.size()) {
        // Все файлы очереди обработаны
        if (settings.useTimer) {
            updateStatus(QString("Все найденные файлы обработаны. Ждём следующий запуск через %1 сек.")
                             .arg(settings.pollIntervalSec));
            ui->progressBar->setValue(0);
            ui->btn_Start->setEnabled(false);
            ui->btn_Stop->setEnabled(true);
        } else {
            updateStatus("Обработка завершена (разовый запуск).");
            ui->progressBar->setValue(0);
            ui->btn_Start->setEnabled(true);
            ui->btn_Stop->setEnabled(false);
        }
        return;
    }

    QString inputPath = pendingFiles[currentFileIndex];
    QFileInfo fi(inputPath);
    QString baseName = fi.completeBaseName();
    QString suffix   = fi.suffix();

    // Формируем имя выходного файла
    QString candidate = settings.outputFolder + "/" + fi.fileName();
    if (settings.overwriteMode == Settings::AddCounter) {
        int counter = 1;
        while (QFile::exists(candidate)) {
            candidate = settings.outputFolder + "/" +
                        baseName + "(" + QString::number(counter) + ")." + suffix;
            ++counter;
        }
    }
    QString outputPath = candidate;

    // Создаём FileProcessor и QThread
    currentWorker = new FileProcessor(inputPath, outputPath,
                                      settings.xorKey,
                                      static_cast<int>(settings.overwriteMode),
                                      settings.deleteOriginal);
    currentThread = new QThread;

    currentWorker->moveToThread(currentThread);
    connect(currentThread, &QThread::started, currentWorker, &FileProcessor::process);
    connect(currentWorker, &FileProcessor::progressChanged,
            this, &MainWindow::onFileProgressChanged);
    connect(currentWorker, &FileProcessor::finished,
            this, &MainWindow::onFileFinished);
    connect(currentWorker, &FileProcessor::finished,
            currentThread, &QThread::quit);
    connect(currentWorker, &FileProcessor::finished,
            currentWorker, &FileProcessor::deleteLater);
    connect(currentThread, &QThread::finished,
            currentThread, &QThread::deleteLater);

    updateStatus(QString("Старт обработки файла %1 (%2 из %3)…")
                     .arg(fi.fileName())
                     .arg(currentFileIndex + 1)
                     .arg(pendingFiles.size()));
    currentThread->start();
}

void MainWindow::onFileProgressChanged(qint64 bytesProcessed, qint64 totalBytes)
{
    if (totalBytes > 0) {
        int percent = static_cast<int>((bytesProcessed * 100) / totalBytes);
        ui->progressBar->setValue(percent);
        ui->label_Status->setText(
            QString("Обработка %1/%2 МБ (%3%)")
                .arg(bytesProcessed / (1024*1024))
                .arg(totalBytes / (1024*1024))
                .arg(percent)
            );
    }
}

void MainWindow::onFileFinished(const QString& inputPath, const QString& outputPath,
                                bool success, const QString& errorString)
{
    QFileInfo fi(inputPath);
    if (success) {
        if (settings.useTimer) {
            alreadyProcessed.insert(inputPath);
        }
        updateStatus(QString("Файл %1 успешно обработан.").arg(fi.fileName()));
    } else {
        updateStatus(QString("Ошибка обработки %1: %2")
                         .arg(fi.fileName())
                         .arg(errorString));
        // Если ошибка, не добавляем в alreadyProcessed, чтобы попытаться заново позже
    }

    currentWorker = nullptr;
    currentThread = nullptr;

    ++currentFileIndex;
    startNextFileInQueue();
}

void MainWindow::updateStatus(const QString& text)
{
    ui->label_Status->setText(text);
}
