#ifndef LOGINDIALOG_H
#define LOGINDIALOG_H

#include <QDialog>

class QComboBox;
class QLabel;
class QLineEdit;

// The first screen: choose Admin, Doctor or Patient, then enter a
// username/ID and password. checkLogin() in accounts.cpp does the checking.
class LoginDialog : public QDialog
{
    Q_OBJECT

public:
    explicit LoginDialog(QWidget *parent = nullptr);

    int role() const;     // ROLE_ADMIN, ROLE_DOCTOR or ROLE_PATIENT
    int userId() const;   // the doctor's or patient's ID (0 for admin)

private slots:
    void onLogin();
    void onRoleChanged(int index);

private:
    QComboBox *roleBox;
    QLabel *userLabel;
    QLineEdit *userEdit;
    QLineEdit *passwordEdit;

    int loggedInRole;
    int loggedInId;
};

#endif // LOGINDIALOG_H
