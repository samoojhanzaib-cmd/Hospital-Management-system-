#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QMenuBar>
#include <QStatusBar>
#include <QTabWidget>
#include <QVBoxLayout>

#include "appointmenttab.h"
#include "database.h"
#include "doctortab.h"
#include "patientform.h"
#include "uihelpers.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    setWindowTitle("Hospital Management System");
    setMinimumSize(980, 620);
    resize(1200, 740);
    menuBar()->hide();   // the app has no menus; the tabs are the navigation

    // ---------- One tab per module ----------
    tabs = new QTabWidget;
    tabs->setObjectName("mainTabs");
    patientForm = new PatientForm;
    doctorTab = new DoctorTab;
    appointmentTab = new AppointmentTab;

    tabs->addTab(patientForm, "Patients");
    tabs->addTab(doctorTab, "Doctors");
    tabs->addTab(appointmentTab, "Appointments");

    // ---------- Top bar above the tabs ----------
    QWidget *central = new QWidget;
    QVBoxLayout *centralLayout = new QVBoxLayout(central);
    centralLayout->setContentsMargins(0, 0, 0, 0);
    centralLayout->setSpacing(0);
    centralLayout->addWidget(buildTopBar());
    centralLayout->addSpacing(4);
    centralLayout->addWidget(tabs, 1);
    setCentralWidget(central);

    statusBar()->setSizeGripEnabled(false);
    statusBar()->setToolTip("Data folder: " + QString::fromStdString(getDataFolder()));

    // ---------- Connections ----------
    // Appointments show patient and doctor names (and deleting either can
    // cancel appointments), so the appointment table is redrawn when they change.
    connect(patientForm, &PatientForm::patientsChanged, appointmentTab, &AppointmentTab::refreshAll);
    connect(patientForm, &PatientForm::patientsChanged, this, &MainWindow::updateCounts);
    connect(patientForm, &PatientForm::statusMessage, this, &MainWindow::showStatus);
    // Booking, cancelling or deleting changes the "Upcoming" counts on the other tabs
    connect(appointmentTab, &AppointmentTab::appointmentsChanged, patientForm, &PatientForm::refreshTable);
    connect(appointmentTab, &AppointmentTab::appointmentsChanged, doctorTab, &DoctorTab::refreshTable);
    connect(doctorTab, &DoctorTab::doctorsChanged, patientForm, &PatientForm::refreshTable);
    connect(patientForm, &PatientForm::patientsChanged, doctorTab, &DoctorTab::refreshTable);
    connect(doctorTab, &DoctorTab::doctorsChanged, appointmentTab, &AppointmentTab::refreshAll);
    connect(doctorTab, &DoctorTab::doctorsChanged, this, &MainWindow::updateCounts);
    connect(appointmentTab, &AppointmentTab::appointmentsChanged, this, &MainWindow::updateCounts);
    connect(doctorTab, &DoctorTab::statusMessage, this, &MainWindow::showStatus);
    connect(appointmentTab, &AppointmentTab::statusMessage, this, &MainWindow::showStatus);
    connect(tabs, &QTabWidget::currentChanged, this, &MainWindow::onTabChanged);

    updateCounts();
    statusBar()->showMessage(QString("Ready — loaded %1 patients, %2 doctors, %3 appointments")
                                 .arg(patientCount).arg(doctorCount).arg(appointmentCount));
}

MainWindow::~MainWindow()
{
    delete ui;
}

// A slim white strip: app name on the left, record counts on the right
QWidget *MainWindow::buildTopBar()
{
    QFrame *bar = new QFrame;
    bar->setProperty("role", "topbar");
    bar->setFixedHeight(40);

    countsLabel = makeLabel("", "summary");

    QHBoxLayout *layout = new QHBoxLayout(bar);
    layout->setContentsMargins(16, 0, 16, 0);
    layout->addWidget(makeLabel("Hospital Management System", "appName"));
    layout->addStretch(1);
    layout->addWidget(countsLabel);
    return bar;
}

void MainWindow::updateCounts()
{
    countsLabel->setText(QString("%1 Patients  •  %2 Doctors  •  %3 Appointments")
                             .arg(patientCount).arg(doctorCount).arg(appointmentCount));
}

void MainWindow::showStatus(const QString &message)
{
    statusBar()->showMessage(message, 8000);
}

// Redraws the appointment table every time its tab is opened, so it always
// shows the latest names.
void MainWindow::onTabChanged(int index)
{
    if (tabs->widget(index) == appointmentTab) {
        appointmentTab->refreshAll();
    }
    updateCounts();
}
