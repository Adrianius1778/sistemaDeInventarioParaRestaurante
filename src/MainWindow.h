#pragma once

#include <QMainWindow>
#include <QString>

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(int userId, const QString &roleName, QWidget *parent = nullptr);
 
private slots:
    void openProducts();
    void openSalesHistory();
    void openPolicies();

private:
    int m_userId;
    QString m_roleName;

    void setupUi();
};
