// appointmenttab.cpp
// The Appointments tab. All the rules (no double booking, no dates in the
// past, and so on) are checked in appointments.cpp. This file only reads
// the form, calls those functions and shows the result.

#include "appointmenttab.h"

#include <QDateEdit>
#include <QFormLayout>
#include <QGridLayout>
#include <QVBoxLayout>

#include "uihelpers.h"

// Column numbers in the table
const int COL_ID = 0;
const int COL_PATIENT = 1;
const int COL_DOCTOR = 2;
const int COL_DATE = 3;
const int COL_TIME = 4;
const int COL_STATUS = 5;

AppointmentTab::AppointmentTab(QWidget *parent)
    : QWidget(parent)
{
    // Form on the left, table on the right (the table gets the extra space)
    QHBoxLayout *page = new QHBoxLayout(this);
    page->addWidget(buildForm());
    page->addWidget(buildList(), 1);

    fillPatientAndDoctorBoxes();
    refreshTable();
    onClear();
}

QWidget *AppointmentTab::buildForm()
{
    // The ID is filled in for us: the next free ID for a new booking, or
    // the ID of the row that was clicked. So the user cannot type in it.
    appointmentIdEdit = new QLineEdit;
    appointmentIdEdit->setReadOnly(true);

    // Picking from a list means the admin cannot type a patient or doctor
    // that does not exist
    patientBox = new QComboBox;
    doctorBox = new QComboBox;

    dateEdit = new QDateEdit;
    dateEdit->setDisplayFormat("yyyy-MM-dd");
    dateEdit->setCalendarPopup(true);   // shows a small calendar to pick from

    // Half-hour slots from 09:00 to 16:30 (see fillTimeSlots() in uihelpers.h)
    timeBox = new QComboBox;
    fillTimeSlots(timeBox);

    // Object names let our test program find these boxes
    appointmentIdEdit->setObjectName("appointmentIdEdit");
    patientBox->setObjectName("appointmentPatientBox");
    doctorBox->setObjectName("appointmentDoctorBox");
    dateEdit->setObjectName("appointmentDateEdit");
    timeBox->setObjectName("appointmentTimeBox");

    QFormLayout *form = new QFormLayout;
    form->addRow("Appointment ID:", appointmentIdEdit);
    form->addRow("Patient:", patientBox);
    form->addRow("Doctor:", doctorBox);
    form->addRow("Date:", dateEdit);
    form->addRow("Time:", timeBox);

    // The four buttons, in two rows of two
    QPushButton *bookButton = makeButton("Book", "primary");
    QPushButton *rescheduleButton = makeButton("Reschedule");
    QPushButton *cancelButton = makeButton("Cancel Appointment", "danger");
    QPushButton *clearButton = makeButton("Clear");

    QGridLayout *buttons = new QGridLayout;
    buttons->addWidget(bookButton, 0, 0);
    buttons->addWidget(rescheduleButton, 0, 1);
    buttons->addWidget(cancelButton, 1, 0);
    buttons->addWidget(clearButton, 1, 1);

    QFrame *card = makeCard();
    card->setFixedWidth(420);   // wide enough for "102 - Dr. Imran Qureshi (Neurology)"
    QVBoxLayout *layout = new QVBoxLayout(card);
    layout->addWidget(makeLabel("Appointment details", "sectionTitle"));
    layout->addLayout(form);
    layout->addLayout(buttons);
    layout->addStretch(1);

    // Tell Qt which function to run when each button is clicked
    connect(bookButton, &QPushButton::clicked, this, &AppointmentTab::onBook);
    connect(rescheduleButton, &QPushButton::clicked, this, &AppointmentTab::onReschedule);
    connect(cancelButton, &QPushButton::clicked, this, &AppointmentTab::onCancel);
    connect(clearButton, &QPushButton::clicked, this, &AppointmentTab::onClear);

    // Whenever the doctor or the date changes, mark which times are taken
    connect(doctorBox, &QComboBox::currentIndexChanged, this, &AppointmentTab::updateBookedSlots);
    connect(dateEdit, &QDateEdit::dateChanged, this, &AppointmentTab::updateBookedSlots);
    return card;
}

