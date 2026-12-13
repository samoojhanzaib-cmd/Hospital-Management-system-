#include "patientportal.h"

#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QFormLayout>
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
static const int COL_DOCTOR = 1;
static const int COL_SPECIALIZATION = 2;
static const int COL_DATE = 3;
static const int COL_TIME = 4;
static const int COL_STATUS = 5;

PatientPortal::PatientPortal(int patientId, QWidget *parent)
    : QMainWindow(parent)
    , patientId(patientId)
{
    setWindowTitle("Patient Portal - Hospital Management System");
    setMinimumSize(980, 620);
    resize(1200, 740);

    const Patient &me = patients[findPatientIndex(patientId)];

    QPushButton *logoutButton = makeButton("Log Out");
    QLabel *who = makeLabel(QString("%1 (Patient #%2)").arg(toQ(me.name)).arg(me.id), "summary");

    // Left: details and booking. Right: my appointments.
    QWidget *leftColumn = new QWidget;
    leftColumn->setFixedWidth(340);
    QVBoxLayout *leftLayout = new QVBoxLayout(leftColumn);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    leftLayout->setSpacing(16);
    leftLayout->addWidget(buildDetailsCard());
    leftLayout->addWidget(buildBookingCard());
    leftLayout->addStretch(1);

    QHBoxLayout *page = new QHBoxLayout;
    page->setContentsMargins(16, 16, 16, 16);
    page->setSpacing(16);
    page->addWidget(leftColumn);
    page->addWidget(buildListCard(), 1);

    QWidget *central = new QWidget;
    QVBoxLayout *centralLayout = new QVBoxLayout(central);
    centralLayout->setContentsMargins(0, 0, 0, 0);
    centralLayout->setSpacing(0);
    centralLayout->addWidget(makeTopBar("Patient portal", who, logoutButton));
    centralLayout->addLayout(page, 1);
    setCentralWidget(central);
    statusBar()->setSizeGripEnabled(false);

    connect(logoutButton, &QPushButton::clicked, this, &PatientPortal::logoutRequested);

    refreshTable();
    updateSlotHints();
    statusBar()->showMessage(QString("Welcome, %1.").arg(toQ(me.name)));
}

// ---------------------------------------------------------------------
//  Layout
// ---------------------------------------------------------------------

QWidget *PatientPortal::buildDetailsCard()
{
    const Patient &me = patients[findPatientIndex(patientId)];

    QFormLayout *form = new QFormLayout;
    form->setVerticalSpacing(6);
    form->addRow("Name:", new QLabel(toQ(me.name)));
    form->addRow("Age:", new QLabel(QString::number(me.age)));
    form->addRow("Disease:", new QLabel(toQ(me.disease)));

    QFrame *card = makeCard();
    QVBoxLayout *layout = new QVBoxLayout(card);
    layout->setContentsMargins(16, 14, 16, 16);
    layout->setSpacing(10);
    layout->addWidget(makeLabel("My details", "sectionTitle"));
    layout->addLayout(form);
    return card;
}

QWidget *PatientPortal::buildBookingCard()
{
    doctorBox = new QComboBox;
    doctorBox->setObjectName("portalDoctorBox");
    for (int i = 0; i < doctorCount; i++) {
        doctorBox->addItem(QString("%1 - %2").arg(toQ(doctors[i].name))
                                              .arg(toQ(doctors[i].specialization)),
                           doctors[i].id);
    }

    dateEdit = new QDateEdit;
    dateEdit->setObjectName("portalDateEdit");
    dateEdit->setDisplayFormat("yyyy-MM-dd");
    dateEdit->setCalendarPopup(true);
    dateEdit->setMinimumDate(QDate::currentDate());   // no booking in the past
    dateEdit->setDate(QDate::currentDate().addDays(1));

    // Half-hour slots from 09:00 to 16:30; the real time is kept in the data
    timeBox = new QComboBox;
    timeBox->setObjectName("portalTimeBox");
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
    form->addRow("Doctor:", doctorBox);
    form->addRow("Date:", dateEdit);
    form->addRow("Time:", timeBox);

    QPushButton *bookButton = makeButton("Book Appointment", "primary");
    bookButton->setDefault(true);

    QLabel *hint = makeLabel("Times marked (booked) are already taken.", "hint");
    hint->setWordWrap(true);

    feedbackLabel = makeLabel("", "feedback");
    feedbackLabel->setWordWrap(true);

    QFrame *card = makeCard();
    QVBoxLayout *layout = new QVBoxLayout(card);
    layout->setContentsMargins(16, 14, 16, 16);
    layout->setSpacing(12);
    layout->addWidget(makeLabel("Book an appointment", "sectionTitle"));
    layout->addLayout(form);
    layout->addWidget(bookButton);
    layout->addWidget(hint);
    layout->addWidget(feedbackLabel);

    connect(bookButton, &QPushButton::clicked, this, &PatientPortal::onBook);
    connect(doctorBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &PatientPortal::updateSlotHints);
    connect(dateEdit, &QDateEdit::dateChanged, this, &PatientPortal::updateSlotHints);
    return card;
}

