#include "appointmenttab.h"

#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

#include "appointments.h"
#include "database.h"
#include "uihelpers.h"

static const char *GOOD_STYLE = "color: #1b7f3b;";
static const char *BAD_STYLE = "color: #b3261e;";

AppointmentTab::AppointmentTab(QWidget *parent)
    : QWidget(parent)
{
    // ---------- Left side: the booking form ----------
    appointmentIdEdit = new QLineEdit;

    patientIdEdit = new QLineEdit;
    patientIdEdit->setPlaceholderText("e.g. 1");
    patientInfoLabel = new QLabel;

    doctorIdEdit = new QLineEdit;
    doctorIdEdit->setPlaceholderText("e.g. 101");
    doctorInfoLabel = new QLabel;

    dateEdit = new QDateEdit;
    dateEdit->setDisplayFormat("yyyy-MM-dd");
    dateEdit->setCalendarPopup(true);

    // Half-hour slots from 09:00 to 16:30. The real time is kept in the
    // item's data, so the visible text can say "(booked)" without breaking it.
    timeBox = new QComboBox;
    for (int hour = 9; hour <= 16; hour++) {
        for (int minute = 0; minute <= 30; minute += 30) {
            QString slot = QString("%1:%2").arg(hour, 2, 10, QChar('0'))
                                           .arg(minute, 2, 10, QChar('0'));
            timeBox->addItem(slot, slot);
        }
    }

    QFormLayout *form = new QFormLayout;
    form->addRow("Appointment ID:", appointmentIdEdit);
    form->addRow("Patient ID:", patientIdEdit);
    form->addRow("", patientInfoLabel);
    form->addRow("Doctor ID:", doctorIdEdit);
    form->addRow("", doctorInfoLabel);
    form->addRow("Date:", dateEdit);
    form->addRow("Time slot:", timeBox);

    QPushButton *bookButton = new QPushButton("Book Appointment");
    QPushButton *rescheduleButton = new QPushButton("Reschedule");
    QPushButton *cancelButton = new QPushButton("Cancel Appointment");
    QPushButton *clearButton = new QPushButton("Clear Form");
    bookButton->setDefault(true);

    QGridLayout *buttons = new QGridLayout;
    buttons->addWidget(bookButton, 0, 0);
    buttons->addWidget(rescheduleButton, 0, 1);
    buttons->addWidget(cancelButton, 1, 0);
    buttons->addWidget(clearButton, 1, 1);

    QLabel *hint = new QLabel("To reschedule or cancel, click an appointment in the "
                              "table, change the doctor, date or time, then press "
                              "Reschedule (or Cancel Appointment).");
    hint->setWordWrap(true);
    hint->setStyleSheet("color: gray;");

    messageLabel = new QLabel;
    messageLabel->setWordWrap(true);
    messageLabel->setStyleSheet(GOOD_STYLE);

    QVBoxLayout *formColumn = new QVBoxLayout;
    formColumn->addLayout(form);
    formColumn->addLayout(buttons);
    formColumn->addWidget(hint);
    formColumn->addWidget(messageLabel);
    formColumn->addStretch();

    QGroupBox *formBox = new QGroupBox("Appointment Details");
    formBox->setLayout(formColumn);
    formBox->setFixedWidth(340);

    // ---------- Right side: search bar and table ----------
    searchByBox = new QComboBox;
    searchByBox->addItem("Appointment ID", SEARCH_APPOINTMENT_BY_ID);
    searchByBox->addItem("Patient ID", SEARCH_APPOINTMENT_BY_PATIENT_ID);
    searchByBox->addItem("Doctor ID", SEARCH_APPOINTMENT_BY_DOCTOR_ID);
    searchByBox->addItem("Date (YYYY-MM-DD)", SEARCH_APPOINTMENT_BY_DATE);

    searchEdit = new QLineEdit;
    searchEdit->setPlaceholderText("Search appointments...");

    QPushButton *searchButton = new QPushButton("Search");
    QPushButton *showAllButton = new QPushButton("Show All");

    QHBoxLayout *searchRow = new QHBoxLayout;
    searchRow->addWidget(new QLabel("Search by:"));
    searchRow->addWidget(searchByBox);
    searchRow->addWidget(searchEdit, 1);
    searchRow->addWidget(searchButton);
    searchRow->addWidget(showAllButton);

    table = new QTableWidget;
    setUpTable(table, { "ID", "Patient ID", "Patient", "Doctor ID", "Doctor", "Date", "Time" });
    table->setColumnWidth(0, 60);
    table->setColumnWidth(1, 75);
    table->setColumnWidth(2, 150);
    table->setColumnWidth(3, 75);
    table->setColumnWidth(4, 160);
    table->setColumnWidth(5, 95);

    countLabel = new QLabel;
    countLabel->setStyleSheet("color: gray;");

    QVBoxLayout *tableColumn = new QVBoxLayout;
    tableColumn->addLayout(searchRow);
    tableColumn->addWidget(table, 1);
    tableColumn->addWidget(countLabel);

    QHBoxLayout *page = new QHBoxLayout(this);
    page->addWidget(formBox);
    page->addLayout(tableColumn, 1);

    // Names make the widgets easy to find in tests and in Qt's tools
    appointmentIdEdit->setObjectName("appointmentIdEdit");
    patientIdEdit->setObjectName("appointmentPatientIdEdit");
    doctorIdEdit->setObjectName("appointmentDoctorIdEdit");
    dateEdit->setObjectName("appointmentDateEdit");
    timeBox->setObjectName("appointmentTimeBox");
    searchByBox->setObjectName("appointmentSearchByBox");
    searchEdit->setObjectName("appointmentSearchEdit");
    table->setObjectName("appointmentTable");

    // ---------- Connections ----------
    connect(bookButton, &QPushButton::clicked, this, &AppointmentTab::onBook);
    connect(rescheduleButton, &QPushButton::clicked, this, &AppointmentTab::onReschedule);
    connect(cancelButton, &QPushButton::clicked, this, &AppointmentTab::onCancel);
    connect(clearButton, &QPushButton::clicked, this, &AppointmentTab::onClear);
    connect(searchButton, &QPushButton::clicked, this, &AppointmentTab::onSearch);
    connect(searchEdit, &QLineEdit::returnPressed, this, &AppointmentTab::onSearch);
    connect(showAllButton, &QPushButton::clicked, this, &AppointmentTab::onShowAll);
    connect(table, &QTableWidget::cellClicked, this, &AppointmentTab::onRowClicked);

    connect(patientIdEdit, &QLineEdit::textChanged, this, &AppointmentTab::updatePatientInfo);
    connect(doctorIdEdit, &QLineEdit::textChanged, this, &AppointmentTab::updateDoctorInfo);
    connect(doctorIdEdit, &QLineEdit::textChanged, this, &AppointmentTab::updateSlotHints);
    connect(appointmentIdEdit, &QLineEdit::textChanged, this, &AppointmentTab::updateSlotHints);
    connect(dateEdit, &QDateEdit::dateChanged, this, &AppointmentTab::updateSlotHints);

    refreshTable();
    onClear();
}

