#include "Database.h"

#include <QtSql/QSqlError>
#include <QDebug>

namespace {
    const char *CONNECTION_NAME = "inventory_connection";
}

bool Database::init(const QString &dsnName,
                    const QString &user,
                    const QString &password)
{
    // Si ya existía una conexión con ese nombre, la eliminamos
    if (QSqlDatabase::contains(CONNECTION_NAME)) {
        QSqlDatabase::removeDatabase(CONNECTION_NAME);
    }

    // Usamos el driver ODBC de Qt (QODBC) y el DSN que creaste en ODBC
    QSqlDatabase db = QSqlDatabase::addDatabase("QODBC", CONNECTION_NAME);

    // Pasamos directamente el nombre del DSN definido en ODBC.
    // El propio DSN contiene ya la información de servidor, BD, etc.
    db.setDatabaseName(dsnName);
    db.setUserName(user);
    db.setPassword(password);

    if (!db.open()) {
        qCritical() << "Error abriendo la base de datos via ODBC:"
                    << db.lastError().text();
        return false;
    }

    qInfo() << "Conexion ODBC a MySQL establecida correctamente.";
    return true;
}

QSqlDatabase Database::connection()
{
    return QSqlDatabase::database(CONNECTION_NAME);
}