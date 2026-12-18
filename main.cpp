// main.cpp
// Where the program starts. It loads the data, then keeps showing the
// login screen and opening the right window until the user closes it.

#include <QFile>

#include "accounts.h"
#include "database.h"
#include "doctorportal.h"
#include "logindialog.h"
#include "mainwindow.h"
#include "patientportal.h"
#include "uihelpers.h"

// Makes the right window for whoever just logged in
static QMainWindow* makeWindowFor(int role, int id)
{
    if (role == ROLE_ADMIN) {
        return new MainWindow;
    }
    if (role == ROLE_DOCTOR) {
        return new DoctorPortal(id);
    }
    return new PatientPortal(id);
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setFont(QFont("Tahoma", 10));

    // Load our stylesheet (colours, borders, buttons). It is built into the
    // program through resources.qrc, so it is always found.
    QFile styleFile(":/style/app.qss");
    if (styleFile.open(QFile::ReadOnly)) {
        app.setStyleSheet(styleFile.readAll());
    }

    // Keep the .txt files in the same folder as the program, then load them
    setDataFolder(QCoreApplication::applicationDirPath().toStdString());
    int skipped = loadAllData();
    if (skipped > 0) {
        QMessageBox::warning(nullptr, "Damaged Records",
                             QString("%1 damaged line(s) in the data files were skipped.\n"
                                     "A copy of the original file was saved with _backup in its name.")
                                 .arg(skipped));
    }

    // Log in, use the program, log out, log in again... until the user
    // closes the login screen or closes a window without logging out.
    while (true) {
        LoginDialog login;
        if (login.exec() != QDialog::Accepted) {
            break;   // the login screen was closed
        }

        QMainWindow* window = makeWindowFor(login.role(), login.userId());
        window->show();
        int result = app.exec();   // runs until they log out or close the window
        delete window;

        if (result != LOGGED_OUT) {
            break;   // the window was closed with the X, so quit
        }
    }

    // Give back the memory the record arrays were using
    freeAllData();
    return 0;
}
