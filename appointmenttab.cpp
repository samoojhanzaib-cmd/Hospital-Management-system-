#include "appointmenttab.h"

#include <QColor>
#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QFormLayout>
#include <QGridLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMessageBox>
#include <QPushButton>
#include <QStackedWidget>
#include <QTableWidget>
#include <QVBoxLayout>

#include "appointments.h"
#include "database.h"
#include "uihelpers.h"

// Table columns
static const int COL_ID = 0;
static const int COL_PATIENT = 1;
static const int COL_DOCTOR = 2;
static const int COL_DATE = 3;
static const int COL_TIME = 4;
static const int COL_STATUS = 5;

// "2026-12-14" -> "Mon 14 Dec 2026"
static QString friendlyDate(const string &date)
{
    QDate d = QDate::fromString(toQ(date), "yyyy-MM-dd");
    return d.isValid() ? QLocale(QLocale::English).toString(d, "ddd d MMM yyyy") : toQ(date);
}

AppointmentTab::AppointmentTab(QWidget *parent)
    : QWidget(parent)
    , editingId(0)
{
    QHBoxLayout *page = new QHBoxLayout(this);
    page->setContentsMargins(16, 16, 16, 16);
    page->setSpacing(16);
    page->addWidget(buildFormBox());
    page->addWidget(buildListBox(), 1);

    refreshTable();
    onClear();
}

// ---------------------------------------------------------------------
//  Layout
// ---------------------------------------------------------------------

QWidget *AppointmentTab::buildFormBox()
{
    QFrame *card = makeCard();
    formTitle = makeLabel("New appointment", "sectionTitle");

    appointmentIdEdit = new QLineEdit;
    appointmentIdEdit->setObjectName("appointmentIdEdit");

    patientIdEdit = new QLineEdit;
    patientIdEdit->setObjectName("appointmentPatientIdEdit");
    patientIdEdit->setPlaceholderText("e.g. 1");
    patientInfoLabel = makeLabel("", "info");

    doctorIdEdit = new QLineEdit;
    doctorIdEdit->setObjectName("appointmentDoctorIdEdit");
    doctorIdEdit->setPlaceholderText("e.g. 101");
    doctorInfoLabel = makeLabel("", "info");

    dateEdit = new QDateEdit;
    dateEdit->setObjectName("appointmentDateEdit");
    dateEdit->setDisplayFormat("yyyy-MM-dd");
    dateEdit->setCalendarPopup(true);

    // Half-hour slots from 09:00 to 16:30. The real time is kept in the
    // item's data, so the visible text can say "(booked)" without breaking it.
    timeBox = new QComboBox;
    timeBox->setObjectName("appointmentTimeBox");
    for (int hour = 9; hour <= 16; hour++) {
        for (int minute = 0; minute <= 30; minute += 30) {
            QString slot = QString("%1:%2").arg(hour, 2, 10, QChar('0'))
                                           .arg(minute, 2, 10, QChar('0'));
            timeBox->addItem(slot, slot);
        }
    }

    QFormLayout *form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setVerticalSpacing(8);
    form->addRow("Appointment ID:", appointmentIdEdit);
    form->addRow("Patient ID:", patientIdEdit);
    form->addRow("", patientInfoLabel);
    form->addRow("Doctor ID:", doctorIdEdit);
    form->addRow("", doctorInfoLabel);
    form->addRow("Date:", dateEdit);
    form->addRow("Time:", timeBox);

    QPushButton *bookButton = makeButton("Book Appointment", "primary");
    QPushButton *rescheduleButton = makeButton("Reschedule");
    QPushButton *cancelButton = makeButton("Cancel Appointment", "danger");
    QPushButton *clearButton = makeButton("Clear / New");
    bookButton->setDefault(true);
    bookButton->setToolTip("Book the patient with the doctor at this date and time");
    rescheduleButton->setToolTip("Move this appointment to the chosen doctor, date and time");
    cancelButton->setToolTip("Cancel this appointment and free its slot");
    clearButton->setToolTip("Empty the form to book a new appointment");

    QGridLayout *buttons = new QGridLayout;
    buttons->setSpacing(6);
    buttons->addWidget(bookButton, 0, 0);
    buttons->addWidget(rescheduleButton, 0, 1);
    buttons->addWidget(cancelButton, 1, 0);
    buttons->addWidget(clearButton, 1, 1);

    QLabel *hint = makeLabel("Click an appointment in the list to reschedule or cancel it.", "hint");
    hint->setWordWrap(true);

    feedbackLabel = makeLabel("", "feedback");
    feedbackLabel->setWordWrap(true);

    QVBoxLayout *layout = new QVBoxLayout(card);
    layout->setContentsMargins(16, 14, 16, 16);
    layout->setSpacing(12);
    layout->addWidget(formTitle);
    layout->addLayout(form);
    layout->addLayout(buttons);
    layout->addWidget(hint);
    layout->addWidget(feedbackLabel);

    // The card keeps its natural height; the empty space goes below it
    QWidget *column = new QWidget;
    column->setFixedWidth(360);
    QVBoxLayout *columnLayout = new QVBoxLayout(column);
    columnLayout->setContentsMargins(0, 0, 0, 0);
    columnLayout->addWidget(card);
    columnLayout->addStretch(1);

    connect(bookButton, &QPushButton::clicked, this, &AppointmentTab::onBook);
    connect(rescheduleButton, &QPushButton::clicked, this, &AppointmentTab::onReschedule);
    connect(cancelButton, &QPushButton::clicked, this, &AppointmentTab::onCancel);
    connect(clearButton, &QPushButton::clicked, this, &AppointmentTab::onClear);
    connect(patientIdEdit, &QLineEdit::textChanged, this, &AppointmentTab::updatePatientInfo);
    connect(doctorIdEdit, &QLineEdit::textChanged, this, &AppointmentTab::updateDoctorInfo);
    connect(doctorIdEdit, &QLineEdit::textChanged, this, &AppointmentTab::updateSlotHints);
    connect(appointmentIdEdit, &QLineEdit::textChanged, this, &AppointmentTab::updateSlotHints);
    connect(dateEdit, &QDateEdit::dateChanged, this, &AppointmentTab::updateSlotHints);
    return column;
}

