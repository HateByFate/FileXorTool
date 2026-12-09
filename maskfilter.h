#ifndef MASKFILTER_H
#define MASKFILTER_H

#include <QString>
#include <QStringList>

/*! Разбирает строку масок в список glob-шаблонов.
 *
 *  QDir::entryList() не понимает строку с ';': она считается одним шаблоном,
 *  поэтому разбиение нужно делать явно. Пустые элементы и пробелы по краям
 *  отбрасываются.
 *
 *  \code
 *  splitFileMask("*.txt; report.bin;")  // {"*.txt", "report.bin"}
 *  \endcode
 */
QStringList splitFileMask(const QString& mask);

#endif // MASKFILTER_H
