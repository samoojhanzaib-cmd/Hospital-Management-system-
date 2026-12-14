#ifndef LOGINDIALOG_H
#define LOGINDIALOG_H

// logindialog.h
// The first screen. The user picks Admin, Doctor or Patient, then types
// their username (or ID) and password. checkLogin() in accounts.cpp does
// the actual checking.

#include <QDialog>

class QComboBox;
class QLabel;
class QLineEdit;

class LoginDialog : public QDialog
{
    Q_OBJECT

public:
    explicit LoginDialog(QWidget *parent = nullptr);

    // After a successful login, main.cpp asks who logged in
    int role() const;     // ROLE_ADMIN, ROLE_DOCTOR or ROLE_PATIENT
    int userId() const;   // the doctor's or patient's ID (0 for the admin)

private slots:
    void onLogin();
    void onRoleChanged();

private:
    QComboBox *roleBox;
    QLabel *userLabel;       // says "Username:", "Doctor ID:" or "Patient ID:"
    QLineEdit *userEdit;
    QLineEdit *passwordEdit;

    int loggedInRole;
    int loggedInId;
};

#endif // LOGINDIALOG_H
