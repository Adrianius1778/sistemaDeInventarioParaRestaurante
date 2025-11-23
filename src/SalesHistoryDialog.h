#pragma once

#include <QDialog>

class QSqlRelationalTableModel;
class QTableView;
class QPushButton;

class SalesHistoryDialog : public QDialog
{
    Q_OBJECT
public:
    explicit SalesHistoryDialog(QWidget *parent = nullptr);

private slots:
    void addSale();
    void removeSelected();
    void saveChanges();

private:
    QSqlRelationalTableModel *m_model;
    QTableView *m_view;
    QPushButton *m_addButton;
    QPushButton *m_removeButton;
    QPushButton *m_saveButton;
};
