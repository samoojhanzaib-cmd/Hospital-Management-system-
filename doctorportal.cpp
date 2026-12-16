// doctorportal.cpp
// The doctor's window.

#include "doctorportal.h"

#include "uihelpers.h"

DoctorPortal::DoctorPortal(int doctorId, QWidget *parent)
    : QMainWindow(parent)
{
    this->doctorId = doctorId;

    setWindowTitle("Hospital Management System - Doctor Portal");
    resize(1000, 640);

    // main.cpp only opens this window after a correct login, so the doctor exists
    const Doctor &me = doctors[findDoctorIndex(doctorId)];

    QPushButton *completeButton = makeButton("Mark Completed", "primary");
    QPushButton *cancelButton = makeButton("Cancel Appointment", "danger");

    // One row per appointment, with the patient's details next to it
    table = new QTableWidget;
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
    layout->addWidget(makeHeader(who));
    layout->addWidget(card, 1);
    setCentralWidget(page);

    connect(completeButton, &QPushButton::clicked, this, &DoctorPortal::onComplete);
    connect(cancelButton, &QPushButton::clicked, this, &DoctorPortal::onCancel);

    refreshTable();
}

// Shows this doctor's appointments, earliest first
void DoctorPortal::refreshTable()
{
    int mine[MAX_APPOINTMENTS];
    int count = searchAppointments(SEARCH_APPOINTMENT_BY_DOCTOR_ID, to_string(doctorId), mine);
    sortByDateTime(mine, count);

    string today = todayText();
    table->setRowCount(count);
    for (int row = 0; row < count; row++) {
        const Appointment &a = appointments[mine[row]];

        // The age and disease come from the patient's own record. They stay
        // empty if that record was damaged and could not be loaded.
        int p = findPatientIndex(a.patientId);
        QString age, disease;
        if (p != -1) {
            age = QString::number(patients[p].age);
            disease = toQ(patients[p].disease);
        }

        setRow(table, row, { QString::number(a.id), toQ(patientNameFor(a.patientId)), age, disease,
                             toQ(a.date), toQ(a.time), toQ(appointmentStatusText(a, today)) });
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

    if (!askAndCancel(this, id, QString("Cancel appointment %1?").arg(id))) {
        return;
    }
    refreshTable();
}
