#include "mainwindow.h"

#include <QApplication>
#include <QFile>
#include <QFont>
#include <QMessageBox>

#include "accounts.h"
#include "database.h"
#include "doctorportal.h"
#include "logindialog.h"
#include "patientportal.h"

// The stylesheet is compiled into the program (resources.qrc), so it loads
// no matter which folder the program is started from. If it is ever
// missing, the app still runs with Qt's default look.
static void applyStyleSheet(QApplication& app)
{
    QFile file(":/style/app.qss");
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        app.setStyleSheet(QString::fromUtf8(file.readAll()));
    } else {
        qWarning("Stylesheet :/style/app.qss not found; using the default look.");
    }
}

// Opens the window for whoever just logged in. 'loggedOut' becomes true
// when they press Log Out (as opposed to just closing the window).
static QMainWindow* openWindowFor(int role, int id, bool& loggedOut)
{
    QMainWindow* window = nullptr;
    if (role == ROLE_ADMIN) {
        MainWindow* admin = new MainWindow;
        QObject::connect(admin, &MainWindow::logoutRequested, [&loggedOut, admin] {
            loggedOut = true;
            admin->close();
        });
        window = admin;
    } else if (role == ROLE_DOCTOR) {
        DoctorPortal* doctor = new DoctorPortal(id);
        QObject::connect(doctor, &DoctorPortal::logoutRequested, [&loggedOut, doctor] {
            loggedOut = true;
            doctor->close();
        });
        window = doctor;
    } else {
        PatientPortal* patient = new PatientPortal(id);
        QObject::connect(patient, &PatientPortal::logoutRequested, [&loggedOut, patient] {
            loggedOut = true;
            patient->close();
        });
        window = patient;
    }
    window->setAttribute(Qt::WA_DeleteOnClose);   // free it when it closes
    return window;
}

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    QApplication::setApplicationName("Hospital Management System");
    QFont font("Tahoma", 10);
    font.setFamilies({ "Tahoma", "Segoe UI" });    // Segoe UI if Tahoma is missing
    QApplication::setFont(font);
    applyStyleSheet(a);

    // Keep patients.txt, doctors.txt and appointments.txt next to the program
    setDataFolder(QCoreApplication::applicationDirPath().toStdString());

    // Load every record before any screen is built
    string report;
    int skipped = loadAllData(report);
    if (skipped > 0) {
        QMessageBox::warning(nullptr, "Some Records Were Skipped",
                             QString("%1 damaged line(s) in the data files were skipped:\n\n%2")
                                 .arg(skipped)
                                 .arg(QString::fromStdString(report)));
    }

    // Log in -> use the app -> Log Out -> log in again, until a window is
    // closed or the login screen is cancelled.
    int result = 0;
    while (true) {
        LoginDialog login;
        if (login.exec() != QDialog::Accepted) {
            break;
        }

        bool loggedOut = false;
        QMainWindow* window = openWindowFor(login.role(), login.userId(), loggedOut);
        window->show();
        result = QApplication::exec();   // returns when the window closes

        if (!loggedOut) {
            break;
        }
    }
    return result;
}
