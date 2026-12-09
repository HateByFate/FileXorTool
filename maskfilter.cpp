#include "maskfilter.h"

QStringList splitFileMask(const QString& mask)
{
    QStringList filters;
    for (const QString& part : mask.split(QLatin1Char(';'))) {
        const QString trimmed = part.trimmed();
        if (!trimmed.isEmpty()) {
            filters << trimmed;
        }
    }
    return filters;
}
