#include "PoliciesDialog.h"
#include "Database.h"

#include <QtSql/QSqlRelationalTableModel>
#include <QtSql/QSqlRelationalDelegate>
#include <QtSql/QSqlDatabase>
#include <QtSql/QSqlError>
#include <QtSql/QSqlQuery>
#include <QTableView>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QSpinBox>
#include <QMessageBox>
#include <QHeaderView>

PoliciesDialog::PoliciesDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("Políticas EOQ");
    resize(800, 400);

    QSqlDatabase db = Database::connection();

    m_model = new QSqlRelationalTableModel(this, db);
    m_model->setTable("inventory_policies");
    m_model->setEditStrategy(QSqlRelationalTableModel::OnManualSubmit);
    // Columnas: 0=id,1=product_id,2=d_mean,3=d_std,4=D,5=Q,6=mu_L,7=sigma_L,8=z,9=SS,10=R,11=last_updated
    m_model->setRelation(1, QSqlRelation("products", "id", "name"));

    m_model->setHeaderData(1, Qt::Horizontal, "Producto");
    m_model->setHeaderData(2, Qt::Horizontal, "d media");
    m_model->setHeaderData(3, Qt::Horizontal, "desv d");
    m_model->setHeaderData(4, Qt::Horizontal, "D anual");
    m_model->setHeaderData(5, Qt::Horizontal, "EOQ Q");
    m_model->setHeaderData(9, Qt::Horizontal, "Stock seg. SS");
    m_model->setHeaderData(10, Qt::Horizontal, "Punto reorden R");
    m_model->setHeaderData(11, Qt::Horizontal, "Actualizado");

    m_model->select();

    m_view = new QTableView(this);
    m_view->setModel(m_model);
    m_view->setItemDelegate(new QSqlRelationalDelegate(m_view));
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    m_view->setAlternatingRowColors(true);
    m_view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_view->horizontalHeader()->setStretchLastSection(true);
    m_view->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_view->setColumnHidden(0, true); // ocultar id

    m_recalcButton = new QPushButton("Recalcular políticas", this);
    m_daysWindowSpin = new QSpinBox(this);
    m_daysWindowSpin->setRange(7, 365);
    m_daysWindowSpin->setValue(90);

    auto *controlsLayout = new QHBoxLayout;
    controlsLayout->addWidget(m_recalcButton);
    controlsLayout->addWidget(m_daysWindowSpin);
    controlsLayout->addStretch();

    controlsLayout->setContentsMargins(0, 8, 0, 0);
    controlsLayout->setSpacing(8);

    auto *mainLayout = new QVBoxLayout;
    mainLayout->addWidget(m_view);
    mainLayout->addLayout(controlsLayout);

    mainLayout->setContentsMargins(16, 16, 16, 16);
    mainLayout->setSpacing(12);

    setLayout(mainLayout);

    connect(m_recalcButton, &QPushButton::clicked,
            this, &PoliciesDialog::recalculatePolicies);
}

void PoliciesDialog::recalculatePolicies()
{
    QSqlDatabase db = Database::connection();
    if (!db.isOpen()) {
        QMessageBox::critical(this, "Error", "No hay conexión a la base de datos.");
        return;
    }

    int days = m_daysWindowSpin->value();

    QSqlQuery query(db);
    query.prepare("CALL sp_recalculate_inventory_policies(:days)");
    query.bindValue(":days", days);

    if (!query.exec()) {
        QMessageBox::critical(this, "Error",
                              QString("No se pudieron recalcular las políticas: %1").arg(query.lastError().text()));
        return;
    }

    m_model->select();
    QMessageBox::information(this, "Políticas EOQ",
                             "Políticas recalculadas correctamente.");
}
