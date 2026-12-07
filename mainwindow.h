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

// The main window: a header with live record counts, one tab per module
// (Patients, Doctors, Appointments) and a status bar for feedback.
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

public slots:
    void showStatus(const QString &message);   // short message in the status bar

private slots:
    void updateSummary();                      // refreshes the header counts
    void onTabChanged(int index);

private:
    QWidget *buildHeader();
    QWidget *buildPatientsPage();
    QWidget *buildMetric(const QString &caption, QLabel *&valueLabel);

    Ui::MainWindow *ui;
    QTabWidget *tabs;
    DoctorTab *doctorTab;
    AppointmentTab *appointmentTab;

    QLabel *patientsValue;
    QLabel *doctorsValue;
    QLabel *appointmentsValue;
    QLabel *upcomingValue;
};
#endif // MAINWINDOW_H
