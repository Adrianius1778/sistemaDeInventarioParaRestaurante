#pragma once

#include <QDialog>

class QSqlRelationalTableModel;
class QTableView;
class QPushButton;
class QSpinBox;

class PoliciesDialog : public QDialog
{
    Q_OBJECT
public:
    explicit PoliciesDialog(QWidget *parent = nullptr);

private slots:
    void recalculatePolicies();

private:
    QSqlRelationalTableModel *m_model;
    QTableView *m_view;
    QPushButton *m_recalcButton;
    QSpinBox *m_daysWindowSpin;
};
