#include "MainWindow.h"
#include "ProductsDialog.h"
#include "SalesHistoryDialog.h"
#include "PoliciesDialog.h"

#include <QMenuBar>
#include <QStatusBar>
#include <QLabel>
#include <QMenu>
#include <QAction>
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QFrame>

MainWindow::MainWindow(int userId, const QString &roleName, QWidget *parent)
    : QMainWindow(parent),
      m_userId(userId),
      m_roleName(roleName)
{
    setWindowTitle("Sistema de Inventario EOQ para Restaurante");

    setupUi();
}

void MainWindow::setupUi()
{
    QMenu *fileMenu = menuBar()->addMenu("Archivo");
    fileMenu->addAction("Salir", this, &QWidget::close);

    QMenu *inventoryMenu = menuBar()->addMenu("Inventario");
    QAction *actProducts  = inventoryMenu->addAction("Productos");
    QAction *actSales     = inventoryMenu->addAction("Historial de ventas");
    QAction *actPolicies  = inventoryMenu->addAction("Políticas EOQ");

    connect(actProducts, &QAction::triggered, this, &MainWindow::openProducts);
    connect(actSales,    &QAction::triggered, this, &MainWindow::openSalesHistory);
    connect(actPolicies, &QAction::triggered, this, &MainWindow::openPolicies);

    auto *status = new QLabel(
        QString("Usuario ID: %1 | Rol: %2").arg(m_userId).arg(m_roleName),
        this
    );
    statusBar()->addPermanentWidget(status);

    QWidget *central = new QWidget(this);
    central->setObjectName("centralDashboard");

    auto *mainLayout = new QVBoxLayout;
    mainLayout->setContentsMargins(24, 24, 24, 24);
    mainLayout->setSpacing(16);

    auto *titleLabel = new QLabel("Sistema de Inventario EOQ para Restaurante", central);
    QFont titleFont = titleLabel->font();
    titleFont.setPointSize(titleFont.pointSize() + 4);
    titleFont.setBold(true);
    titleLabel->setFont(titleFont);

    auto *subtitleLabel = new QLabel(
        "Gestione productos, historial de ventas y políticas EOQ desde el menú superior o los accesos rápidos.",
        central);
    subtitleLabel->setWordWrap(true);

    mainLayout->addWidget(titleLabel);
    mainLayout->addWidget(subtitleLabel);

    auto *cardsLayout = new QHBoxLayout;
    cardsLayout->setSpacing(16);

    auto createCard = [central, this](const QString &title,
                                      const QString &description,
                                      void (MainWindow::*slot)()) -> QFrame *
    {
        QFrame *card = new QFrame(central);
        card->setObjectName("dashboardCard");
        card->setFrameShape(QFrame::StyledPanel);
        card->setFrameShadow(QFrame::Raised);

        auto *layout = new QVBoxLayout(card);
        layout->setContentsMargins(16, 16, 16, 16);
        layout->setSpacing(8);

        auto *titleLbl = new QLabel(title, card);
        QFont f = titleLbl->font();
        f.setBold(true);
        titleLbl->setFont(f);

        auto *descLbl = new QLabel(description, card);
        descLbl->setWordWrap(true);

        auto *btn = new QPushButton("Abrir", card);
        connect(btn, &QPushButton::clicked, this, slot);

        layout->addWidget(titleLbl);
        layout->addWidget(descLbl);
        layout->addStretch();
        layout->addWidget(btn);

        return card;
    };

    QFrame *productsCard = createCard(
        "Productos",
        "Administre el catálogo de productos, unidades, categorías y parámetros de EOQ.",
        &MainWindow::openProducts);

    QFrame *salesCard = createCard(
        "Historial de ventas",
        "Registre ventas para alimentar el cálculo de la demanda y las políticas de inventario.",
        &MainWindow::openSalesHistory);

    QFrame *policiesCard = createCard(
        "Políticas EOQ",
        "Consulte y recalcule las políticas de inventario basadas en el modelo probabilístico.",
        &MainWindow::openPolicies);

    cardsLayout->addWidget(productsCard);
    cardsLayout->addWidget(salesCard);
    cardsLayout->addWidget(policiesCard);

    mainLayout->addLayout(cardsLayout);
    mainLayout->addStretch();

    central->setLayout(mainLayout);
    setCentralWidget(central);

    central->setStyleSheet(
        "#dashboardCard {"
        "  border-radius: 6px;"
        "  border: 1px solid #3c3c3c;"
        "  background-color: #2d2d30;"
        "}"
        "#dashboardCard QPushButton {"
        "  padding: 6px 12px;"
        "}"
    );
}

void MainWindow::openProducts()
{
    ProductsDialog dlg(this);
    dlg.exec();
}

void MainWindow::openSalesHistory()
{
    SalesHistoryDialog dlg(this);
    dlg.exec();
}

void MainWindow::openPolicies()
{
    PoliciesDialog dlg(this);
    dlg.exec();
}