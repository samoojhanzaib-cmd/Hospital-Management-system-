#include "mainwindow.h"

#include <QApplication>
#include <QMessageBox>

#include "database.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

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
