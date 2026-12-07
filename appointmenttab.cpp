#include "appointmenttab.h"

#include <QColor>
#include <QComboBox>
#include <QDate>
#include <QDateEdit>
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

// Adds "Label" above a field (and an optional hint line under it)
static void addField(QVBoxLayout *layout, const QString &label, QWidget *field,
                     QLabel *below = nullptr)
{
    QVBoxLayout *pair = new QVBoxLayout;
    pair->setSpacing(5);
    pair->addWidget(makeLabel(label, "fieldLabel"));
    pair->addWidget(field);
    if (below != nullptr) {
        pair->addWidget(below);
    }
    layout->addLayout(pair);
}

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
    page->setContentsMargins(22, 20, 22, 20);
    page->setSpacing(18);
    page->addWidget(buildFormCard());
    page->addWidget(buildScheduleCard(), 1);

    refreshTable();
    onClear();
}

// ---------------------------------------------------------------------
//  Layout
// ---------------------------------------------------------------------

QWidget *AppointmentTab::buildFormCard()
{
    QFrame *card = makeCard();
    card->setFixedWidth(372);

    modeBadge = makeLabel("NEW", "badge");
    QHBoxLayout *titleRow = new QHBoxLayout;
    titleRow->addWidget(makeLabel("Appointment", "cardTitle"));
    titleRow->addStretch(1);
    titleRow->addWidget(modeBadge);

    QLabel *subtitle = makeLabel("Book a new appointment, or click one in the schedule "
                                 "to reschedule or cancel it.", "cardSubtitle");
    subtitle->setWordWrap(true);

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

    // Date and time side by side
    QVBoxLayout *dateColumn = new QVBoxLayout;
    dateColumn->setSpacing(5);
    dateColumn->addWidget(makeLabel("Date", "fieldLabel"));
    dateColumn->addWidget(dateEdit);
    QVBoxLayout *timeColumn = new QVBoxLayout;
    timeColumn->setSpacing(5);
    timeColumn->addWidget(makeLabel("Time slot", "fieldLabel"));
    timeColumn->addWidget(timeBox);
    QHBoxLayout *whenRow = new QHBoxLayout;
    whenRow->setSpacing(10);
    whenRow->addLayout(dateColumn, 1);
    whenRow->addLayout(timeColumn, 1);

    QPushButton *bookButton = makeButton("Book Appointment", "primary");
    QPushButton *rescheduleButton = makeButton("Reschedule", "secondary");
    QPushButton *cancelButton = makeButton("Cancel Appointment", "danger");
    QPushButton *clearButton = makeButton("Clear / New", "ghost");
    bookButton->setDefault(true);
    bookButton->setToolTip("Book the patient with the doctor at this date and time");
    rescheduleButton->setToolTip("Move this appointment to the chosen doctor, date and time");
    cancelButton->setToolTip("Cancel this appointment and free its slot");
    clearButton->setToolTip("Empty the form to book a new appointment");

    QHBoxLayout *editRow = new QHBoxLayout;
    editRow->setSpacing(8);
    editRow->addWidget(rescheduleButton);
    editRow->addWidget(cancelButton);

    feedbackLabel = makeLabel("", "feedback");
    feedbackLabel->setWordWrap(true);

    QVBoxLayout *layout = new QVBoxLayout(card);
    layout->setContentsMargins(20, 18, 20, 18);
    layout->setSpacing(12);
    layout->addLayout(titleRow);
    layout->addWidget(subtitle);
    layout->addWidget(makeDivider());
    addField(layout, "Appointment ID", appointmentIdEdit);
    addField(layout, "Patient ID", patientIdEdit, patientInfoLabel);
    addField(layout, "Doctor ID", doctorIdEdit, doctorInfoLabel);
    layout->addLayout(whenRow);
    layout->addSpacing(4);
    layout->addWidget(bookButton);
    layout->addLayout(editRow);
    layout->addWidget(clearButton);
    layout->addWidget(feedbackLabel);
    layout->addStretch(1);

    connect(bookButton, &QPushButton::clicked, this, &AppointmentTab::onBook);
    connect(rescheduleButton, &QPushButton::clicked, this, &AppointmentTab::onReschedule);
    connect(cancelButton, &QPushButton::clicked, this, &AppointmentTab::onCancel);
    connect(clearButton, &QPushButton::clicked, this, &AppointmentTab::onClear);
    connect(patientIdEdit, &QLineEdit::textChanged, this, &AppointmentTab::updatePatientInfo);
    connect(doctorIdEdit, &QLineEdit::textChanged, this, &AppointmentTab::updateDoctorInfo);
    connect(doctorIdEdit, &QLineEdit::textChanged, this, &AppointmentTab::updateSlotHints);
    connect(appointmentIdEdit, &QLineEdit::textChanged, this, &AppointmentTab::updateSlotHints);
    connect(dateEdit, &QDateEdit::dateChanged, this, &AppointmentTab::updateSlotHints);
    return card;
}

