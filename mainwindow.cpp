#include "mainwindow.h"
#include "fileprocessor.h"
#include "maskfilter.h"
#include "ui_mainwindow.h"

#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QRegularExpressionValidator>
#include <QThread>
#include <QTimer>

namespace {

//! Одинаковые ли каталоги (с учётом симлинков). Пути могут не существовать.
bool sameDirectory(const QString& first, const QString& second)
{
    if (first.isEmpty() || second.isEmpty()) {
        return false;
    }
    const QString canonicalFirst = QFileInfo(first).canonicalFilePath();
    const QString canonicalSecond = QFileInfo(second).canonicalFilePath();
    return !canonicalFirst.isEmpty() && canonicalFirst == canonicalSecond;
}

} // namespace

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    // Ровно 16 шестнадцатеричных символов — 8 байт ключа.
    const QRegularExpression keyPattern(QStringLiteral("^[0-9A-Fa-f]{16}$"));
    ui->lineEdit_KeyHex->setValidator(new QRegularExpressionValidator(keyPattern, this));

    ui->radio_OneShot->setChecked(true);
    ui->spin_PollInterval->setEnabled(false);
    ui->radio_Overwrite->setChecked(true);

    scanTimer = new QTimer(this);
    scanTimer->setSingleShot(true); // следующий скан — только после обработки очереди
    connect(scanTimer, &QTimer::timeout, this, &MainWindow::onScanTimeout);

    ui->btn_Stop->setEnabled(false);
    ui->progressBar->setValue(0);

    updateStatus("Ожидаю запуска...");
}

MainWindow::~MainWindow()
{
    // Останавливаем рабочий поток, чтобы он не обращался к удалённым объектам.
    if (scanTimer) {
        scanTimer->stop();
    }
    if (currentWorker) {
        currentWorker->requestCancel();
    }
    if (currentThread) {
        currentThread->quit();
        if (!currentThread->wait(5000)) {
            qWarning("Рабочий поток не завершился за 5 секунд");
        }
    }
    delete ui;
}

void MainWindow::on_btn_BrowseSource_clicked()
{
    const QString dir = QFileDialog::getExistingDirectory(this, "Выберите папку с исходниками");
    if (!dir.isEmpty()) {
        ui->lineEdit_SourceFolder->setText(dir);
    }
}

void MainWindow::on_btn_BrowseOutput_clicked()
{
    const QString dir = QFileDialog::getExistingDirectory(this, "Выберите папку для результатов");
    if (!dir.isEmpty()) {
        ui->lineEdit_OutputFolder->setText(dir);
    }
}

void MainWindow::on_radio_Timer_toggled(bool checked)
{
    ui->spin_PollInterval->setEnabled(checked);
}

void MainWindow::on_btn_Start_clicked()
{
    loadSettingsFromUi();

    if (settings.sourceFolder.isEmpty() || settings.outputFolder.isEmpty()) {
        updateStatus("Ошибка: укажите исходную и выходную папки.");
        return;
    }
    if (!QFileInfo(settings.sourceFolder).isDir()) {
        updateStatus("Ошибка: исходная папка не найдена.");
        return;
    }
    if (settings.fileMask.isEmpty()) {
        updateStatus("Ошибка: укажите маску файлов.");
        return;
    }
    if (!settings.xorKeyValid) {
        updateStatus("Ошибка: ключ должен состоять из 16 hex-символов (8 байт).");
        return;
    }
    if (settings.useTimer && settings.pollIntervalSec <= 0) {
        updateStatus("Ошибка: интервал опроса должен быть больше нуля.");
        return;
    }

    const bool sameFolders = sameDirectory(settings.sourceFolder, settings.outputFolder);
    if (sameFolders && settings.useTimer) {
        updateStatus("Ошибка: в режиме таймера выходная папка должна отличаться от "
                     "исходной, иначе результаты попадут в следующий скан.");
        return;
    }
    if (sameFolders && settings.overwriteMode == Settings::Overwrite) {
        updateStatus("Ошибка: выходная папка совпадает с исходной, а выбран режим "
                     "«Перезаписать». Выберите другую папку или режим со счётчиком.");
        return;
    }

    m_running = true;
    m_stopRequested = false;

    alreadyProcessed.clear();
    pendingFiles.clear();
    currentFileIndex = 0;

    ui->btn_Start->setEnabled(false);
    ui->btn_Stop->setEnabled(true);

    if (settings.useTimer) {
        scanTimer->setInterval(settings.pollIntervalSec * 1000);
    }

    startScanAndProcess();
}

