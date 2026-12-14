// mainwindow.cpp
// Builds the admin window and connects the three tabs to each other.

#include "mainwindow.h"

#include <QTabWidget>
#include <QVBoxLayout>

#include "appointmenttab.h"
#include "doctortab.h"
#include "patientform.h"
#include "uihelpers.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("Hospital Management System - Admin");
    resize(1200, 740);

    // One tab per module
    patientForm = new PatientForm;
    doctorTab = new DoctorTab;
    appointmentTab = new AppointmentTab;

    QTabWidget *tabs = new QTabWidget;
    tabs->addTab(patientForm, "Patients");
    tabs->addTab(doctorTab, "Doctors");
    tabs->addTab(appointmentTab, "Appointments");

    // The header bar goes above the tabs
    QPushButton *logoutButton = makeButton("Log Out");
    QWidget *page = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->addWidget(makeHeader("Admin", logoutButton));
    layout->addWidget(tabs, 1);
    setCentralWidget(page);

    connect(logoutButton, &QPushButton::clicked, this, &MainWindow::logoutRequested);

    // The tabs show each other's data, so when one changes something the
    // others have to redraw:
    //  - the appointments table shows patient and doctor names
    //  - the patient and doctor tables show how many upcoming appointments
    //    each person has
    //  - deleting a patient or a doctor also deletes their appointments
    connect(patientForm, &PatientForm::patientsChanged, appointmentTab, &AppointmentTab::refreshAll);
    connect(patientForm, &PatientForm::patientsChanged, doctorTab, &DoctorTab::refreshTable);

    connect(doctorTab, &DoctorTab::doctorsChanged, appointmentTab, &AppointmentTab::refreshAll);
    connect(doctorTab, &DoctorTab::doctorsChanged, patientForm, &PatientForm::refreshTable);

    connect(appointmentTab, &AppointmentTab::appointmentsChanged, patientForm, &PatientForm::refreshTable);
    connect(appointmentTab, &AppointmentTab::appointmentsChanged, doctorTab, &DoctorTab::refreshTable);
}
