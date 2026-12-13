#include "doctorportal.h"

#include <QComboBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTableWidget>
#include <QVBoxLayout>

#include "appointments.h"
#include "database.h"
#include "uihelpers.h"

// Table columns
static const int COL_ID = 0;
static const int COL_PATIENT = 1;
static const int COL_AGE = 2;
static const int COL_DISEASE = 3;
static const int COL_DATE = 4;
static const int COL_TIME = 5;
static const int COL_STATUS = 6;

// Choices in the "Show" box
static const int SHOW_UPCOMING = 0;    // today and later, not completed
static const int SHOW_TODAY = 1;
static const int SHOW_PAST = 2;        // date has gone, not marked completed
static const int SHOW_COMPLETED = 3;
static const int SHOW_ALL = 4;

DoctorPortal::DoctorPortal(int doctorId, QWidget *parent)
    : QMainWindow(parent)
    , doctorId(doctorId)
{
    setWindowTitle("Doctor Portal - Hospital Management System");
    setMinimumSize(980, 620);
    resize(1200, 740);

    const Doctor &me = doctors[findDoctorIndex(doctorId)];

    QPushButton *logoutButton = makeButton("Log Out");
    summaryLabel = makeLabel("", "summary");

    // ---------- Filter and action buttons ----------
    filterBox = new QComboBox;
    filterBox->setObjectName("portalFilterBox");
    filterBox->addItem("Upcoming", SHOW_UPCOMING);
    filterBox->addItem("Today", SHOW_TODAY);
    filterBox->addItem("Past (not completed)", SHOW_PAST);
    filterBox->addItem("Completed", SHOW_COMPLETED);
    filterBox->addItem("All", SHOW_ALL);

    QPushButton *completeButton = makeButton("Mark Completed", "primary");
    QPushButton *cancelButton = makeButton("Cancel Appointment", "danger");
    completeButton->setToolTip("Mark the selected appointment as done (on or after its date)");
    cancelButton->setToolTip("Cancel the selected appointment and free its slot");

    QHBoxLayout *toolRow = new QHBoxLayout;
    toolRow->setSpacing(6);
    toolRow->addWidget(new QLabel("Show:"));
    toolRow->addWidget(filterBox);
    toolRow->addStretch(1);
    toolRow->addWidget(completeButton);
    toolRow->addWidget(cancelButton);

    // ---------- Table ----------
    table = new QTableWidget;
    table->setObjectName("portalScheduleTable");
    setUpTable(table, { "ID", "Patient", "Age", "Disease", "Date", "Time", "Status" });
    QHeaderView *header = table->horizontalHeader();
    header->setStretchLastSection(false);
    header->setSectionResizeMode(COL_ID, QHeaderView::Fixed);
    header->setSectionResizeMode(COL_PATIENT, QHeaderView::Stretch);
    header->setSectionResizeMode(COL_AGE, QHeaderView::Fixed);
    header->setSectionResizeMode(COL_DISEASE, QHeaderView::Stretch);
    header->setSectionResizeMode(COL_DATE, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(COL_TIME, QHeaderView::Fixed);
    header->setSectionResizeMode(COL_STATUS, QHeaderView::Fixed);
    table->setColumnWidth(COL_ID, 60);
    table->setColumnWidth(COL_AGE, 60);
    table->setColumnWidth(COL_TIME, 60);
    table->setColumnWidth(COL_STATUS, 100);

    QLabel *empty = makeLabel("No appointments to show.", "hint");
    empty->setAlignment(Qt::AlignCenter);

    tableStack = new QStackedWidget;
    tableStack->addWidget(table);
    tableStack->addWidget(empty);

    countLabel = makeLabel("", "hint");

    QFrame *card = makeCard();
    QVBoxLayout *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(16, 14, 16, 12);
    cardLayout->setSpacing(10);
    cardLayout->addWidget(makeLabel("My schedule", "sectionTitle"));
    cardLayout->addLayout(toolRow);
    cardLayout->addWidget(tableStack, 1);
    cardLayout->addWidget(countLabel);

    QVBoxLayout *page = new QVBoxLayout;
    page->setContentsMargins(16, 16, 16, 16);
    page->addWidget(card);

    QWidget *central = new QWidget;
    QVBoxLayout *centralLayout = new QVBoxLayout(central);
    centralLayout->setContentsMargins(0, 0, 0, 0);
    centralLayout->setSpacing(0);
    QString who = QString("%1 (%2)").arg(toQ(me.name)).arg(toQ(me.specialization));
    centralLayout->addWidget(makeTopBar("Doctor portal  |  " + who, summaryLabel, logoutButton));
    centralLayout->addLayout(page, 1);
    setCentralWidget(central);
    statusBar()->setSizeGripEnabled(false);

    connect(logoutButton, &QPushButton::clicked, this, &DoctorPortal::logoutRequested);
    connect(filterBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &DoctorPortal::refreshTable);
    connect(completeButton, &QPushButton::clicked, this, &DoctorPortal::onComplete);
    connect(cancelButton, &QPushButton::clicked, this, &DoctorPortal::onCancel);

    refreshTable();
    statusBar()->showMessage(QString("Welcome, %1.").arg(toQ(me.name)));
}

// Shows this doctor's appointments that match the "Show" box, earliest first
void DoctorPortal::refreshTable()
{
    string today = todayText();
    int show = filterBox->currentData().toInt();

    int mine[MAX_APPOINTMENTS];
    int count = 0;
    int todayCount = 0;
    int upcomingCount = 0;
    for (int i = 0; i < appointmentCount; i++) {
        if (appointments[i].doctorId != doctorId) {
            continue;
        }
        string status = appointmentStatusText(appointments[i], today);
        if (status == "Today") {
            todayCount++;
        } else if (status == "Upcoming") {
            upcomingCount++;
        }

        bool wanted = show == SHOW_ALL ||
                      (show == SHOW_UPCOMING && (status == "Today" || status == "Upcoming")) ||
                      (show == SHOW_TODAY && status == "Today") ||
                      (show == SHOW_PAST && status == "Past") ||
                      (show == SHOW_COMPLETED && status == "Completed");
        if (wanted) {
            mine[count] = i;
            count++;
        }
    }
    sortByDateTime(mine, count);

    table->setRowCount(count);
    for (int row = 0; row < count; row++) {
        const Appointment &a = appointments[mine[row]];
        int patientIndex = findPatientIndex(a.patientId);
        QString age = patientIndex == -1 ? "" : QString::number(patients[patientIndex].age);
        QString disease = patientIndex == -1 ? "" : toQ(patients[patientIndex].disease);
        QString status = toQ(appointmentStatusText(a, today));

        setCell(table, row, COL_ID, QString::number(a.id));
        setCell(table, row, COL_PATIENT,
                QString("%1 (#%2)").arg(toQ(patientNameFor(a.patientId))).arg(a.patientId));
        setCell(table, row, COL_AGE, age);
        setCell(table, row, COL_DISEASE, disease);
        setCell(table, row, COL_DATE, friendlyDate(a.date));
        setCell(table, row, COL_TIME, toQ(a.time));
        setCell(table, row, COL_STATUS, status)->setForeground(statusColorFor(status));
    }

    tableStack->setCurrentIndex(count == 0 ? 1 : 0);
    countLabel->setText(QString("%1 appointment(s)").arg(count));
    summaryLabel->setText(QString("%1 today  •  %2 upcoming").arg(todayCount).arg(upcomingCount));
}

void DoctorPortal::onComplete()
{
    int id = selectedRowId(table);
    if (id == 0) {
        QMessageBox::information(this, "No Appointment Selected",
                                 "Click an appointment in the list first.");
        return;
    }

    // completeAppointment() refuses future and already-completed appointments
    string error;
    if (!completeAppointment(id, todayText(), error)) {
        QMessageBox::warning(this, "Cannot Mark Completed", toQ(error));
        return;
    }

    refreshTable();
    statusBar()->showMessage(QString("Appointment %1 marked as completed.").arg(id), 8000);
}

void DoctorPortal::onCancel()
{
    int id = selectedRowId(table);
    if (id == 0) {
        QMessageBox::information(this, "No Appointment Selected",
                                 "Click an appointment in the list first.");
        return;
    }

    const Appointment &a = appointments[findAppointmentIndex(id)];
    if (a.status == STATUS_COMPLETED) {
        QMessageBox::warning(this, "Cannot Cancel",
                             "This appointment is already completed and cannot be cancelled.");
        return;
    }

    QString question = QString("Cancel the appointment with %1 on %2 at %3?")
                           .arg(toQ(patientNameFor(a.patientId)))
                           .arg(friendlyDate(a.date))
                           .arg(toQ(a.time));
    if (QMessageBox::question(this, "Cancel Appointment", question) != QMessageBox::Yes) {
        return;
    }

    string error;
    if (!cancelAppointment(id, error)) {
        QMessageBox::warning(this, "Cannot Cancel", toQ(error));
        return;
    }

    refreshTable();
    statusBar()->showMessage(QString("Appointment %1 cancelled.").arg(id), 8000);
}
