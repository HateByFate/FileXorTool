#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>

#include <cstdio>

#include "fileprocessor.h"
#include "maskfilter.h"
#include "xorcodec.h"

namespace {

int g_failed = 0;

void check(bool ok, const char* what)
{
    if (!ok) {
        ++g_failed;
        std::fprintf(stderr, "FAIL: %s\n", what);
    }
}

bool writeFile(const QString& path, const QByteArray& data)
{
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly)) return false;
    return f.write(data) == data.size();
}

QByteArray readFile(const QString& path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return QByteArray();
    return f.readAll();
}

struct Result {
    bool success = false;
    QString error;
    bool called = false;
};

Result run(const QString& in, const QString& out, const xorcodec::Key& key, bool del)
{
    Result r;
    FileProcessor proc(in, out, key, del);
    QObject::connect(&proc, &FileProcessor::finished,
                     [&r](const QString&, const QString&, bool ok, const QString& err) {
                         r.called = true;
                         r.success = ok;
                         r.error = err;
                     });
    proc.process();
    return r;
}

} // namespace

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);

    xorcodec::Key key{};
    if (!xorcodec::parseHexKey("00112233aabbccdd", 16, key)) {
        std::fprintf(stderr, "ключ не разобрался\n");
        return 1;
    }

    QTemporaryDir dir;
    check(dir.isValid(), "временная папка");

    // 1. Обычная обработка + обратимость.
    {
        const QString in = dir.filePath("a.bin");
        const QString out = dir.filePath("out/a.bin");
        const char sample[] = "hello world, 0123456789, binary\0\xff";
        const QByteArray data(sample, sizeof(sample) - 1);
        check(writeFile(in, data), "запись входа");

        const Result r = run(in, out, key, false);
        check(r.called && r.success, "обработка успешна");
        check(QFile::exists(out), "выходной файл создан");
        check(readFile(in) == data, "исходник не изменён");

        QByteArray roundtrip = readFile(out);
        xorcodec::applyXor(reinterpret_cast<unsigned char*>(roundtrip.data()),
                           static_cast<std::size_t>(roundtrip.size()), key, 0);
        check(roundtrip == data, "обратное преобразование вернуло исходник");
    }

    // 2. Файл в себя — отказ, данные целы.
    {
        const QString in = dir.filePath("b.bin");
        const QByteArray data = "same-path-check";
        check(writeFile(in, data), "запись входа 2");

        const Result r = run(in, in, key, false);
        check(r.called && !r.success, "обработка файла в себя отклонена");
        check(readFile(in) == data, "файл не затёрт");
    }

    // 3. Перезапись существующего результата.
    {
        const QString in = dir.filePath("c.bin");
        const QString out = dir.filePath("c.out.bin");
        check(writeFile(in, "abcdefgh"), "запись входа 3");
        check(writeFile(out, "STALE-STALE-STALE"), "запись старого выхода");

        const Result r = run(in, out, key, false);
        check(r.called && r.success, "перезапись успешна");

        QByteArray expected = QByteArrayLiteral("abcdefgh");
        xorcodec::applyXor(reinterpret_cast<unsigned char*>(expected.data()),
                           static_cast<std::size_t>(expected.size()), key, 0);
        check(readFile(out) == expected, "содержимое перезаписи корректно");
    }

    // 4. Удаление исходника после успеха.
    {
        const QString in = dir.filePath("d.bin");
        const QString out = dir.filePath("d.out.bin");
        check(writeFile(in, "delete-me"), "запись входа 4");

        const Result r = run(in, out, key, true);
        check(r.called && r.success, "обработка с удалением успешна");
        check(!QFile::exists(in), "исходник удалён");
        check(QFile::exists(out), "результат на месте");
    }

    // 5. Отмена до старта: недописанного файла нет.
    {
        const QString in = dir.filePath("e.bin");
        const QString out = dir.filePath("e.out.bin");
        check(writeFile(in, QByteArray(5 * 1024 * 1024, 'x')), "запись входа 5");

        FileProcessor proc(in, out, key, false);
        Result r;
        QObject::connect(&proc, &FileProcessor::finished,
                         [&r](const QString&, const QString&, bool ok, const QString& err) {
                             r.called = true;
                             r.success = ok;
                             r.error = err;
                         });
        proc.requestCancel();
        proc.process();
        check(r.called && !r.success, "отмена даёт ошибку");
        check(!QFile::exists(out), "после отмены выходного файла нет");
        bool leftovers = false;
        for (const QString& name : QDir(dir.path()).entryList(QDir::Files | QDir::Hidden)) {
            if (name.contains("e.out.bin")) {
                leftovers = true;
                std::fprintf(stderr, "  остался: %s\n", qPrintable(name));
            }
        }
        check(!leftovers, "после отмены не осталось временных файлов");
    }

    // 6. Разбор масок: строка с ';' должна давать список шаблонов,
    //    иначе entryList ищет один несуществующий glob.
    {
        const QStringList filters = splitFileMask("*.txt; report.bin ;;");
        check(filters.size() == 2, "маска разбирается на два шаблона");
        check(filters.value(0) == QLatin1String("*.txt"), "первый шаблон");
        check(filters.value(1) == QLatin1String("report.bin"), "второй шаблон, пробелы срезаны");

        const QString sub = dir.filePath("mask");
        check(QDir().mkpath(sub), "подпапка для масок");
        check(writeFile(sub + QLatin1String("/a.txt"), "1"), "файл a.txt");
        check(writeFile(sub + QLatin1String("/b.bin"), "1"), "файл b.bin");
        check(writeFile(sub + QLatin1String("/c.md"), "1"), "файл c.md");

        const QStringList found =
            QDir(sub).entryList(splitFileMask("*.txt;*.bin"), QDir::Files);
        check(found.size() == 2, "entryList находит файлы по двум маскам");
    }

    if (g_failed == 0) {
        std::printf("OK: интеграционные проверки FileProcessor пройдены\n");
        return 0;
    }
    std::fprintf(stderr, "ПРОВАЛЕНО: %d\n", g_failed);
    return 1;
}
