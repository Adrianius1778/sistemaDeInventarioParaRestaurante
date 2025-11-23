#pragma once

#include <QDialog>

class QSqlRelationalTableModel;
class QTableView;
class QPushButton;

class ProductsDialog : public QDialog
{
    Q_OBJECT
public:
    explicit ProductsDialog(QWidget *parent = nullptr);

private slots:
    void addProduct();
    void removeSelected();
    void saveChanges();

private:
    QSqlRelationalTableModel *m_model;
    QTableView *m_view;
    QPushButton *m_addButton;
    QPushButton *m_removeButton;
    QPushButton *m_saveButton;
};
