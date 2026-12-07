#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

class QLabel;
class QTabWidget;
class QWidget;
class DoctorTab;
class AppointmentTab;

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

// The main window: one tab per module (Patients, Doctors, Appointments)
// and a status bar with record counts and short feedback messages.
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

public slots:
    void showStatus(const QString &message);   // short message in the status bar

private slots:
    void updateCounts();                       // record counts in the status bar
    void onTabChanged(int index);

private:
    QWidget *buildPatientsPage();

    Ui::MainWindow *ui;
    QTabWidget *tabs;
    DoctorTab *doctorTab;
    AppointmentTab *appointmentTab;
    QLabel *countsLabel;
};
#endif // MAINWINDOW_H
