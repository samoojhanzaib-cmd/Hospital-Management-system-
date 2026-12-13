#include "logindialog.h"

#include <QComboBox>
#include <QFormLayout>
#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

#include "accounts.h"
#include "uihelpers.h"

LoginDialog::LoginDialog(QWidget *parent)
    : QDialog(parent)
    , loggedInRole(ROLE_ADMIN)
    , loggedInId(0)
{
    setWindowTitle("Log in - Hospital Management System");
    setFixedSize(440, 400);

    roleBox = new QComboBox;
    roleBox->setObjectName("loginRoleBox");
    roleBox->addItem("Admin", ROLE_ADMIN);
    roleBox->addItem("Doctor", ROLE_DOCTOR);
    roleBox->addItem("Patient", ROLE_PATIENT);

    userLabel = new QLabel;
    userEdit = new QLineEdit;
    userEdit->setObjectName("loginUserEdit");

    passwordEdit = new QLineEdit;
    passwordEdit->setObjectName("loginPasswordEdit");
    passwordEdit->setEchoMode(QLineEdit::Password);

    QFormLayout *form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setVerticalSpacing(10);
    form->addRow("Log in as:", roleBox);
    form->addRow(userLabel, userEdit);
    form->addRow("Password:", passwordEdit);

    QPushButton *loginButton = makeButton("Log In", "primary");
    loginButton->setDefault(true);

    QLabel *demo = makeLabel("Sample logins: admin / admin123.\n"
                             "Doctors 101-105 and patients 1-5 use the password 1234.",
                             "hint");
    demo->setWordWrap(true);

    // ---------- The card in the middle of the window ----------
    QFrame *card = makeCard();
    QVBoxLayout *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(24, 20, 24, 22);
    cardLayout->setSpacing(14);
    cardLayout->addWidget(makeLabel("Hospital Management System", "loginTitle"));
    cardLayout->addWidget(makeLabel("Log in to continue.", "hint"));
    cardLayout->addLayout(form);
    cardLayout->addWidget(loginButton);
    cardLayout->addWidget(demo);

    QVBoxLayout *page = new QVBoxLayout(this);
    page->setContentsMargins(28, 28, 28, 28);
    page->addStretch(1);
    page->addWidget(card);
    page->addStretch(1);

    connect(loginButton, &QPushButton::clicked, this, &LoginDialog::onLogin);
    connect(roleBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &LoginDialog::onRoleChanged);
    onRoleChanged(0);
}

int LoginDialog::role() const
{
    return loggedInRole;
}

int LoginDialog::userId() const
{
    return loggedInId;
}

// The first box asks for a username (admin) or an ID (doctor / patient)
void LoginDialog::onRoleChanged(int)
{
    int role = roleBox->currentData().toInt();
    if (role == ROLE_ADMIN) {
        userLabel->setText("Username:");
        userEdit->setPlaceholderText("admin");
    } else if (role == ROLE_DOCTOR) {
        userLabel->setText("Doctor ID:");
        userEdit->setPlaceholderText("e.g. 101");
    } else {
        userLabel->setText("Patient ID:");
        userEdit->setPlaceholderText("e.g. 1");
    }
    userEdit->clear();
    passwordEdit->clear();
    userEdit->setFocus();
}

void LoginDialog::onLogin()
{
    int role = roleBox->currentData().toInt();
    string error;
    int id;
    if (!checkLogin(role, userEdit->text().toStdString(),
                    passwordEdit->text().toStdString(), id, error)) {
        QMessageBox::warning(this, "Login Failed", toQ(error));
        if (error == "Wrong password." || error == "Wrong username or password.") {
            passwordEdit->clear();
            passwordEdit->setFocus();
        } else {
            userEdit->setFocus();
            userEdit->selectAll();
        }
        return;
    }

    loggedInRole = role;
    loggedInId = id;
    accept();
}
