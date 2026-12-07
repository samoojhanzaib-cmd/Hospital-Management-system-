#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QDate>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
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
    setMinimumSize(1080, 680);
    resize(1280, 780);
    menuBar()->hide();   // the app has no menus; the tabs are the navigation

    // ---------- One tab per module ----------
    tabs = new QTabWidget;
    tabs->setObjectName("mainTabs");
    doctorTab = new DoctorTab;
    appointmentTab = new AppointmentTab;

    tabs->addTab(buildPatientsPage(), "Patients");   // Jhanzeb's patient module
    tabs->addTab(doctorTab, "Doctors");
    tabs->addTab(appointmentTab, "Appointments");

    // ---------- Header above the tabs ----------
    QWidget *shell = new QWidget;
    shell->setObjectName("shell");
    QVBoxLayout *shellLayout = new QVBoxLayout(shell);
    shellLayout->setContentsMargins(0, 0, 0, 0);
    shellLayout->setSpacing(0);
    shellLayout->addWidget(buildHeader());
    shellLayout->addWidget(tabs, 1);
    setCentralWidget(shell);

    // ---------- Status bar ----------
    QLabel *folderLabel = new QLabel("Data folder: " + QString::fromStdString(getDataFolder()));
    folderLabel->setToolTip("patients.txt, doctors.txt and appointments.txt are saved here "
                            "after every change.");
    statusBar()->addPermanentWidget(folderLabel);
    statusBar()->setSizeGripEnabled(false);

    // ---------- Connections ----------
    // Appointments show doctor names (and deleting a doctor can cancel
    // appointments), so the appointment table is redrawn when doctors change.
    connect(doctorTab, &DoctorTab::doctorsChanged, appointmentTab, &AppointmentTab::refreshAll);
    connect(doctorTab, &DoctorTab::doctorsChanged, this, &MainWindow::updateSummary);
    connect(appointmentTab, &AppointmentTab::appointmentsChanged, this, &MainWindow::updateSummary);
    connect(doctorTab, &DoctorTab::statusMessage, this, &MainWindow::showStatus);
    connect(appointmentTab, &AppointmentTab::statusMessage, this, &MainWindow::showStatus);
    connect(tabs, &QTabWidget::currentChanged, this, &MainWindow::onTabChanged);

    updateSummary();
    showStatus(QString("Loaded %1 patients, %2 doctors and %3 appointments.")
                   .arg(patientCount).arg(doctorCount).arg(appointmentCount));
}

MainWindow::~MainWindow()
{
    delete ui;
}

// Puts the patient screen (patientform.ui) inside the same kind of card as
// the other tabs. PatientForm itself is unchanged.
QWidget *MainWindow::buildPatientsPage()
{
    QFrame *card = makeCard();
    QVBoxLayout *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(20, 18, 20, 18);
    cardLayout->setSpacing(10);
    cardLayout->addWidget(makeLabel("Patient records", "cardTitle"));
    cardLayout->addWidget(makeLabel("Add, view, search, update and delete patients.",
                                    "cardSubtitle"));
    cardLayout->addWidget(makeDivider());
    cardLayout->addWidget(new PatientForm, 1);

    QWidget *page = new QWidget;
    QVBoxLayout *pageLayout = new QVBoxLayout(page);
    pageLayout->setContentsMargins(22, 20, 22, 20);
    pageLayout->addWidget(card);
    return page;
}

// Logo, title and today's date on the left; live record counts on the right
QWidget *MainWindow::buildHeader()
{
    QFrame *header = new QFrame;
    header->setProperty("role", "header");

    QLabel *logo = makeLabel("+", "logo");
    logo->setFixedSize(44, 44);
    logo->setAlignment(Qt::AlignCenter);

    QString today = QLocale(QLocale::English).toString(QDate::currentDate(), "dddd, d MMMM yyyy");
    QVBoxLayout *titles = new QVBoxLayout;
    titles->setSpacing(1);
    titles->addWidget(makeLabel("Hospital Management System", "appTitle"));
    titles->addWidget(makeLabel(today + "   ·   Patients, doctors and appointments",
                                "appSubtitle"));

    QHBoxLayout *metrics = new QHBoxLayout;
    metrics->setSpacing(10);
    metrics->addWidget(buildMetric("PATIENTS", patientsValue));
    metrics->addWidget(buildMetric("DOCTORS", doctorsValue));
    metrics->addWidget(buildMetric("APPOINTMENTS", appointmentsValue));
    metrics->addWidget(buildMetric("UPCOMING", upcomingValue));

    QHBoxLayout *row = new QHBoxLayout(header);
    row->setContentsMargins(24, 18, 24, 12);
    row->setSpacing(14);
    row->addWidget(logo);
    row->addLayout(titles);
    row->addStretch(1);
    row->addLayout(metrics);
    return header;
}

// A small card: big number on top, caption underneath
QWidget *MainWindow::buildMetric(const QString &caption, QLabel *&valueLabel)
{
    QFrame *card = new QFrame;
    card->setProperty("role", "metric");
    card->setMinimumWidth(104);

    valueLabel = makeLabel("0", "metricValue");
    QVBoxLayout *layout = new QVBoxLayout(card);
    layout->setContentsMargins(14, 7, 14, 8);
    layout->setSpacing(0);
    layout->addWidget(valueLabel);
    layout->addWidget(makeLabel(caption, "metricCaption"));
    return card;
}

void MainWindow::updateSummary()
{
    string today = QDate::currentDate().toString("yyyy-MM-dd").toStdString();
    int upcoming = 0;
    for (int i = 0; i < appointmentCount; i++) {
        if (appointments[i].date >= today) {
            upcoming++;
        }
    }

    patientsValue->setText(QString::number(patientCount));
    doctorsValue->setText(QString::number(doctorCount));
    appointmentsValue->setText(QString::number(appointmentCount));
    upcomingValue->setText(QString::number(upcoming));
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
    updateSummary();
}
