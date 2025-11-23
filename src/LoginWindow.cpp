#include "LoginWindow.h"
#include "Database.h"

#include <QtSql/QSqlDatabase>
#include <QtSql/QSqlQuery>
#include <QtSql/QSqlError>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QFrame>
#include <QFont>

LoginWindow::LoginWindow(QWidget *parent)
    : QDialog(parent),
      m_userId(-1)
{
    setWindowTitle("Login - Sistema de Inventario EOQ");
    setModal(true);
    resize(420, 260);
    setSizeGripEnabled(false);

    m_usernameEdit = new QLineEdit(this);
    m_passwordEdit = new QLineEdit(this);
    m_passwordEdit->setEchoMode(QLineEdit::Password);

    m_statusLabel = new QLabel(this);
    m_statusLabel->setStyleSheet("color: #e57373;");

    m_loginButton = new QPushButton("Iniciar sesión", this);

    auto *outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(32, 32, 32, 32);
    outerLayout->setSpacing(0);

    QFrame *card = new QFrame(this);
    card->setObjectName("loginCard");
    card->setFrameShape(QFrame::StyledPanel);
    card->setFrameShadow(QFrame::Raised);

    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(24, 24, 24, 24);
    cardLayout->setSpacing(12);

    QLabel *titleLabel = new QLabel("Iniciar sesión", card);
    QFont titleFont = titleLabel->font();
    titleFont.setPointSize(titleFont.pointSize() + 2);
    titleFont.setBold(true);
    titleLabel->setFont(titleFont);

    QLabel *subtitleLabel = new QLabel("Ingrese sus credenciales para continuar.", card);
    subtitleLabel->setWordWrap(true);

    auto *userLayout = new QHBoxLayout;
    userLayout->addWidget(new QLabel("Usuario:", card));
    userLayout->addWidget(m_usernameEdit);

    auto *passLayout = new QHBoxLayout;
    passLayout->addWidget(new QLabel("Contraseña:", card));
    passLayout->addWidget(m_passwordEdit);

    auto *buttonsLayout = new QHBoxLayout;
    buttonsLayout->addStretch();
    buttonsLayout->addWidget(m_loginButton);

    cardLayout->addWidget(titleLabel);
    cardLayout->addWidget(subtitleLabel);
    cardLayout->addLayout(userLayout);
    cardLayout->addLayout(passLayout);
    cardLayout->addWidget(m_statusLabel);
    cardLayout->addLayout(buttonsLayout);

    outerLayout->addWidget(card);
    setLayout(outerLayout);

    setStyleSheet(
        "#loginCard {"
        "  border-radius: 8px;"
        "  border: 1px solid #3c3c3c;"
        "  background-color: #2d2d30;"
        "}"
        "QLineEdit {"
        "  padding: 4px 6px;"
        "}"
        "QPushButton {"
        "  padding: 6px 14px;"
        "}"
    );

    connect(m_loginButton, &QPushButton::clicked,
            this, &LoginWindow::onLoginClicked);
}

void LoginWindow::onLoginClicked()
{
    m_statusLabel->clear();
    const QString username = m_usernameEdit->text().trimmed();
    const QString password = m_passwordEdit->text();

    if (username.isEmpty() || password.isEmpty()) {
        m_statusLabel->setText("Ingrese usuario y contraseña.");
        return;
    }

    attemptLogin(username, password);
}

void LoginWindow::attemptLogin(const QString &username, const QString &password)
{
    QSqlDatabase db = Database::connection();
    if (!db.isOpen()) {
        m_statusLabel->setText("No hay conexión a la base de datos.");
        return;
    }

    QSqlQuery query(db);
    query.prepare("CALL sp_login(:username, :password, @p_user_id, @p_role_name, @p_message)");
    query.bindValue(":username", username);
    query.bindValue(":password", password);

    if (!query.exec()) {
        m_statusLabel->setText("Error al ejecutar sp_login: " + query.lastError().text());
        return;
    }

    QSqlQuery outQuery(db);
    if (!outQuery.exec("SELECT @p_user_id AS user_id, @p_role_name AS role_name, @p_message AS message")) {
        m_statusLabel->setText("Error al leer resultados de login: " + outQuery.lastError().text());
        return;
    }

    if (outQuery.next()) {
        m_userId = outQuery.value("user_id").toInt();
        m_roleName = outQuery.value("role_name").toString();
        const QString message = outQuery.value("message").toString();

        if (m_userId > 0) {
            accept();
        } else {
            m_statusLabel->setText(message.isEmpty() ? "Credenciales inválidas." : message);
        }
    } else {
        m_statusLabel->setText("Respuesta de login inválida.");
    }
}