QWidget *AppointmentTab::buildList()
{
    // The number stored with each choice is the search type from appointments.h
    searchByBox = new QComboBox;
    searchByBox->addItem("Appointment ID", SEARCH_APPOINTMENT_BY_ID);
    searchByBox->addItem("Patient ID", SEARCH_APPOINTMENT_BY_PATIENT_ID);
    searchByBox->addItem("Doctor ID", SEARCH_APPOINTMENT_BY_DOCTOR_ID);
    searchByBox->addItem("Date (YYYY-MM-DD)", SEARCH_APPOINTMENT_BY_DATE);
    searchByBox->setObjectName("appointmentSearchByBox");

    searchEdit = new QLineEdit;
    searchEdit->setObjectName("appointmentSearchEdit");

    // The search row: [Search by] [text box] [Search] [Show All]
    QPushButton *searchButton = makeButton("Search");
    QPushButton *showAllButton = makeButton("Show All");

    QHBoxLayout *searchRow = new QHBoxLayout;
    searchRow->addWidget(new QLabel("Search by:"));
    searchRow->addWidget(searchByBox);
    searchRow->addWidget(searchEdit, 1);
    searchRow->addWidget(searchButton);
    searchRow->addWidget(showAllButton);

    // The table of appointments, read-only like all our tables
    table = new QTableWidget;
    table->setObjectName("appointmentTable");
    setUpTable(table, { "ID", "Patient", "Doctor", "Date", "Time", "Status" });

    QFrame *card = makeCard();
    QVBoxLayout *layout = new QVBoxLayout(card);
    layout->addWidget(makeLabel("Appointments", "sectionTitle"));
    layout->addLayout(searchRow);
    layout->addWidget(table);

    // Pressing Enter in the search box works the same as clicking Search
    connect(searchButton, &QPushButton::clicked, this, &AppointmentTab::onSearch);
    connect(searchEdit, &QLineEdit::returnPressed, this, &AppointmentTab::onSearch);
    connect(showAllButton, &QPushButton::clicked, this, &AppointmentTab::onShowAll);
    connect(table, &QTableWidget::cellClicked, this, &AppointmentTab::onRowClicked);
    return card;
}

// Fills the patient and doctor drop-downs. The ID is stored with each
// choice, so later we can just ask the box for currentData().
void AppointmentTab::fillPatientAndDoctorBoxes()
{
    // Empty the boxes first, otherwise every refresh would add the names again
    patientBox->clear();
    for (int i = 0; i < patientCount; i++) {
        patientBox->addItem(QString("%1 - %2").arg(patients[i].id).arg(toQ(patients[i].name)),
                            patients[i].id);
    }

    doctorBox->clear();
    for (int i = 0; i < doctorCount; i++) {
        doctorBox->addItem(QString("%1 - %2 (%3)").arg(doctors[i].id)
                               .arg(toQ(doctors[i].name)).arg(toQ(doctors[i].specialization)),
                           doctors[i].id);
    }
}

string AppointmentTab::selectedDate()
{
    return dateEdit->date().toString("yyyy-MM-dd").toStdString();
}

string AppointmentTab::selectedTime()
{
    // itemData holds the plain time, even if the text says "(booked)"
    return timeBox->currentData().toString().toStdString();
}

// Fills the table with the appointments at these positions in the array,
// earliest first
void AppointmentTab::showRows(const int indexes[], int count)
{
    // Sort a copy, so we do not change the caller's list
    int order[MAX_APPOINTMENTS];
    for (int i = 0; i < count; i++) {
        order[i] = indexes[i];
    }
    sortByDateTime(order, count);

    // Today's date decides if the Status column says Today, Upcoming or Past
    string today = todayText();
    table->setRowCount(count);

    for (int row = 0; row < count; row++) {
        const Appointment &a = appointments[order[row]];
        // The table shows names instead of IDs, which is easier to read
        setCell(table, row, COL_ID, QString::number(a.id));
        setCell(table, row, COL_PATIENT, toQ(patientNameFor(a.patientId)));
        setCell(table, row, COL_DOCTOR, toQ(doctorNameFor(a.doctorId)));
        setCell(table, row, COL_DATE, toQ(a.date));
        setCell(table, row, COL_TIME, toQ(a.time));
        setCell(table, row, COL_STATUS, toQ(appointmentStatusText(a, today)));
    }
}

void AppointmentTab::refreshTable()
{
    // "Every appointment" is just positions 0, 1, 2, ... appointmentCount - 1
    int all[MAX_APPOINTMENTS];
    for (int i = 0; i < appointmentCount; i++) {
        all[i] = i;
    }
    showRows(all, appointmentCount);
}

void AppointmentTab::refreshAll()
{
    fillPatientAndDoctorBoxes();
    refreshTable();
    onClear();
}

void AppointmentTab::updateBookedSlots()
{
    // When an existing appointment is selected, its own time should not
    // show as booked, so we tell markBookedSlots() to ignore it
    int ignoreId = appointmentIdEdit->text().toInt();
    int doctorId = doctorBox->currentData().toInt();
    markBookedSlots(timeBox, doctorId, selectedDate(), ignoreId);
}

