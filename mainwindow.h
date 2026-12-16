#ifndef MAINWINDOW_H
#define MAINWINDOW_H

// mainwindow.h
// The admin's window. It has one tab for each module:
// Patients, Doctors and Appointments.

#include <QMainWindow>

class PatientForm;
class DoctorTab;
class AppointmentTab;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    PatientForm *patientForm;
    DoctorTab *doctorTab;
    AppointmentTab *appointmentTab;
};

#endif // MAINWINDOW_H
