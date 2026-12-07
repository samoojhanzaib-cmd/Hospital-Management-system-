#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

class QLabel;
class QTabWidget;
class DoctorTab;
class AppointmentTab;

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

// The main window holds one tab per module: Patients, Doctors, Appointments.
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void updateStatusBar();       // record counts at the bottom of the window
    void onTabChanged(int index);

private:
    Ui::MainWindow *ui;
    QTabWidget *tabs;
    DoctorTab *doctorTab;
    AppointmentTab *appointmentTab;
    QLabel *countsLabel;
};
#endif // MAINWINDOW_H
