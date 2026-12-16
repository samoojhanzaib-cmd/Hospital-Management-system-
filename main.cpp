// main.cpp
// Where the program starts. It loads the data, then keeps showing the
// login screen and opening the right window until the user closes it.

#include <QApplication>
#include <QFile>
#include <QMessageBox>

#include "accounts.h"
#include "database.h"
#include "doctorportal.h"
#include "logindialog.h"
#include "mainwindow.h"
#include "patientportal.h"

// Opens the window for whoever just logged in.
// 'loggedOut' is set to true if they press Log Out, so main() knows to
// show the login screen again (instead of quitting).
// The window is created with new, so it is a pointer. WA_DeleteOnClose
// makes Qt delete it for us when the window is closed.
static QMainWindow* openWindowFor(int role, int id, bool& loggedOut)
{
    if (role == ROLE_ADMIN) {
        MainWindow* window = new MainWindow;
        window->setAttribute(Qt::WA_DeleteOnClose);
        QObject::connect(window, &MainWindow::logoutRequested, [&loggedOut, window]() {
            loggedOut = true;
            window->close();
        });
        return window;
    }

    if (role == ROLE_DOCTOR) {
        DoctorPortal* window = new DoctorPortal(id);
        window->setAttribute(Qt::WA_DeleteOnClose);
        QObject::connect(window, &DoctorPortal::logoutRequested, [&loggedOut, window]() {
            loggedOut = true;
            window->close();
        });
        return window;
    }

    PatientPortal* window = new PatientPortal(id);
    window->setAttribute(Qt::WA_DeleteOnClose);
    QObject::connect(window, &PatientPortal::logoutRequested, [&loggedOut, window]() {
        loggedOut = true;
        window->close();
    });
    return window;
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

        bool loggedOut = false;
        QMainWindow* window = openWindowFor(login.role(), login.userId(), loggedOut);
        window->show();
        app.exec();   // runs until that window closes

        if (!loggedOut) {
            break;    // the window was closed with the X, so quit
        }
    }
    return 0;
}
