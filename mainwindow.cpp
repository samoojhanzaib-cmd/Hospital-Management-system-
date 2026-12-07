#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QGroupBox>
#include <QLabel>
#include <QMenuBar>
#include <QStatusBar>
#include <QTabWidget>
#include <QVBoxLayout>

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
    setMinimumSize(960, 600);
    resize(1180, 720);
    menuBar()->hide();   // the app has no menus; the tabs are the navigation

    // ---------- One tab per module ----------
    tabs = new QTabWidget;
    tabs->setObjectName("mainTabs");
    doctorTab = new DoctorTab;
    appointmentTab = new AppointmentTab;

    tabs->addTab(buildPatientsPage(), "Patients");   // Jhanzeb's patient module
    tabs->addTab(doctorTab, "Doctors");
    tabs->addTab(appointmentTab, "Appointments");

    QWidget *central = new QWidget;
    QVBoxLayout *centralLayout = new QVBoxLayout(central);
    centralLayout->setContentsMargins(8, 8, 8, 6);
    centralLayout->addWidget(tabs);
    setCentralWidget(central);

    // ---------- Status bar: messages on the left, counts on the right ----------
    countsLabel = new QLabel;
    countsLabel->setToolTip("Data folder: " + QString::fromStdString(getDataFolder()));
    statusBar()->addPermanentWidget(countsLabel);

    // ---------- Connections ----------
    // Appointments show doctor names (and deleting a doctor can cancel
    // appointments), so the appointment table is redrawn when doctors change.
    connect(doctorTab, &DoctorTab::doctorsChanged, appointmentTab, &AppointmentTab::refreshAll);
    connect(doctorTab, &DoctorTab::doctorsChanged, this, &MainWindow::updateCounts);
    connect(appointmentTab, &AppointmentTab::appointmentsChanged, this, &MainWindow::updateCounts);
    connect(doctorTab, &DoctorTab::statusMessage, this, &MainWindow::showStatus);
    connect(appointmentTab, &AppointmentTab::statusMessage, this, &MainWindow::showStatus);
    connect(tabs, &QTabWidget::currentChanged, this, &MainWindow::onTabChanged);

    updateCounts();
    showStatus(QString("Loaded %1 patients, %2 doctors and %3 appointments from %4")
                   .arg(patientCount).arg(doctorCount).arg(appointmentCount)
                   .arg(QString::fromStdString(getDataFolder())));
}

MainWindow::~MainWindow()
{
    delete ui;
}

// Puts the patient screen (patientform.ui, unchanged) inside a group box
// like the other tabs.
QWidget *MainWindow::buildPatientsPage()
{
    QGroupBox *box = new QGroupBox("Patients");
    QVBoxLayout *boxLayout = new QVBoxLayout(box);
    boxLayout->addWidget(new PatientForm);

    QWidget *page = new QWidget;
    QVBoxLayout *pageLayout = new QVBoxLayout(page);
    pageLayout->setContentsMargins(10, 10, 10, 10);
    pageLayout->addWidget(box);
    return page;
}

void MainWindow::updateCounts()
{
    countsLabel->setText(QString("Patients: %1    Doctors: %2    Appointments: %3")
                             .arg(patientCount).arg(doctorCount).arg(appointmentCount));
}

void MainWindow::showStatus(const QString &message)
{
    statusBar()->showMessage(message, 8000);
}

// Patients can change on their own tab, so the appointment tab (which shows
// patient names) is refreshed every time it is opened.
void MainWindow::onTabChanged(int index)
{
    if (tabs->widget(index) == appointmentTab) {
        appointmentTab->refreshAll();
    }
    updateCounts();
}