void AppointmentTab::onBook()
{
    // A new booking always gets a new ID, even if a row is selected
    Appointment a;
    a.id = nextAppointmentId();
    a.patientId = patientBox->currentData().toInt();
    a.doctorId = doctorBox->currentData().toInt();
    a.date = selectedDate();
    a.time = selectedTime();

    // bookAppointment() checks everything: the patient and doctor exist,
    // the date and time are not in the past, and nobody is double-booked
    string error;
    if (!bookAppointment(a, nowText(), error)) {
        QMessageBox::warning(this, "Cannot Book Appointment", toQ(error));
        return;
    }

    QMessageBox::information(this, "Appointment Booked",
                             QString("Appointment %1 has been booked.").arg(a.id));
    onClear();
    refreshTable();
    // The Patients and Doctors tabs show appointment counts, so they update too
    emit appointmentsChanged();
}

void AppointmentTab::onReschedule()
{
    // The ID box only has an existing ID in it after a row was clicked
    int id = appointmentIdEdit->text().toInt();
    int index = findAppointmentIndex(id);
    if (index == -1) {
        QMessageBox::warning(this, "Cannot Reschedule",
                             "Click the appointment you want to change in the table first.");
        return;
    }

    // Rescheduling only moves the time or doctor. Changing the patient
    // would really be a different appointment.
    if (patientBox->currentData().toInt() != appointments[index].patientId) {
        QMessageBox::warning(this, "Cannot Reschedule",
                             "Rescheduling keeps the same patient. To change the patient, "
                             "cancel this appointment and book a new one.");
        return;
    }

    // rescheduleAppointment() runs the same double-booking checks as booking
    string error;
    int doctorId = doctorBox->currentData().toInt();
    if (!rescheduleAppointment(id, doctorId, selectedDate(), selectedTime(), nowText(), error)) {
        QMessageBox::warning(this, "Cannot Reschedule", toQ(error));
        return;
    }

    QMessageBox::information(this, "Appointment Rescheduled",
                             QString("Appointment %1 has been moved.").arg(id));
    onClear();
    refreshTable();
    emit appointmentsChanged();
}

void AppointmentTab::onCancel()
{
    int id = appointmentIdEdit->text().toInt();
    int index = findAppointmentIndex(id);
    if (index == -1) {
        QMessageBox::warning(this, "Cannot Cancel",
                             "Click the appointment you want to cancel in the table first.");
        return;
    }
    if (appointments[index].status == STATUS_COMPLETED) {
        QMessageBox::warning(this, "Cannot Cancel", "This appointment is already completed.");
        return;
    }

    // Ask before deleting anything
    QString question = QString("Cancel appointment %1?").arg(id);
    if (QMessageBox::question(this, "Cancel Appointment", question) != QMessageBox::Yes) {
        return;
    }

    // Removes the appointment, so its time slot is free again
    string error;
    if (!cancelAppointment(id, error)) {
        QMessageBox::warning(this, "Cannot Cancel", toQ(error));
        return;
    }

    onClear();
    refreshTable();
    emit appointmentsChanged();
}

// Gets the form ready for a new booking
void AppointmentTab::onClear()
{
    appointmentIdEdit->setText(QString::number(nextAppointmentId()));
    dateEdit->setDate(QDate::currentDate());
    timeBox->setCurrentIndex(0);
    table->clearSelection();
    updateBookedSlots();
}

void AppointmentTab::onSearch()
{
    string query = searchEdit->text().toStdString();
    int searchBy = searchByBox->currentData().toInt();

    if (isBlank(query)) {
        QMessageBox::warning(this, "Empty Search", "Type something to search for.");
        return;
    }
    if (searchBy == SEARCH_APPOINTMENT_BY_DATE && !isValidDate(trim(query))) {
        QMessageBox::warning(this, "Invalid Date", "Write the date as YYYY-MM-DD, for example 2026-12-14.");
        return;
    }

    // searchAppointments() puts the positions of the matches in "results"
    int results[MAX_APPOINTMENTS];
    int found = searchAppointments(searchBy, query, results);
    if (found == 0) {
        QMessageBox::information(this, "No Results", "No appointment matches your search.");
        return;
    }
    showRows(results, found);
}

void AppointmentTab::onShowAll()
{
    searchEdit->clear();
    refreshTable();
}

// Clicking a row copies that appointment into the form
void AppointmentTab::onRowClicked(int row)
{
    int index = findAppointmentIndex(table->item(row, COL_ID)->text().toInt());
    if (index == -1) {
        return;
    }
    const Appointment &a = appointments[index];

    // findData() finds the drop-down choice that has this ID stored with it
    appointmentIdEdit->setText(QString::number(a.id));
    patientBox->setCurrentIndex(patientBox->findData(a.patientId));
    doctorBox->setCurrentIndex(doctorBox->findData(a.doctorId));
    dateEdit->setDate(QDate::fromString(toQ(a.date), "yyyy-MM-dd"));
    timeBox->setCurrentIndex(timeBox->findData(toQ(a.time)));
    updateBookedSlots();
}