// ---------------------------------------------------------------------
//  Small helpers
// ---------------------------------------------------------------------

string AppointmentTab::selectedDate() const
{
    return dateEdit->date().toString("yyyy-MM-dd").toStdString();
}

string AppointmentTab::selectedTime() const
{
    return timeBox->currentData().toString().toStdString();
}

string AppointmentTab::today() const
{
    return QDate::currentDate().toString("yyyy-MM-dd").toStdString();
}

void AppointmentTab::showMessage(const QString &text)
{
    messageLabel->setText(text);
}

// ---------------------------------------------------------------------
//  Table
// ---------------------------------------------------------------------

void AppointmentTab::showRows(const int indexes[], int count)
{
    // Copy the indexes and sort them by date, then time (selection sort),
    // so the table reads like a schedule.
    int order[MAX_APPOINTMENTS];
    for (int i = 0; i < count; i++) {
        order[i] = indexes[i];
    }
    for (int i = 0; i < count - 1; i++) {
        int earliest = i;
        for (int j = i + 1; j < count; j++) {
            const Appointment &a = appointments[order[j]];
            const Appointment &b = appointments[order[earliest]];
            if (a.date + a.time < b.date + b.time) {
                earliest = j;
            }
        }
        int temp = order[i];
        order[i] = order[earliest];
        order[earliest] = temp;
    }

    string now = today();
    table->setRowCount(count);
    for (int row = 0; row < count; row++) {
        const Appointment &a = appointments[order[row]];
        setCell(table, row, 0, QString::number(a.id));
        setCell(table, row, 1, QString::number(a.patientId));
        setCell(table, row, 2, toQ(patientNameFor(a.patientId)));
        setCell(table, row, 3, QString::number(a.doctorId));
        setCell(table, row, 4, toQ(doctorNameFor(a.doctorId)));
        setCell(table, row, 5, toQ(a.date));
        setCell(table, row, 6, toQ(a.time));

        // Past appointments are shown in gray
        if (a.date < now) {
            for (int column = 0; column < table->columnCount(); column++) {
                table->item(row, column)->setForeground(Qt::gray);
            }
        }
    }

    if (count == appointmentCount) {
        countLabel->setText(QString("%1 appointment(s)").arg(appointmentCount));
    } else {
        countLabel->setText(QString("Showing %1 of %2 appointment(s)")
                                .arg(count).arg(appointmentCount));
    }
}