QWidget *PatientPortal::buildListCard()
{
    table = new QTableWidget;
    table->setObjectName("portalAppointmentTable");
    setUpTable(table, { "ID", "Doctor", "Specialization", "Date", "Time", "Status" });
    QHeaderView *header = table->horizontalHeader();
    header->setStretchLastSection(false);
    header->setSectionResizeMode(COL_ID, QHeaderView::Fixed);
    header->setSectionResizeMode(COL_DOCTOR, QHeaderView::Stretch);
    header->setSectionResizeMode(COL_SPECIALIZATION, QHeaderView::Stretch);
    header->setSectionResizeMode(COL_DATE, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(COL_TIME, QHeaderView::Fixed);
    header->setSectionResizeMode(COL_STATUS, QHeaderView::Fixed);
    table->setColumnWidth(COL_ID, 60);
    table->setColumnWidth(COL_TIME, 60);
    table->setColumnWidth(COL_STATUS, 100);

    QLabel *empty = makeLabel("You have no appointments yet. Book one with the form on the left.", "hint");
    empty->setAlignment(Qt::AlignCenter);

    tableStack = new QStackedWidget;
    tableStack->addWidget(table);
    tableStack->addWidget(empty);

    countLabel = makeLabel("", "hint");
    QPushButton *cancelButton = makeButton("Cancel Appointment", "danger");

    QHBoxLayout *bottomRow = new QHBoxLayout;
    bottomRow->addWidget(countLabel);
    bottomRow->addStretch(1);
    bottomRow->addWidget(cancelButton);

    QFrame *card = makeCard();
    QVBoxLayout *layout = new QVBoxLayout(card);
    layout->setContentsMargins(16, 14, 16, 12);
    layout->setSpacing(10);
    layout->addWidget(makeLabel("My appointments", "sectionTitle"));
    layout->addWidget(tableStack, 1);
    layout->addLayout(bottomRow);

    connect(cancelButton, &QPushButton::clicked, this, &PatientPortal::onCancel);
    return card;
}

// ---------------------------------------------------------------------
//  Table
// ---------------------------------------------------------------------

void PatientPortal::refreshTable()
{
    // Only this patient's appointments, earliest first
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
        int doctorIndex = findDoctorIndex(a.doctorId);
        QString specialization = doctorIndex == -1 ? "" : toQ(doctors[doctorIndex].specialization);
        QString status = toQ(appointmentStatusText(a, today));

        setCell(table, row, COL_ID, QString::number(a.id));
        setCell(table, row, COL_DOCTOR, toQ(doctorNameFor(a.doctorId)));
        setCell(table, row, COL_SPECIALIZATION, specialization);
        setCell(table, row, COL_DATE, friendlyDate(a.date));
        setCell(table, row, COL_TIME, toQ(a.time));
        setCell(table, row, COL_STATUS, status)->setForeground(statusColorFor(status));
    }

    tableStack->setCurrentIndex(count == 0 ? 1 : 0);
    countLabel->setText(QString("%1 appointment(s)").arg(count));
}

// Adds "(booked)" to the times the chosen doctor already has on that day
void PatientPortal::updateSlotHints()
{
    int doctorId = doctorBox->currentData().toInt();
    string date = dateEdit->date().toString("yyyy-MM-dd").toStdString();
    for (int i = 0; i < timeBox->count(); i++) {
        QString slot = timeBox->itemData(i).toString();
        bool taken = doctorId != 0 &&
                     findDoctorClash(doctorId, date, slot.toStdString(), 0) != -1;
        timeBox->setItemText(i, taken ? slot + "  (booked)" : slot);
    }
}

// ---------------------------------------------------------------------
//  Actions
// ---------------------------------------------------------------------

void PatientPortal::onBook()
{
    feedbackLabel->clear();
    if (doctorBox->currentIndex() < 0) {
        QMessageBox::warning(this, "Cannot Book Appointment", "There are no doctors to book with yet.");
        return;
    }

    Appointment a;
    a.id = nextAppointmentId();
    a.patientId = patientId;
    a.doctorId = doctorBox->currentData().toInt();
    a.date = dateEdit->date().toString("yyyy-MM-dd").toStdString();
    a.time = timeBox->currentData().toString().toStdString();
    a.status = STATUS_BOOKED;

    // bookAppointment() checks the date and that the doctor and patient are free
    string error;
    if (!bookAppointment(a, todayText(), error)) {
        QMessageBox::warning(this, "Cannot Book Appointment", toQ(error));
        return;
    }

    refreshTable();
    updateSlotHints();
    selectRowWithId(table, a.id);
    QString message = QString("Booked with %1 on %2 at %3.")
                          .arg(toQ(doctorNameFor(a.doctorId)))
                          .arg(friendlyDate(a.date))
                          .arg(toQ(a.time));
    feedbackLabel->setText(message);
    setTone(feedbackLabel, "success");
    statusBar()->showMessage(message, 8000);
}

void PatientPortal::onCancel()
{
    int id = selectedRowId(table);
    if (id == 0) {
        QMessageBox::information(this, "No Appointment Selected",
                                 "Click one of your appointments in the list first.");
        return;
    }

    const Appointment &a = appointments[findAppointmentIndex(id)];
    if (a.status == STATUS_COMPLETED) {
        QMessageBox::warning(this, "Cannot Cancel",
                             "This appointment is already completed and cannot be cancelled.");
        return;
    }
    if (a.date < todayText()) {
        QMessageBox::warning(this, "Cannot Cancel",
                             "This appointment is in the past and cannot be cancelled.");
        return;
    }

    QString question = QString("Cancel your appointment with %1 on %2 at %3?")
                           .arg(toQ(doctorNameFor(a.doctorId)))
                           .arg(friendlyDate(a.date))
                           .arg(toQ(a.time));
    if (QMessageBox::question(this, "Cancel Appointment", question) != QMessageBox::Yes) {
        return;
    }

    // cancelAppointment() refuses completed appointments
    string error;
    if (!cancelAppointment(id, error)) {
        QMessageBox::warning(this, "Cannot Cancel", toQ(error));
        return;
    }

    refreshTable();
    updateSlotHints();
    statusBar()->showMessage(QString("Appointment %1 cancelled.").arg(id), 8000);
}
