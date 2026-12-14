// logindialog.cpp
// The login screen.

#include "logindialog.h"

#include <QFormLayout>
#include <QVBoxLayout>

#include "accounts.h"
#include "uihelpers.h"

LoginDialog::LoginDialog(QWidget *parent)
    : QDialog(parent)
{
    loggedInRole = ROLE_ADMIN;
    loggedInId = 0;

    setWindowTitle("Hospital Management System - Log In");
    setFixedSize(420, 300);

    // The number stored with each choice is the ROLE_ constant
    roleBox = new QComboBox;
    roleBox->addItem("Admin", ROLE_ADMIN);
    roleBox->addItem("Doctor", ROLE_DOCTOR);
    roleBox->addItem("Patient", ROLE_PATIENT);

    // The text of this label changes with the role (see onRoleChanged)
    userLabel = new QLabel("Username:");
    userEdit = new QLineEdit;
    passwordEdit = new QLineEdit;
    passwordEdit->setEchoMode(QLineEdit::Password);   // shows dots instead of letters

    // Object names let our test program find these boxes
    roleBox->setObjectName("loginRoleBox");
    userEdit->setObjectName("loginUserEdit");
    passwordEdit->setObjectName("loginPasswordEdit");

    QFormLayout *form = new QFormLayout;
    form->addRow("Log in as:", roleBox);
    form->addRow(userLabel, userEdit);
    form->addRow("Password:", passwordEdit);

    QPushButton *loginButton = makeButton("Log In", "primary");
    loginButton->setDefault(true);   // pressing Enter clicks it

    // The sample accounts, so whoever is testing the program can log in
    QLabel *samples = new QLabel("Admin: admin / admin123\n"
                                 "Doctors 101-105 and patients 1-5: password 1234");

    // Everything stacked from top to bottom: title, form, button, sample logins
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(30, 24, 30, 24);
    layout->addWidget(makeLabel("Hospital Management System", "loginTitle"));
    layout->addSpacing(10);
    layout->addLayout(form);
    layout->addWidget(loginButton);
    layout->addStretch(1);
    layout->addWidget(samples);

    // Tell Qt which function to run for the button and the role box
    connect(loginButton, &QPushButton::clicked, this, &LoginDialog::onLogin);
    connect(roleBox, &QComboBox::currentIndexChanged, this, &LoginDialog::onRoleChanged);
}

int LoginDialog::role() const
{
    return loggedInRole;
}

int LoginDialog::userId() const
{
    return loggedInId;
}

// The admin logs in with a username, but doctors and patients use their
// ID, so we change the label to match
void LoginDialog::onRoleChanged()
{
    int role = roleBox->currentData().toInt();
    if (role == ROLE_ADMIN) {
        userLabel->setText("Username:");
    } else if (role == ROLE_DOCTOR) {
        userLabel->setText("Doctor ID:");
    } else {
        userLabel->setText("Patient ID:");
    }
    userEdit->clear();
    passwordEdit->clear();
}

void LoginDialog::onLogin()
{
    int role = roleBox->currentData().toInt();
    int id;
    string error;

    // checkLogin() in accounts.cpp compares what was typed with the saved
    // username/ID and password. If it is wrong we clear the password box.
    if (!checkLogin(role, userEdit->text().toStdString(),
                    passwordEdit->text().toStdString(), id, error)) {
        QMessageBox::warning(this, "Login Failed", toQ(error));
        passwordEdit->clear();
        return;
    }

    // Remember who logged in, then close the dialog with "Accepted"
    loggedInRole = role;
    loggedInId = id;
    accept();
}
