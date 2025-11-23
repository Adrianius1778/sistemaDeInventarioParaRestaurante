#include "SalesHistoryDialog.h"
#include "Database.h"

#include <QtSql/QSqlRelationalTableModel>
#include <QtSql/QSqlRelationalDelegate>
#include <QtSql/QSqlDatabase>
#include <QtSql/QSqlError>
#include <QTableView>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QMessageBox>
#include <QDate>
#include <QHeaderView>

SalesHistoryDialog::SalesHistoryDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("Historial de ventas");
    resize(800, 400);

    QSqlDatabase db = Database::connection();

    m_model = new QSqlRelationalTableModel(this, db);
    m_model->setTable("sales_history");
    m_model->setEditStrategy(QSqlRelationalTableModel::OnManualSubmit);
    // Columnas: 0=id,1=product_id,2=sale_date,3=quantity
    m_model->setRelation(1, QSqlRelation("products", "id", "name"));

    m_model->setHeaderData(1, Qt::Horizontal, "Producto");
    m_model->setHeaderData(2, Qt::Horizontal, "Fecha venta");
    m_model->setHeaderData(3, Qt::Horizontal, "Cantidad");

    m_model->select();

    m_view = new QTableView(this);
    m_view->setModel(m_model);
    m_view->setItemDelegate(new QSqlRelationalDelegate(m_view));
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    m_view->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::SelectedClicked);
    m_view->setAlternatingRowColors(true);
    m_view->horizontalHeader()->setStretchLastSection(true);
    m_view->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_view->setColumnHidden(0, true); // ocultar id

    m_addButton = new QPushButton("Agregar", this);
    m_removeButton = new QPushButton("Eliminar", this);
    m_saveButton = new QPushButton("Guardar cambios", this);

    auto *buttonsLayout = new QHBoxLayout;
    buttonsLayout->addWidget(m_addButton);
    buttonsLayout->addWidget(m_removeButton);
    buttonsLayout->addStretch();
    buttonsLayout->addWidget(m_saveButton);

    buttonsLayout->setContentsMargins(0, 8, 0, 0);
    buttonsLayout->setSpacing(8);

    auto *mainLayout = new QVBoxLayout;
    mainLayout->addWidget(m_view);
    mainLayout->addLayout(buttonsLayout);

    mainLayout->setContentsMargins(16, 16, 16, 16);
    mainLayout->setSpacing(12);

    setLayout(mainLayout);

    connect(m_addButton, &QPushButton::clicked, this, &SalesHistoryDialog::addSale);
    connect(m_removeButton, &QPushButton::clicked, this, &SalesHistoryDialog::removeSelected);
    connect(m_saveButton, &QPushButton::clicked, this, &SalesHistoryDialog::saveChanges);
}

void SalesHistoryDialog::addSale()
{
    int row = m_model->rowCount();
    if (!m_model->insertRow(row)) {
        QMessageBox::warning(this, "Error", "No se pudo insertar una nueva fila de venta.");
        return;
    }

    // Fecha por defecto: hoy
    m_model->setData(m_model->index(row, 2), QDate::currentDate());
}

void SalesHistoryDialog::removeSelected()
{
    QModelIndex index = m_view->currentIndex();
    if (!index.isValid()) {
        QMessageBox::information(this, "Eliminar", "Seleccione una fila para eliminar.");
        return;
    }

    m_model->removeRow(index.row());
}

void SalesHistoryDialog::saveChanges()
{
    if (!m_model->submitAll()) {
        QMessageBox::critical(this, "Error al guardar",
                              QString("No se pudieron guardar los cambios: %1").arg(m_model->lastError().text()));
        m_model->revertAll();
    } else {
        m_model->select();
        QMessageBox::information(this, "Guardado", "Cambios guardados correctamente.");
    }
}