QWidget *AppointmentTab::buildListBox()
{
    QFrame *card = makeCard();

    // ---------- Search row ----------
    searchByBox = new QComboBox;
    searchByBox->setObjectName("appointmentSearchByBox");
    searchByBox->addItem("Appointment ID", SEARCH_APPOINTMENT_BY_ID);
    searchByBox->addItem("Patient ID", SEARCH_APPOINTMENT_BY_PATIENT_ID);
    searchByBox->addItem("Doctor ID", SEARCH_APPOINTMENT_BY_DOCTOR_ID);
    searchByBox->addItem("Date", SEARCH_APPOINTMENT_BY_DATE);

    searchEdit = new QLineEdit;
    searchEdit->setObjectName("appointmentSearchEdit");
    searchEdit->setClearButtonEnabled(true);

    QPushButton *searchButton = makeButton("Search");
    QPushButton *showAllButton = makeButton("Show all");

    QHBoxLayout *searchRow = new QHBoxLayout;
    searchRow->setSpacing(6);
    searchRow->addWidget(new QLabel("Search by:"));
    searchRow->addWidget(searchByBox);
    searchRow->addWidget(searchEdit, 1);
    searchRow->addWidget(searchButton);
    searchRow->addWidget(showAllButton);

    // ---------- Table ----------
    table = new QTableWidget;
    table->setObjectName("appointmentTable");
    setUpTable(table, { "ID", "Patient", "Doctor", "Date", "Time", "Status" });
    QHeaderView *header = table->horizontalHeader();
    header->setStretchLastSection(false);
    header->setSectionResizeMode(COL_ID, QHeaderView::Fixed);
    header->setSectionResizeMode(COL_PATIENT, QHeaderView::Stretch);
    header->setSectionResizeMode(COL_DOCTOR, QHeaderView::Stretch);
    header->setSectionResizeMode(COL_DATE, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(COL_TIME, QHeaderView::Fixed);
    header->setSectionResizeMode(COL_STATUS, QHeaderView::Fixed);
    table->setColumnWidth(COL_ID, 60);
    table->setColumnWidth(COL_TIME, 60);
    table->setColumnWidth(COL_STATUS, 100);

    // Shown instead of the table when there are no appointments at all
    QLabel *empty = makeLabel("No appointments booked yet.", "hint");
    empty->setAlignment(Qt::AlignCenter);

    tableStack = new QStackedWidget;
    tableStack->addWidget(table);
    tableStack->addWidget(empty);

    countLabel = makeLabel("", "hint");

    QVBoxLayout *layout = new QVBoxLayout(card);
    layout->setContentsMargins(16, 14, 16, 12);
    layout->setSpacing(10);
    layout->addWidget(makeLabel("Appointments", "sectionTitle"));
    layout->addLayout(searchRow);
    layout->addWidget(tableStack, 1);
    layout->addWidget(countLabel);

    connect(searchButton, &QPushButton::clicked, this, &AppointmentTab::onSearch);
    connect(searchEdit, &QLineEdit::returnPressed, this, &AppointmentTab::onSearch);
    connect(showAllButton, &QPushButton::clicked, this, &AppointmentTab::onShowAll);
    connect(table, &QTableWidget::cellClicked, this, &AppointmentTab::onRowClicked);
    connect(searchByBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &AppointmentTab::onSearchModeChanged);
    onSearchModeChanged(0);
    return card;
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

void AppointmentTab::showFeedback(const QString &text)
{
    feedbackLabel->setText(text);
    setTone(feedbackLabel, "success");
}

// Switches the form between "booking new" and "editing appointment N"
void AppointmentTab::setEditing(int appointmentId)
{
    editingId = appointmentId;
    if (appointmentId == 0) {
        formTitle->setText("New appointment");
        table->clearSelection();
    } else {
        formTitle->setText(QString("Edit appointment #%1").arg(appointmentId));
        selectRowWithId(table, appointmentId);
    }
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

        QString status;
        QColor statusColor;
        if (a.date == now) {
            status = "Today";
            statusColor = QColor("#A16207");
        } else if (a.date > now) {
            status = "Upcoming";
            statusColor = QColor("#15803D");
        } else {
            status = "Past";
            statusColor = QColor("#6B7280");
        }

        setCell(table, row, COL_ID, QString::number(a.id));
        setCell(table, row, COL_PATIENT,
                QString("%1 (#%2)").arg(toQ(patientNameFor(a.patientId))).arg(a.patientId));
        QTableWidgetItem *doctorItem = setCell(table, row, COL_DOCTOR,
                QString("%1 (#%2)").arg(toQ(doctorNameFor(a.doctorId))).arg(a.doctorId));
        int doctorIndex = findDoctorIndex(a.doctorId);
        if (doctorIndex != -1) {
            doctorItem->setToolTip(toQ(doctors[doctorIndex].specialization));
        }
        setCell(table, row, COL_DATE, friendlyDate(a.date));
        setCell(table, row, COL_TIME, toQ(a.time));
        QTableWidgetItem *statusItem = setCell(table, row, COL_STATUS, status);
        statusItem->setForeground(statusColor);

        // Past appointments are shown in grey
        if (status == "Past") {
            for (int column = COL_ID; column <= COL_TIME; column++) {
                table->item(row, column)->setForeground(QColor("#6B7280"));
            }
        }
    }

    tableStack->setCurrentIndex(appointmentCount == 0 ? 1 : 0);
    if (count == appointmentCount) {
        countLabel->setText(QString("%1 appointment(s)").arg(appointmentCount));
    } else {
        countLabel->setText(QString("Showing %1 of %2 appointment(s)").arg(count).arg(appointmentCount));
    }

    if (editingId != 0) {
        selectRowWithId(table, editingId);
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
    // The appointment being edited may have been removed (for example when
    // its doctor was deleted)
    if (editingId != 0 && findAppointmentIndex(editingId) == -1) {
        onClear();
    }
    refreshTable();
    updatePatientInfo();
    updateDoctorInfo();
    updateSlotHints();
}

// ---------------------------------------------------------------------
//  Live feedback under the ID boxes
// ---------------------------------------------------------------------

void AppointmentTab::updatePatientInfo()
{
    string text = patientIdEdit->text().toStdString();
    int id;
    if (isBlank(text)) {
        patientInfoLabel->setText("");
        setTone(patientInfoLabel, "neutral");
    } else if (!parseInteger(text, id) || id <= 0) {
        patientInfoLabel->setText("Not a valid patient ID");
        setTone(patientInfoLabel, "danger");
    } else if (findPatientIndex(id) == -1) {
        patientInfoLabel->setText("No patient with this ID");
        setTone(patientInfoLabel, "danger");
    } else {
        const Patient &p = patients[findPatientIndex(id)];
        patientInfoLabel->setText(QString("%1, age %2").arg(toQ(p.name)).arg(p.age));
        setTone(patientInfoLabel, "success");
    }
}

void AppointmentTab::updateDoctorInfo()
{
    string text = doctorIdEdit->text().toStdString();
    int id;
    if (isBlank(text)) {
        doctorInfoLabel->setText("");
        setTone(doctorInfoLabel, "neutral");
    } else if (!parseInteger(text, id) || id <= 0) {
        doctorInfoLabel->setText("Not a valid doctor ID");
        setTone(doctorInfoLabel, "danger");
    } else if (findDoctorIndex(id) == -1) {
        doctorInfoLabel->setText("No doctor with this ID");
        setTone(doctorInfoLabel, "danger");
    } else {
        const Doctor &d = doctors[findDoctorIndex(id)];
        doctorInfoLabel->setText(QString("%1 (%2)").arg(toQ(d.name)).arg(toQ(d.specialization)));
        setTone(doctorInfoLabel, "success");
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
    feedbackLabel->clear();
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

    onClear();
    refreshTable();
    QString summary = QString("%1 with %2 on %3 at %4")
                          .arg(toQ(patientNameFor(a.patientId)))
                          .arg(toQ(doctorNameFor(a.doctorId)))
                          .arg(friendlyDate(a.date))
                          .arg(toQ(a.time));
    showFeedback("Booked: " + summary + ".");
    emit statusMessage(QString("Appointment %1 booked (%2) and saved.").arg(a.id).arg(summary));
    emit appointmentsChanged();
}

void AppointmentTab::onReschedule()
{
    feedbackLabel->clear();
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

    editingId = id;
    refreshAll();
    setEditing(id);
    const Appointment &a = appointments[findAppointmentIndex(id)];
    QString summary = QString("%1 at %2 with %3")
                          .arg(friendlyDate(a.date))
                          .arg(toQ(a.time))
                          .arg(toQ(doctorNameFor(a.doctorId)));
    showFeedback("Moved to " + summary + ".");
    emit statusMessage(QString("Appointment %1 rescheduled to %2 and saved.").arg(id).arg(summary));
    emit appointmentsChanged();
}

void AppointmentTab::onCancel()
{
    feedbackLabel->clear();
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

    onClear();
    refreshTable();
    showFeedback(QString("Appointment %1 cancelled. The slot is free again.").arg(id));
    emit statusMessage(QString("Appointment %1 cancelled and saved.").arg(id));
    emit appointmentsChanged();
}

void AppointmentTab::onClear()
{
    editingId = 0;
    appointmentIdEdit->setText(QString::number(nextAppointmentId()));
    patientIdEdit->clear();
    doctorIdEdit->clear();
    dateEdit->setDate(QDate::currentDate());
    timeBox->setCurrentIndex(0);
    feedbackLabel->clear();
    setEditing(0);
    updatePatientInfo();
    updateDoctorInfo();
    updateSlotHints();
    patientIdEdit->setFocus();
}

// ---------------------------------------------------------------------
//  Search
// ---------------------------------------------------------------------

void AppointmentTab::onSearchModeChanged(int)
{
    int searchBy = searchByBox->currentData().toInt();
    if (searchBy == SEARCH_APPOINTMENT_BY_DATE) {
        searchEdit->setPlaceholderText("Date as YYYY-MM-DD, e.g. 2026-12-14");
    } else if (searchBy == SEARCH_APPOINTMENT_BY_PATIENT_ID) {
        searchEdit->setPlaceholderText("Patient ID, e.g. 1");
    } else if (searchBy == SEARCH_APPOINTMENT_BY_DOCTOR_ID) {
        searchEdit->setPlaceholderText("Doctor ID, e.g. 101");
    } else {
        searchEdit->setPlaceholderText("Appointment ID, e.g. 1001");
    }
}

void AppointmentTab::onSearch()
{
    string query = searchEdit->text().toStdString();
    int searchBy = searchByBox->currentData().toInt();

    if (isBlank(query)) {
        QMessageBox::warning(this, "Empty Search",
                             "Type what you want to search for, or press Show all.");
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
    emit statusMessage(QString("%1 appointment(s) match \"%2\".").arg(found).arg(toQ(trim(query))));
}

void AppointmentTab::onShowAll()
{
    searchEdit->clear();
    refreshTable();
}

// Clicking a row copies that appointment into the form
void AppointmentTab::onRowClicked(int row, int)
{
    QTableWidgetItem *idItem = table->item(row, COL_ID);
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

    feedbackLabel->clear();
    setEditing(a.id);
    updateSlotHints();
}
