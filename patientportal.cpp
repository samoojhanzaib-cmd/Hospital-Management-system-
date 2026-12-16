// patientportal.cpp
// The patient's window.

#include "patientportal.h"

#include <QDateEdit>
#include <QFormLayout>
#include <QVBoxLayout>

#include "uihelpers.h"

// Column numbers in the table
const int COL_ID = 0;
const int COL_DOCTOR = 1;
const int COL_SPECIALIZATION = 2;
const int COL_DATE = 3;
const int COL_TIME = 4;
const int COL_STATUS = 5;

PatientPortal::PatientPortal(int patientId, QWidget *parent)
    : QMainWindow(parent)
{
    this->patientId = patientId;

    setWindowTitle("Hospital Management System - Patient Portal");
    resize(1100, 660);

    // Left column: my details, and the booking form under it
    QVBoxLayout *leftColumn = new QVBoxLayout;
    leftColumn->addWidget(buildDetailsCard());
    leftColumn->addWidget(buildBookingCard());
    leftColumn->addStretch(1);

    // Right side: my appointments
    QHBoxLayout *columns = new QHBoxLayout;
    columns->addLayout(leftColumn);
    columns->addWidget(buildAppointmentsCard(), 1);

    // main.cpp only opens this window after a correct login, so the patient exists
    const Patient &me = patients[findPatientIndex(patientId)];
    QPushButton *logoutButton = makeButton("Log Out");

    QWidget *page = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->addWidget(makeHeader(toQ(me.name), logoutButton));
    layout->addLayout(columns, 1);
    setCentralWidget(page);

    // Log Out just passes the click on to main.cpp, which shows the login again
    connect(logoutButton, &QPushButton::clicked, this, &PatientPortal::logoutRequested);

    // Fill the table, and mark the taken times for the first doctor in the list
    refreshTable();
    updateBookedSlots();
}

QWidget *PatientPortal::buildDetailsCard()
{
    const Patient &me = patients[findPatientIndex(patientId)];

    // Plain labels, because a patient cannot change their own details.
    // Only the admin can do that, from the Patients tab.
    QFormLayout *form = new QFormLayout;
    form->addRow("Patient ID:", new QLabel(QString::number(me.id)));
    form->addRow("Name:", new QLabel(toQ(me.name)));
    form->addRow("Age:", new QLabel(QString::number(me.age)));
    form->addRow("Disease:", new QLabel(toQ(me.disease)));

    QFrame *card = makeCard();
    card->setFixedWidth(340);
    QVBoxLayout *layout = new QVBoxLayout(card);
    layout->addWidget(makeLabel("My details", "sectionTitle"));
    layout->addLayout(form);
    return card;
}

QWidget *PatientPortal::buildBookingCard()
{
    // Every doctor, with their ID stored as the item's data
    doctorBox = new QComboBox;
    for (int i = 0; i < doctorCount; i++) {
        doctorBox->addItem(QString("%1 (%2)").arg(toQ(doctors[i].name))
                                             .arg(toQ(doctors[i].specialization)),
                           doctors[i].id);
    }

    // The calendar does not let the patient pick a day before today
    dateEdit = new QDateEdit;
    dateEdit->setDisplayFormat("yyyy-MM-dd");
    dateEdit->setCalendarPopup(true);
    dateEdit->setMinimumDate(QDate::currentDate());
    dateEdit->setDate(QDate::currentDate().addDays(1));   // tomorrow

    // Half-hour slots from 09:00 to 16:30
    timeBox = new QComboBox;
    fillTimeSlots(timeBox);

    // Object names let our test program find these boxes
    doctorBox->setObjectName("portalDoctorBox");
    dateEdit->setObjectName("portalDateEdit");
    timeBox->setObjectName("portalTimeBox");

    QFormLayout *form = new QFormLayout;
    form->addRow("Doctor:", doctorBox);
    form->addRow("Date:", dateEdit);
    form->addRow("Time:", timeBox);

    QPushButton *bookButton = makeButton("Book Appointment", "primary");

    QFrame *card = makeCard();
    card->setFixedWidth(340);
    QVBoxLayout *layout = new QVBoxLayout(card);
    layout->addWidget(makeLabel("Book an appointment", "sectionTitle"));
    layout->addLayout(form);
    layout->addWidget(bookButton);

    // When the doctor or the date changes, mark which times are taken
    connect(bookButton, &QPushButton::clicked, this, &PatientPortal::onBook);
    connect(doctorBox, &QComboBox::currentIndexChanged, this, &PatientPortal::updateBookedSlots);
    connect(dateEdit, &QDateEdit::dateChanged, this, &PatientPortal::updateBookedSlots);
    return card;
}