void AppointmentTab::refreshTable()
{
    int all[MAX_APPOINTMENTS];
    for (int i = 0; i < appointmentCount; i++) {
        all[i] = i;
    }
    showRows(all, appointmentCount);
}

void AppointmentTab::refreshAll()
{
    refreshTable();
    updatePatientInfo();
    updateDoctorInfo();
    updateSlotHints();
}

// ---------------------------------------------------------------------
//  Live feedback next to the ID boxes
// ---------------------------------------------------------------------

void AppointmentTab::updatePatientInfo()
{
    string text = patientIdEdit->text().toStdString();
    int id;
    if (isBlank(text)) {
        patientInfoLabel->clear();
    } else if (!parseInteger(text, id) || id <= 0) {
        patientInfoLabel->setStyleSheet(BAD_STYLE);
        patientInfoLabel->setText("Not a valid patient ID");
    } else if (findPatientIndex(id) == -1) {
        patientInfoLabel->setStyleSheet(BAD_STYLE);
        patientInfoLabel->setText("No patient with this ID");
    } else {
        const Patient &p = patients[findPatientIndex(id)];
        patientInfoLabel->setStyleSheet(GOOD_STYLE);
        patientInfoLabel->setText(QString("%1, age %2").arg(toQ(p.name)).arg(p.age));
    }
}

void AppointmentTab::updateDoctorInfo()
{
    string text = doctorIdEdit->text().toStdString();
    int id;
    if (isBlank(text)) {
        doctorInfoLabel->clear();
    } else if (!parseInteger(text, id) || id <= 0) {
        doctorInfoLabel->setStyleSheet(BAD_STYLE);
        doctorInfoLabel->setText("Not a valid doctor ID");
    } else if (findDoctorIndex(id) == -1) {
        doctorInfoLabel->setStyleSheet(BAD_STYLE);
        doctorInfoLabel->setText("No doctor with this ID");
    } else {
        const Doctor &d = doctors[findDoctorIndex(id)];
        doctorInfoLabel->setStyleSheet(GOOD_STYLE);
        doctorInfoLabel->setText(QString("%1 (%2)").arg(toQ(d.name)).arg(toQ(d.specialization)));
    }
}

void AppointmentTab::updateSlotHints()
{
    int doctorId = 0;
    bool haveDoctor = parseInteger(doctorIdEdit->text().toStdString(), doctorId) &&
                      findDoctorIndex(doctorId) != -1;

    // The appointment being rescheduled should not block its own slot
    int ignoreId = 0;
    parseInteger(appointmentIdEdit->text().toStdString(), ignoreId);

    string date = selectedDate();
    for (int i = 0; i < timeBox->count(); i++) {
        QString slot = timeBox->itemData(i).toString();
        bool taken = haveDoctor &&
                     findDoctorClash(doctorId, date, slot.toStdString(), ignoreId) != -1;
        timeBox->setItemText(i, taken ? slot + "   (booked)" : slot);
    }
}

// ---------------------------------------------------------------------
//  Buttons
// ---------------------------------------------------------------------

void AppointmentTab::onBook()
{
    messageLabel->clear();
    Appointment a;
    if (!readIdField(this, appointmentIdEdit, "Appointment ID", a.id) ||
        !readIdField(this, patientIdEdit, "Patient ID", a.patientId) ||
        !readIdField(this, doctorIdEdit, "Doctor ID", a.doctorId)) {
        return;
    }
    a.date = selectedDate();
    a.time = selectedTime();

    string error;
    if (!bookAppointment(a, today(), error)) {
        QMessageBox::warning(this, "Cannot Book Appointment", toQ(error));
        return;
    }

    refreshTable();
    onClear();
    showMessage(QString("Appointment %1 booked: %2 with %3 on %4 at %5.")
                    .arg(a.id)
                    .arg(toQ(patientNameFor(a.patientId)))
                    .arg(toQ(doctorNameFor(a.doctorId)))
                    .arg(toQ(a.date))
                    .arg(toQ(a.time)));
    emit appointmentsChanged();
}

