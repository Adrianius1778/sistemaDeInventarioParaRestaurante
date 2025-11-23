#include <QApplication>
#include <QMessageBox>
#include <QStyleFactory>
#include <QPalette>
#include <QFont>
#include <QColor>

#include "Database.h"
#include "LoginWindow.h"
#include "MainWindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QApplication::setStyle(QStyleFactory::create("Fusion"));

    QPalette palette = app.palette();
    palette.setColor(QPalette::Window, QColor(37, 37, 38));
    palette.setColor(QPalette::WindowText, QColor(220, 220, 220));
    palette.setColor(QPalette::Base, QColor(30, 30, 30));
    palette.setColor(QPalette::AlternateBase, QColor(45, 45, 48));
    palette.setColor(QPalette::ToolTipBase, QColor(255, 255, 220));
    palette.setColor(QPalette::ToolTipText, QColor(0, 0, 0));
    palette.setColor(QPalette::Text, QColor(220, 220, 220));
    palette.setColor(QPalette::Button, QColor(45, 45, 48));
    palette.setColor(QPalette::ButtonText, QColor(220, 220, 220));
    palette.setColor(QPalette::Highlight, QColor(0, 120, 215));
    palette.setColor(QPalette::HighlightedText, QColor(255, 255, 255));
    app.setPalette(palette);

    QFont defaultFont = app.font();
    defaultFont.setFamily("Segoe UI");
    defaultFont.setPointSize(9);
    app.setFont(defaultFont);

    const QString dsnName  = "inventory_eoq_dsn"; // Nombre del DSN ODBC que creaste
    const QString user     = "root";              // Según configuración del DSN
    const QString password = "";                  // Según configuración del DSN

    if (!Database::init(dsnName, user, password)) {
        QMessageBox::critical(nullptr, "Error de BD",
                              "No se pudo conectar a la base de datos MySQL (ODBC).\n"
                              "Verifique que MySQL (XAMPP) esté iniciado, que el DSN ODBC exista "
                              "y que los parámetros sean correctos.");
        return 1;
    }

    LoginWindow loginDialog;
    if (loginDialog.exec() == QDialog::Accepted) {
        MainWindow mainWindow(loginDialog.userId(), loginDialog.roleName());
        mainWindow.show();
        return app.exec();
    }

    return 0;
}