#include "mainwindow.h"

#include <QApplication>
#include <QFile>
#include <QFont>
#include <QMessageBox>

#include "database.h"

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

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    QApplication::setApplicationName("Hospital Management System");
    QApplication::setFont(QFont("Segoe UI", 10));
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

    MainWindow w;
    w.show();
    return QApplication::exec();
}