void AppointmentTab::onReschedule()
{
    messageLabel->clear();
    int id, doctorId;
    if (!readIdField(this, appointmentIdEdit, "Appointment ID", id)) {
        return;
    }
    int index = findAppointmentIndex(id);
    if (index == -1) {
        QMessageBox::warning(this, "Cannot Reschedule",
                             QString("No appointment with ID %1 exists.").arg(id));
        return;
    }
    if (!readIdField(this, doctorIdEdit, "Doctor ID", doctorId)) {
        return;
    }

    // Rescheduling keeps the same patient
    int typedPatient;
    if (parseInteger(patientIdEdit->text().toStdString(), typedPatient) &&
        typedPatient != appointments[index].patientId) {
        QMessageBox::warning(this, "Cannot Reschedule",
                             "Rescheduling keeps the same patient. To change the patient, "
                             "cancel this appointment and book a new one.");
        return;
    }

    string error;
    if (!rescheduleAppointment(id, doctorId, selectedDate(), selectedTime(), today(), error)) {
        QMessageBox::warning(this, "Cannot Reschedule", toQ(error));
        return;
    }

    refreshAll();
    const Appointment &a = appointments[findAppointmentIndex(id)];
    showMessage(QString("Appointment %1 moved to %2 at %3 with %4.")
                    .arg(id)
                    .arg(toQ(a.date))
                    .arg(toQ(a.time))
                    .arg(toQ(doctorNameFor(a.doctorId))));
    emit appointmentsChanged();
}

void AppointmentTab::onCancel()
{
    messageLabel->clear();
    int id;
    if (!readIdField(this, appointmentIdEdit, "Appointment ID", id)) {
        return;
    }
    int index = findAppointmentIndex(id);
    if (index == -1) {
        QMessageBox::warning(this, "Cannot Cancel",
                             QString("No appointment with ID %1 exists.").arg(id));
        return;
    }

    const Appointment &a = appointments[index];
    QString question = QString("Cancel appointment %1?\n\n%2 with %3\n%4 at %5")
                           .arg(a.id)
                           .arg(toQ(patientNameFor(a.patientId)))
                           .arg(toQ(doctorNameFor(a.doctorId)))
                           .arg(toQ(a.date))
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
    onClear();
    showMessage(QString("Appointment %1 cancelled. The slot is free again.").arg(id));
    emit appointmentsChanged();
}

void AppointmentTab::onClear()
{
    appointmentIdEdit->setText(QString::number(nextAppointmentId()));
    patientIdEdit->clear();
    doctorIdEdit->clear();
    dateEdit->setDate(QDate::currentDate());
    timeBox->setCurrentIndex(0);
    messageLabel->clear();
    table->clearSelection();
    updateSlotHints();
    patientIdEdit->setFocus();
}

void AppointmentTab::onSearch()
{
    string query = searchEdit->text().toStdString();
    int searchBy = searchByBox->currentData().toInt();

    if (isBlank(query)) {
        QMessageBox::warning(this, "Empty Search",
                             "Type what you want to search for, or press Show All.");
        searchEdit->setFocus();
        return;
    }

    int number;
    if (searchBy == SEARCH_APPOINTMENT_BY_DATE) {
        if (!isValidDate(trim(query))) {
            QMessageBox::warning(this, "Invalid Search",
                                 "Enter a real date written as YYYY-MM-DD, e.g. 2026-12-14.");
            searchEdit->setFocus();
            return;
        }
    } else if (!parseInteger(query, number) || number <= 0) {
        QMessageBox::warning(this, "Invalid Search",
                             "IDs are whole numbers greater than zero.");
        searchEdit->setFocus();
        return;
    }

    int results[MAX_APPOINTMENTS];
    int found = searchAppointments(searchBy, query, results);
    if (found == 0) {
        QMessageBox::information(this, "No Results",
                                 QString("No appointment matches \"%1\".").arg(toQ(trim(query))));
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
void AppointmentTab::onRowClicked(int row, int)
{
    QTableWidgetItem *idItem = table->item(row, 0);
    if (idItem == nullptr) {
        return;
    }
    int index = findAppointmentIndex(idItem->text().toInt());
    if (index == -1) {
        return;
    }

    const Appointment &a = appointments[index];
    appointmentIdEdit->setText(QString::number(a.id));
    patientIdEdit->setText(QString::number(a.patientId));
    doctorIdEdit->setText(QString::number(a.doctorId));
    dateEdit->setDate(QDate::fromString(toQ(a.date), "yyyy-MM-dd"));

    // Times loaded from the file might not be one of the standard slots
    int slot = timeBox->findData(toQ(a.time));
    if (slot == -1) {
        timeBox->addItem(toQ(a.time), toQ(a.time));
        slot = timeBox->count() - 1;
    }
    timeBox->setCurrentIndex(slot);

    messageLabel->clear();
    updateSlotHints();
}