QWidget *PatientPortal::buildAppointmentsCard()
{
    table = new QTableWidget;
    table->setObjectName("portalAppointmentTable");
    setUpTable(table, { "ID", "Doctor", "Specialization", "Date", "Time", "Status" });

    // The Cancel button sits on the right of the card's title
    QPushButton *cancelButton = makeButton("Cancel Appointment", "danger");

    QHBoxLayout *titleRow = new QHBoxLayout;
    titleRow->addWidget(makeLabel("My appointments", "sectionTitle"));
    titleRow->addStretch(1);
    titleRow->addWidget(cancelButton);

    QFrame *card = makeCard();
    QVBoxLayout *layout = new QVBoxLayout(card);
    layout->addLayout(titleRow);
    layout->addWidget(table);

    connect(cancelButton, &QPushButton::clicked, this, &PatientPortal::onCancel);
    return card;
}

// Shows only this patient's appointments, earliest first
void PatientPortal::refreshTable()
{
    // First collect the positions of this patient's appointments
    int mine[MAX_APPOINTMENTS];
    int count = 0;
    for (int i = 0; i < appointmentCount; i++) {
        if (appointments[i].patientId == patientId) {
            mine[count] = i;
            count++;
        }
    }
    sortByDateTime(mine, count);

    string today = todayText();
    table->setRowCount(count);

    for (int row = 0; row < count; row++) {
        const Appointment &a = appointments[mine[row]];
        setCell(table, row, COL_ID, QString::number(a.id));
        setCell(table, row, COL_DOCTOR, toQ(doctorNameFor(a.doctorId)));

        // The specialization comes from the doctor's own record
        int d = findDoctorIndex(a.doctorId);
        if (d != -1) {
            setCell(table, row, COL_SPECIALIZATION, toQ(doctors[d].specialization));
        }

        setCell(table, row, COL_DATE, toQ(a.date));
        setCell(table, row, COL_TIME, toQ(a.time));
        setCell(table, row, COL_STATUS, toQ(appointmentStatusText(a, today)));
    }
}

void PatientPortal::updateBookedSlots()
{
    int doctorId = doctorBox->currentData().toInt();
    string date = dateEdit->date().toString("yyyy-MM-dd").toStdString();
    // 0 means "do not ignore any appointment" (we are not rescheduling)
    markBookedSlots(timeBox, doctorId, date, 0);
}

void PatientPortal::onBook()
{
    if (doctorCount == 0) {
        QMessageBox::warning(this, "Cannot Book Appointment", "There are no doctors yet.");
        return;
    }

    // Build the new appointment from the form. The patient is always the
    // one who is logged in, so they can only book for themselves.
    Appointment a;
    a.id = nextAppointmentId();
    a.patientId = patientId;
    a.doctorId = doctorBox->currentData().toInt();
    a.date = dateEdit->date().toString("yyyy-MM-dd").toStdString();
    a.time = timeBox->currentData().toString().toStdString();

    // bookAppointment() checks that the time has not passed yet, and that
    // the doctor and the patient are both free then
    string error;
    if (!bookAppointment(a, nowText(), error)) {
        QMessageBox::warning(this, "Cannot Book Appointment", toQ(error));
        return;
    }

    QMessageBox::information(this, "Appointment Booked",
                             QString("Your appointment with %1 on %2 at %3 is booked.")
                                 .arg(toQ(doctorNameFor(a.doctorId)))
                                 .arg(toQ(a.date))
                                 .arg(toQ(a.time)));
    // Show the new appointment, and mark its time as booked
    refreshTable();
    updateBookedSlots();
}

void PatientPortal::onCancel()
{
    int id = selectedRowId(table);
    if (id == 0) {
        QMessageBox::information(this, "No Appointment Selected",
                                 "Click one of your appointments in the table first.");
        return;
    }

    // A patient cannot cancel something that has already happened
    const Appointment &a = appointments[findAppointmentIndex(id)];
    if (a.date < todayText()) {
        QMessageBox::warning(this, "Cannot Cancel", "This appointment is already in the past.");
        return;
    }

    if (QMessageBox::question(this, "Cancel Appointment",
                              QString("Cancel your appointment on %1 at %2?")
                                  .arg(toQ(a.date)).arg(toQ(a.time))) != QMessageBox::Yes) {
        return;
    }

    // Removes the appointment, so the doctor's time slot is free again
    string error;
    if (!cancelAppointment(id, error)) {
        QMessageBox::warning(this, "Cannot Cancel", toQ(error));
        return;
    }
    refreshTable();
    updateBookedSlots();
}
