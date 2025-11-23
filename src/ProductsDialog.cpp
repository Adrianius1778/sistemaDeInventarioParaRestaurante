#include "ProductsDialog.h"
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
#include <QHeaderView>

ProductsDialog::ProductsDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("Gestión de productos");
    resize(900, 450);

    QSqlDatabase db = Database::connection();

    m_model = new QSqlRelationalTableModel(this, db);
    m_model->setTable("products");
    m_model->setEditStrategy(QSqlRelationalTableModel::OnManualSubmit);
    // Columnas: 0=id,1=name,2=category_id,3=unit_id,4=lead_time_days,5=K,6=h,7=p,8=service_level,9=is_active
    m_model->setRelation(2, QSqlRelation("categories", "id", "name"));
    m_model->setRelation(3, QSqlRelation("units", "id", "code"));

    m_model->setHeaderData(1, Qt::Horizontal, "Nombre");
    m_model->setHeaderData(2, Qt::Horizontal, "Categoría");
    m_model->setHeaderData(3, Qt::Horizontal, "Unidad");
    m_model->setHeaderData(4, Qt::Horizontal, "Lead time (días)");
    m_model->setHeaderData(5, Qt::Horizontal, "Costo pedido (K)");
    m_model->setHeaderData(6, Qt::Horizontal, "Costo mantenimiento (h)");
    m_model->setHeaderData(7, Qt::Horizontal, "Costo faltante (p)");
    m_model->setHeaderData(8, Qt::Horizontal, "Nivel servicio");
    m_model->setHeaderData(9, Qt::Horizontal, "Activo");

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

    connect(m_addButton, &QPushButton::clicked, this, &ProductsDialog::addProduct);
    connect(m_removeButton, &QPushButton::clicked, this, &ProductsDialog::removeSelected);
    connect(m_saveButton, &QPushButton::clicked, this, &ProductsDialog::saveChanges);
}

void ProductsDialog::addProduct()
{
    int row = m_model->rowCount();
    if (!m_model->insertRow(row)) {
        QMessageBox::warning(this, "Error", "No se pudo insertar una nueva fila de producto.");
    }
}

void ProductsDialog::removeSelected()
{
    QModelIndex index = m_view->currentIndex();
    if (!index.isValid()) {
        QMessageBox::information(this, "Eliminar", "Seleccione una fila para eliminar.");
        return;
    }

    m_model->removeRow(index.row());
}

void ProductsDialog::saveChanges()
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
