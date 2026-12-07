#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QLabel>
#include <QStatusBar>
#include <QTabWidget>

#include "appointmenttab.h"
#include "database.h"
#include "doctortab.h"
#include "patientform.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    setWindowTitle("Hospital Management System");
    resize(1100, 650);

    // One tab per module
    tabs = new QTabWidget(this);
    tabs->setObjectName("mainTabs");
    doctorTab = new DoctorTab;
    appointmentTab = new AppointmentTab;

    tabs->addTab(new PatientForm, "Patients");   // Jhanzeb's patient module
    tabs->addTab(doctorTab, "Doctors");
    tabs->addTab(appointmentTab, "Appointments");
    setCentralWidget(tabs);

    // Record counts and data folder in the status bar
    countsLabel = new QLabel;
    statusBar()->addPermanentWidget(countsLabel);
    statusBar()->showMessage("Data folder: " + QString::fromStdString(getDataFolder()));

    // Appointments show doctor names (and deleting a doctor can cancel
    // appointments), so the appointment table is redrawn when doctors change.
    connect(doctorTab, &DoctorTab::doctorsChanged, appointmentTab, &AppointmentTab::refreshAll);
    connect(doctorTab, &DoctorTab::doctorsChanged, this, &MainWindow::updateStatusBar);
    connect(appointmentTab, &AppointmentTab::appointmentsChanged, this, &MainWindow::updateStatusBar);
    connect(tabs, &QTabWidget::currentChanged, this, &MainWindow::onTabChanged);

    updateStatusBar();
}

// Patients can change on their own tab, so the appointment tab (which shows
// patient names) is refreshed every time it is opened.
void MainWindow::onTabChanged(int index)
{
    if (tabs->widget(index) == appointmentTab) {
        appointmentTab->refreshAll();
    }
    updateStatusBar();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::updateStatusBar()
{
    countsLabel->setText(QString("Patients: %1   |   Doctors: %2   |   Appointments: %3")
                             .arg(patientCount)
                             .arg(doctorCount)
                             .arg(appointmentCount));
}
