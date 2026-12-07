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
    doctorTab = new DoctorTab;
    appointmentTab = new AppointmentTab;

    tabs->addTab(buildPatientsPage(), "Patients");   // Jhanzeb's patient module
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
    // Appointments show doctor names (and deleting a doctor can cancel
    // appointments), so the appointment table is redrawn when doctors change.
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

// Puts the patient screen (patientform.ui, unchanged) inside a card like
// the other tabs.
QWidget *MainWindow::buildPatientsPage()
{
    QFrame *card = makeCard();
    QVBoxLayout *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(16, 14, 16, 14);
    cardLayout->setSpacing(10);
    cardLayout->addWidget(makeLabel("Patients", "sectionTitle"));
    cardLayout->addWidget(new PatientForm, 1);

    QWidget *page = new QWidget;
    QVBoxLayout *pageLayout = new QVBoxLayout(page);
    pageLayout->setContentsMargins(16, 16, 16, 16);
    pageLayout->addWidget(card);
    return page;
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

// Patients can change on their own tab, so the appointment tab (which shows
// patient names) is refreshed every time it is opened.
void MainWindow::onTabChanged(int index)
{
    if (tabs->widget(index) == appointmentTab) {
        appointmentTab->refreshAll();
    }
    updateCounts();
}
