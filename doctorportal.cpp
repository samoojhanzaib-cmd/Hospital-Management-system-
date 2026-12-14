// doctorportal.cpp
// The doctor's window.

#include "doctorportal.h"

#include <QVBoxLayout>

#include "uihelpers.h"

// Column numbers in the table
const int COL_ID = 0;
const int COL_PATIENT = 1;
const int COL_AGE = 2;
const int COL_DISEASE = 3;
const int COL_DATE = 4;
const int COL_TIME = 5;
const int COL_STATUS = 6;

DoctorPortal::DoctorPortal(int doctorId, QWidget *parent)
    : QMainWindow(parent)
{
    this->doctorId = doctorId;

    setWindowTitle("Hospital Management System - Doctor Portal");
    resize(1000, 640);

    // main.cpp only opens this window after a correct login, so the doctor exists
    const Doctor &me = doctors[findDoctorIndex(doctorId)];

    // The buttons. Log Out goes in the header at the top.
    QPushButton *logoutButton = makeButton("Log Out");
    QPushButton *completeButton = makeButton("Mark Completed", "primary");
    QPushButton *cancelButton = makeButton("Cancel Appointment", "danger");

    // One row per appointment, with the patient's details next to it
    table = new QTableWidget;
    table->setObjectName("portalScheduleTable");
    setUpTable(table, { "ID", "Patient", "Age", "Disease", "Date", "Time", "Status" });

    // The two buttons sit on the right, above the table
    QHBoxLayout *buttonRow = new QHBoxLayout;
    buttonRow->addWidget(makeLabel("My appointments", "sectionTitle"));
    buttonRow->addStretch(1);
    buttonRow->addWidget(completeButton);
    buttonRow->addWidget(cancelButton);

    // The title, buttons and table go together in one white card
    QFrame *card = makeCard();
    QVBoxLayout *cardLayout = new QVBoxLayout(card);
    cardLayout->addLayout(buttonRow);
    cardLayout->addWidget(table);

    // The header shows who is logged in, e.g. "Dr. Hina Shah (Pediatrics)"
    QString who = QString("%1 (%2)").arg(toQ(me.name)).arg(toQ(me.specialization));
    QWidget *page = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->addWidget(makeHeader(who, logoutButton));
    layout->addWidget(card, 1);
    setCentralWidget(page);

    // Log Out just passes the click on to main.cpp, which shows the login again
    connect(logoutButton, &QPushButton::clicked, this, &DoctorPortal::logoutRequested);
    connect(completeButton, &QPushButton::clicked, this, &DoctorPortal::onComplete);
    connect(cancelButton, &QPushButton::clicked, this, &DoctorPortal::onCancel);

    refreshTable();
}

// Shows this doctor's appointments, earliest first
void DoctorPortal::refreshTable()
{
    // First collect the positions of this doctor's appointments
    int mine[MAX_APPOINTMENTS];
    int count = 0;
    for (int i = 0; i < appointmentCount; i++) {
        if (appointments[i].doctorId == doctorId) {
            mine[count] = i;
            count++;
        }
    }
    // Earliest appointment at the top
    sortByDateTime(mine, count);

    string today = todayText();
    table->setRowCount(count);

    for (int row = 0; row < count; row++) {
        const Appointment &a = appointments[mine[row]];

        setCell(table, row, COL_ID, QString::number(a.id));
        setCell(table, row, COL_PATIENT, toQ(patientNameFor(a.patientId)));

        // The age and disease come from the patient's own record
        int p = findPatientIndex(a.patientId);
        if (p != -1) {
            setCell(table, row, COL_AGE, QString::number(patients[p].age));
            setCell(table, row, COL_DISEASE, toQ(patients[p].disease));
        }

        setCell(table, row, COL_DATE, toQ(a.date));
        setCell(table, row, COL_TIME, toQ(a.time));
        setCell(table, row, COL_STATUS, toQ(appointmentStatusText(a, today)));
    }
}

void DoctorPortal::onComplete()
{
    // Which appointment did the doctor click? 0 means none.
    int id = selectedRowId(table);
    if (id == 0) {
        QMessageBox::information(this, "No Appointment Selected",
                                 "Click an appointment in the table first.");
        return;
    }

    // completeAppointment() refuses appointments that are in the future
    // or already completed, and tells us why
    string error;
    if (!completeAppointment(id, todayText(), error)) {
        QMessageBox::warning(this, "Cannot Mark Completed", toQ(error));
        return;
    }
    refreshTable();
}

void DoctorPortal::onCancel()
{
    int id = selectedRowId(table);
    if (id == 0) {
        QMessageBox::information(this, "No Appointment Selected",
                                 "Click an appointment in the table first.");
        return;
    }

    // No point asking "are you sure?" about something we cannot cancel anyway
    if (appointments[findAppointmentIndex(id)].status == STATUS_COMPLETED) {
        QMessageBox::warning(this, "Cannot Cancel", "This appointment is already completed.");
        return;
    }

    if (QMessageBox::question(this, "Cancel Appointment",
                              QString("Cancel appointment %1?").arg(id)) != QMessageBox::Yes) {
        return;
    }

    // cancelAppointment() removes it from the array and saves the file
    string error;
    if (!cancelAppointment(id, error)) {
        QMessageBox::warning(this, "Cannot Cancel", toQ(error));
        return;
    }
    refreshTable();
}
