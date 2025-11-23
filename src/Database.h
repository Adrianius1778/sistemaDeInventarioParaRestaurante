#pragma once

#include <QtSql/QSqlDatabase>
#include <QString>

class Database {
public:
    static bool init(const QString &dsnName,
                     const QString &user,
                     const QString &password);

    static QSqlDatabase connection();
};