void MainWindow::on_btn_Stop_clicked()
{
    m_stopRequested = true;
    scanTimer->stop();

    if (currentWorker) {
        currentWorker->requestCancel();
    }

    ui->btn_Stop->setEnabled(false);

    if (!currentWorker) {
        // Рабочего потока нет (например, таймер ждал следующего скана).
        onQueueDrained();
        return;
    }

    updateStatus("Останавливаю...");
}

void MainWindow::startScanAndProcess()
{
    if (!m_running) {
        return;
    }
    if (currentWorker) {
        // Защита от повторного скана, пока идёт обработка.
        return;
    }
    if (m_stopRequested) {
        onQueueDrained();
        return;
    }

    scanTimer->stop();

    const QDir sourceDir(settings.sourceFolder);
    const QStringList names = sourceDir.entryList(splitFileMask(settings.fileMask),
                                                  QDir::Files | QDir::NoSymLinks);

    pendingFiles.clear();
    for (const QString& name : names) {
        const QString fullPath = sourceDir.absoluteFilePath(name);
        if (settings.useTimer && isAlreadyProcessed(fullPath)) {
            continue;
        }
        pendingFiles.append(fullPath);
    }

    currentFileIndex = 0;

    if (pendingFiles.isEmpty()) {
        onQueueDrained("Файлов для обработки не найдено.");
        return;
    }

    startNextFileInQueue();
}

void MainWindow::onScanTimeout()
{
    startScanAndProcess();
}

QString MainWindow::buildOutputPath(const QFileInfo& source) const
{
    const QDir outputDir(settings.outputFolder);
    const QString name = source.fileName();

    if (settings.overwriteMode == Settings::Overwrite) {
        return outputDir.absoluteFilePath(name);
    }

    const QString base = source.completeBaseName();
    const QString suffix = source.suffix();
    const QString tail = suffix.isEmpty() ? QString() : QStringLiteral(".") + suffix;

    QString candidate = name;
    for (int counter = 1; QFile::exists(outputDir.absoluteFilePath(candidate)); ++counter) {
        candidate = base + QStringLiteral("(") + QString::number(counter) + QStringLiteral(")") + tail;
    }
    return outputDir.absoluteFilePath(candidate);
}

bool MainWindow::isAlreadyProcessed(const QString& path) const
{
    const auto it = alreadyProcessed.constFind(path);
    if (it == alreadyProcessed.constEnd()) {
        return false;
    }

    const QFileInfo info(path);
    if (!info.exists()) {
        return false;
    }

    return it->first == info.lastModified().toMSecsSinceEpoch()
           && it->second == info.size();
}

void MainWindow::markProcessed(const QString& path)
{
    const QFileInfo info(path);
    alreadyProcessed.insert(path,
                            qMakePair(info.lastModified().toMSecsSinceEpoch(),
                                      info.size()));
}

void MainWindow::startNextFileInQueue()
{
    if (!m_running) {
        return;
    }
    if (m_stopRequested || currentFileIndex >= pendingFiles.size()) {
        onQueueDrained();
        return;
    }
    if (currentWorker) {
        return; // уже обрабатываем файл
    }

    const QString inputPath = pendingFiles.at(currentFileIndex);
    const QFileInfo sourceInfo(inputPath);
    const QString outputPath = buildOutputPath(sourceInfo);

    currentWorker = new FileProcessor(inputPath, outputPath,
                                      settings.xorKey, settings.deleteOriginal);
    currentThread = new QThread;

    currentWorker->moveToThread(currentThread);

    connect(currentThread, &QThread::started, currentWorker, &FileProcessor::process);
    connect(currentWorker, &FileProcessor::progressChanged,
            this, &MainWindow::onFileProgressChanged);
    connect(currentWorker, &FileProcessor::finished,
            this, &MainWindow::onFileFinished);
    connect(currentWorker, &FileProcessor::finished,
            currentThread, &QThread::quit);
    connect(currentThread, &QThread::finished,
            currentWorker, &QObject::deleteLater);
    connect(currentThread, &QThread::finished,
            currentThread, &QObject::deleteLater);

    updateStatus(QString("Старт обработки файла %1 (%2 из %3)...")
                     .arg(sourceInfo.fileName())
                     .arg(currentFileIndex + 1)
                     .arg(pendingFiles.size()));
    ui->progressBar->setValue(0);
    currentThread->start();
}