QWidget *AppointmentTab::buildScheduleCard()
{
    QFrame *card = makeCard();

    countLabel = makeLabel("", "cardSubtitle");
    QHBoxLayout *titleRow = new QHBoxLayout;
    titleRow->addWidget(makeLabel("Appointment schedule", "cardTitle"));
    titleRow->addStretch(1);
    titleRow->addWidget(countLabel);

    // ---------- Search strip ----------
    searchByBox = new QComboBox;
    searchByBox->setObjectName("appointmentSearchByBox");
    searchByBox->addItem("Appointment ID", SEARCH_APPOINTMENT_BY_ID);
    searchByBox->addItem("Patient ID", SEARCH_APPOINTMENT_BY_PATIENT_ID);
    searchByBox->addItem("Doctor ID", SEARCH_APPOINTMENT_BY_DOCTOR_ID);
    searchByBox->addItem("Date", SEARCH_APPOINTMENT_BY_DATE);
    searchByBox->setFixedWidth(170);

    searchEdit = new QLineEdit;
    searchEdit->setObjectName("appointmentSearchEdit");
    searchEdit->setClearButtonEnabled(true);

    QPushButton *searchButton = makeButton("Search", "secondary");
    QPushButton *showAllButton = makeButton("Show all", "ghost");

    QHBoxLayout *searchRow = new QHBoxLayout;
    searchRow->setSpacing(8);
    searchRow->addWidget(searchByBox);
    searchRow->addWidget(searchEdit, 1);
    searchRow->addWidget(searchButton);
    searchRow->addWidget(showAllButton);

    // ---------- Table ----------
    table = new QTableWidget;
    table->setObjectName("appointmentTable");
    setUpTable(table, { "ID", "PATIENT", "DOCTOR", "DATE", "TIME", "STATUS" });
    QHeaderView *header = table->horizontalHeader();
    header->setStretchLastSection(false);
    header->setSectionResizeMode(COL_ID, QHeaderView::Fixed);
    header->setSectionResizeMode(COL_PATIENT, QHeaderView::Stretch);
    header->setSectionResizeMode(COL_DOCTOR, QHeaderView::Stretch);
    header->setSectionResizeMode(COL_DATE, QHeaderView::Fixed);
    header->setSectionResizeMode(COL_TIME, QHeaderView::Fixed);
    header->setSectionResizeMode(COL_STATUS, QHeaderView::Fixed);
    table->setColumnWidth(COL_ID, 72);
    table->setColumnWidth(COL_DATE, 140);
    table->setColumnWidth(COL_TIME, 76);
    table->setColumnWidth(COL_STATUS, 104);

    // Shown instead of the table when there are no appointments at all
    QWidget *empty = new QWidget;
    QVBoxLayout *emptyLayout = new QVBoxLayout(empty);
    emptyLayout->addStretch(1);
    QLabel *emptyTitle = makeLabel("No appointments booked", "emptyTitle");
    QLabel *emptyText = makeLabel("Book one with the form on the left.", "emptyText");
    emptyTitle->setAlignment(Qt::AlignCenter);
    emptyText->setAlignment(Qt::AlignCenter);
    emptyLayout->addWidget(emptyTitle);
    emptyLayout->addWidget(emptyText);
    emptyLayout->addStretch(1);

    tableStack = new QStackedWidget;
    tableStack->addWidget(table);
    tableStack->addWidget(empty);

    QVBoxLayout *layout = new QVBoxLayout(card);
    layout->setContentsMargins(20, 18, 20, 12);
    layout->setSpacing(14);
    layout->addLayout(titleRow);
    layout->addLayout(searchRow);
    layout->addWidget(tableStack, 1);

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
        modeBadge->setText("NEW");
        setTone(modeBadge, "");
        table->clearSelection();
    } else {
        modeBadge->setText(QString("EDITING  #%1").arg(appointmentId));
        setTone(modeBadge, "warning");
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
            statusColor = QColor("#A15C07");
        } else if (a.date > now) {
            status = "Upcoming";
            statusColor = QColor("#17804A");
        } else {
            status = "Past";
            statusColor = QColor("#8592A3");
        }

        setCell(table, row, COL_ID, QString::number(a.id));
        setCell(table, row, COL_PATIENT,
                QString("%1  (#%2)").arg(toQ(patientNameFor(a.patientId))).arg(a.patientId));
        QTableWidgetItem *doctorItem = setCell(table, row, COL_DOCTOR,
                QString("%1  (#%2)").arg(toQ(doctorNameFor(a.doctorId))).arg(a.doctorId));
        int doctorIndex = findDoctorIndex(a.doctorId);
        if (doctorIndex != -1) {
            doctorItem->setToolTip(toQ(doctors[doctorIndex].specialization));
        }
        setCell(table, row, COL_DATE, friendlyDate(a.date));
        setCell(table, row, COL_TIME, toQ(a.time));
        QTableWidgetItem *statusItem = setCell(table, row, COL_STATUS, "●  " + status);
        statusItem->setForeground(statusColor);

        // Past appointments fade into the background
        QColor idColor = status == "Past" ? QColor("#A9B3C1") : QColor("#8592A3");
        table->item(row, COL_ID)->setForeground(idColor);
        if (status == "Past") {
            for (int column = COL_PATIENT; column <= COL_TIME; column++) {
                table->item(row, column)->setForeground(QColor("#8592A3"));
            }
        }
    }

    tableStack->setCurrentIndex(appointmentCount == 0 ? 1 : 0);
    if (count == appointmentCount) {
        countLabel->setText(QString("%1 appointment%2").arg(appointmentCount)
                                .arg(appointmentCount == 1 ? "" : "s"));
    } else {
        countLabel->setText(QString("Showing %1 of %2").arg(count).arg(appointmentCount));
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
        patientInfoLabel->setText("Type a patient ID to look them up.");
        setTone(patientInfoLabel, "neutral");
    } else if (!parseInteger(text, id) || id <= 0) {
        patientInfoLabel->setText("Not a valid patient ID");
        setTone(patientInfoLabel, "danger");
    } else if (findPatientIndex(id) == -1) {
        patientInfoLabel->setText("No patient with this ID");
        setTone(patientInfoLabel, "danger");
    } else {
        const Patient &p = patients[findPatientIndex(id)];
        patientInfoLabel->setText(QString("✓  %1, age %2").arg(toQ(p.name)).arg(p.age));
        setTone(patientInfoLabel, "success");
    }
}

void AppointmentTab::updateDoctorInfo()
{
    string text = doctorIdEdit->text().toStdString();
    int id;
    if (isBlank(text)) {
        doctorInfoLabel->setText("Type a doctor ID to look them up.");
        setTone(doctorInfoLabel, "neutral");
    } else if (!parseInteger(text, id) || id <= 0) {
        doctorInfoLabel->setText("Not a valid doctor ID");
        setTone(doctorInfoLabel, "danger");
    } else if (findDoctorIndex(id) == -1) {
        doctorInfoLabel->setText("No doctor with this ID");
        setTone(doctorInfoLabel, "danger");
    } else {
        const Doctor &d = doctors[findDoctorIndex(id)];
        doctorInfoLabel->setText(QString("✓  %1 · %2").arg(toQ(d.name)).arg(toQ(d.specialization)));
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
