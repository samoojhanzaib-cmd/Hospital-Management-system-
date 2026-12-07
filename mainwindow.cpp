#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QLabel>
#include <QStatusBar>
#include <QTabWidget>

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
    doctorTab = new DoctorTab;

    tabs->addTab(new PatientForm, "Patients");   // Jhanzeb's patient module
    tabs->addTab(doctorTab, "Doctors");
    setCentralWidget(tabs);

    // Record counts and data folder in the status bar
    countsLabel = new QLabel;
    statusBar()->addPermanentWidget(countsLabel);
    statusBar()->showMessage("Data folder: " + QString::fromStdString(getDataFolder()));

    connect(doctorTab, &DoctorTab::doctorsChanged, this, &MainWindow::updateStatusBar);
    connect(tabs, &QTabWidget::currentChanged, this, &MainWindow::updateStatusBar);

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