void MainWindow::onFileProgressChanged(qint64 bytesProcessed, qint64 totalBytes)
{
    if (totalBytes <= 0) {
        return;
    }

    const bool fileDone = bytesProcessed >= totalBytes;
    // Обновляем не чаще 10 раз в секунду, но финальное значение — всегда.
    if (!fileDone && m_progressThrottle.isValid() && m_progressThrottle.elapsed() < 100) {
        return;
    }
    m_progressThrottle.restart();

    const double fileFraction =
        static_cast<double>(bytesProcessed) / static_cast<double>(totalBytes);
    const int queueSize = qMax(1, static_cast<int>(pendingFiles.size()));
    const double queueFraction =
        (static_cast<double>(currentFileIndex) + fileFraction) / queueSize;

    ui->progressBar->setValue(
        qBound(0, static_cast<int>(queueFraction * 100.0), 100));

    const QString fileName =
        QFileInfo(pendingFiles.value(currentFileIndex)).fileName();
    updateStatus(QString("%1 (%2 из %3) — %4%")
                     .arg(fileName)
                     .arg(currentFileIndex + 1)
                     .arg(queueSize)
                     .arg(static_cast<int>(fileFraction * 100.0)));
}

void MainWindow::onFileFinished(const QString& inputPath,
                                const QString& outputPath,
                                bool success,
                                const QString& errorString)
{
    Q_UNUSED(outputPath)

    const QFileInfo sourceInfo(inputPath);
    if (success) {
        if (settings.useTimer) {
            markProcessed(inputPath);
        }
        updateStatus(QString("Файл %1 успешно обработан.").arg(sourceInfo.fileName()));
    } else {
        updateStatus(QString("Ошибка обработки %1: %2")
                         .arg(sourceInfo.fileName(), errorString));
    }

    currentWorker = nullptr;
    currentThread = nullptr;

    if (m_stopRequested) {
        onQueueDrained();
        return;
    }

    ++currentFileIndex;
    startNextFileInQueue();
}

void MainWindow::onQueueDrained(const QString& idleText)
{
    ui->progressBar->setValue(0);

    if (m_stopRequested) {
        finishRun("Остановлено по запросу пользователя.");
        return;
    }

    if (settings.useTimer) {
        // Сессия продолжается: ждём следующего скана.
        updateStatus(idleText.isEmpty()
                         ? QString("Все найденные файлы обработаны. "
                                   "Следующий запуск через %1 сек.")
                               .arg(settings.pollIntervalSec)
                         : idleText);
        scanTimer->start();
        return;
    }

    finishRun(idleText.isEmpty() ? QStringLiteral("Обработка завершена.")
                                 : idleText);
}

void MainWindow::finishRun(const QString& text)
{
    m_running = false;
    m_stopRequested = false;

    scanTimer->stop();
    ui->progressBar->setValue(0);
    updateStatus(text);
    ui->btn_Start->setEnabled(true);
    ui->btn_Stop->setEnabled(false);
}

void MainWindow::loadSettingsFromUi()
{
    settings.sourceFolder = ui->lineEdit_SourceFolder->text().trimmed();
    settings.fileMask = ui->lineEdit_FileMask->text().trimmed();
    settings.outputFolder = ui->lineEdit_OutputFolder->text().trimmed();
    settings.deleteOriginal = ui->check_DeleteOriginal->isChecked();

    settings.overwriteMode = ui->radio_Overwrite->isChecked()
                                 ? Settings::Overwrite
                                 : Settings::AddCounter;

    if (ui->radio_Timer->isChecked()) {
        settings.useTimer = true;
        settings.pollIntervalSec = ui->spin_PollInterval->value();
    } else {
        settings.useTimer = false;
        settings.pollIntervalSec = 0;
    }

    const QByteArray hex = ui->lineEdit_KeyHex->text().toLatin1();
    settings.xorKeyValid = xorcodec::parseHexKey(
        hex.constData(), static_cast<std::size_t>(hex.size()), settings.xorKey);
}

void MainWindow::updateStatus(const QString& text)
{
    ui->label_Status->setText(text);
}
