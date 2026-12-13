#include "doctortab.h"

#include <QComboBox>
#include <QDate>
#include <QFormLayout>
#include <QGridLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QStackedWidget>
#include <QTableWidget>
#include <QVBoxLayout>

#include "database.h"
#include "doctors.h"
#include "uihelpers.h"

// Table columns
static const int COL_ID = 0;
static const int COL_NAME = 1;
static const int COL_SPECIALIZATION = 2;
static const int COL_PHONE = 3;
static const int COL_UPCOMING = 4;

DoctorTab::DoctorTab(QWidget *parent)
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

QWidget *DoctorTab::buildFormBox()
{
    QFrame *card = makeCard();
    formTitle = makeLabel("New doctor", "sectionTitle");

    idEdit = new QLineEdit;
    idEdit->setObjectName("doctorIdEdit");
    idEdit->setPlaceholderText("e.g. 106");

    nameEdit = new QLineEdit;
    nameEdit->setObjectName("doctorNameEdit");
    nameEdit->setPlaceholderText("e.g. Dr. Ahmed Ali");

    specializationBox = new QComboBox;
    specializationBox->setObjectName("specializationBox");
    specializationBox->setEditable(true);   // common choices, but any text is allowed
    specializationBox->setInsertPolicy(QComboBox::NoInsert);
    specializationBox->addItems({ "General Physician", "Cardiology", "Dermatology",
                                  "ENT", "Gynecology", "Neurology", "Ophthalmology",
                                  "Orthopedics", "Pediatrics", "Psychiatry" });

    phoneEdit = new QLineEdit;
    phoneEdit->setObjectName("doctorPhoneEdit");
    phoneEdit->setPlaceholderText("e.g. 0300-1234567");

    passwordEdit = new QLineEdit;
    passwordEdit->setObjectName("doctorPasswordEdit");
    passwordEdit->setPlaceholderText("4 to 20 characters");
    passwordEdit->setToolTip("The doctor logs in to the doctor portal with their ID and this password");

    QFormLayout *form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setVerticalSpacing(8);
    form->addRow("Doctor ID:", idEdit);
    form->addRow("Name:", nameEdit);
    form->addRow("Specialization:", specializationBox);
    form->addRow("Phone:", phoneEdit);
    form->addRow("Password:", passwordEdit);

    QPushButton *addButton = makeButton("Add Doctor", "primary");
    QPushButton *updateButton = makeButton("Update");
    QPushButton *deleteButton = makeButton("Delete", "danger");
    QPushButton *clearButton = makeButton("Clear / New");
    addButton->setDefault(true);
    addButton->setToolTip("Save the form as a new doctor");
    updateButton->setToolTip("Save changes to the doctor with this ID");
    deleteButton->setToolTip("Remove the doctor with this ID");
    clearButton->setToolTip("Empty the form to add a new doctor");

    QGridLayout *buttons = new QGridLayout;
    buttons->setSpacing(6);
    buttons->addWidget(addButton, 0, 0);
    buttons->addWidget(updateButton, 0, 1);
    buttons->addWidget(deleteButton, 1, 0);
    buttons->addWidget(clearButton, 1, 1);

    QLabel *hint = makeLabel("Click a doctor in the list to edit or delete it.", "hint");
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
    column->setFixedWidth(340);
    QVBoxLayout *columnLayout = new QVBoxLayout(column);
    columnLayout->setContentsMargins(0, 0, 0, 0);
    columnLayout->addWidget(card);
    columnLayout->addStretch(1);

    connect(addButton, &QPushButton::clicked, this, &DoctorTab::onAdd);
    connect(updateButton, &QPushButton::clicked, this, &DoctorTab::onUpdate);
    connect(deleteButton, &QPushButton::clicked, this, &DoctorTab::onDelete);
    connect(clearButton, &QPushButton::clicked, this, &DoctorTab::onClear);
    return column;
}

QWidget *DoctorTab::buildListBox()
{
    QFrame *card = makeCard();

    // ---------- Search row ----------
    searchByBox = new QComboBox;
    searchByBox->setObjectName("doctorSearchByBox");
    searchByBox->addItem("Specialization", SEARCH_DOCTOR_BY_SPECIALIZATION);
    searchByBox->addItem("Name", SEARCH_DOCTOR_BY_NAME);
    searchByBox->addItem("Doctor ID", SEARCH_DOCTOR_BY_ID);

    searchEdit = new QLineEdit;
    searchEdit->setObjectName("doctorSearchEdit");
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
    table->setObjectName("doctorTable");
    setUpTable(table, { "ID", "Name", "Specialization", "Phone", "Upcoming" });
    QHeaderView *header = table->horizontalHeader();
    header->setStretchLastSection(false);
    header->setSectionResizeMode(COL_ID, QHeaderView::Fixed);
    header->setSectionResizeMode(COL_NAME, QHeaderView::Stretch);
    header->setSectionResizeMode(COL_SPECIALIZATION, QHeaderView::Stretch);
    header->setSectionResizeMode(COL_PHONE, QHeaderView::Fixed);
    header->setSectionResizeMode(COL_UPCOMING, QHeaderView::Fixed);
    table->setColumnWidth(COL_ID, 60);
    table->setColumnWidth(COL_PHONE, 130);
    table->setColumnWidth(COL_UPCOMING, 80);
    table->horizontalHeaderItem(COL_UPCOMING)->setToolTip("Appointments from today onwards");

    // Shown instead of the table when there are no doctors at all
    QLabel *empty = makeLabel("No doctors yet. Add one with the form on the left.", "hint");
    empty->setAlignment(Qt::AlignCenter);

    tableStack = new QStackedWidget;
    tableStack->addWidget(table);
    tableStack->addWidget(empty);

    countLabel = makeLabel("", "hint");

    QVBoxLayout *layout = new QVBoxLayout(card);
    layout->setContentsMargins(16, 14, 16, 12);
    layout->setSpacing(10);
    layout->addWidget(makeLabel("Doctors", "sectionTitle"));
    layout->addLayout(searchRow);
    layout->addWidget(tableStack, 1);
    layout->addWidget(countLabel);

    connect(searchButton, &QPushButton::clicked, this, &DoctorTab::onSearch);
    connect(searchEdit, &QLineEdit::returnPressed, this, &DoctorTab::onSearch);
    connect(showAllButton, &QPushButton::clicked, this, &DoctorTab::onShowAll);
    connect(table, &QTableWidget::cellClicked, this, &DoctorTab::onRowClicked);
    connect(searchByBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &DoctorTab::onSearchModeChanged);
    onSearchModeChanged(0);
    return card;
}

// ---------------------------------------------------------------------
//  Table
// ---------------------------------------------------------------------

// Fills the table with the doctors at the given array indexes
void DoctorTab::showRows(const int indexes[], int count)
{
    string today = QDate::currentDate().toString("yyyy-MM-dd").toStdString();

    table->setRowCount(count);
    for (int row = 0; row < count; row++) {
        const Doctor &d = doctors[indexes[row]];

        // Appointments with this doctor from today onwards
        int upcoming = 0;
        for (int i = 0; i < appointmentCount; i++) {
            if (appointments[i].doctorId == d.id && appointments[i].date >= today) {
                upcoming++;
            }
        }

        setCell(table, row, COL_ID, QString::number(d.id));
        setCell(table, row, COL_NAME, toQ(d.name));
        setCell(table, row, COL_SPECIALIZATION, toQ(d.specialization));
        setCell(table, row, COL_PHONE, toQ(d.phone));
        setCell(table, row, COL_UPCOMING, QString::number(upcoming));
    }

    tableStack->setCurrentIndex(doctorCount == 0 ? 1 : 0);
    if (count == doctorCount) {
        countLabel->setText(QString("%1 doctor(s)").arg(doctorCount));
    } else {
        countLabel->setText(QString("Showing %1 of %2 doctor(s)").arg(count).arg(doctorCount));
    }

    if (editingId != 0) {
        selectRowWithId(table, editingId);
    }
}

void DoctorTab::refreshTable()
{
    int all[MAX_DOCTORS];
    for (int i = 0; i < doctorCount; i++) {
        all[i] = i;
    }
    showRows(all, doctorCount);
}

void DoctorTab::showFeedback(const QString &text)
{
    feedbackLabel->setText(text);
    setTone(feedbackLabel, "success");
}

// Switches the form between "adding a new doctor" and "editing doctor N"
void DoctorTab::setEditing(int doctorId)
{
    editingId = doctorId;
    if (doctorId == 0) {
        formTitle->setText("New doctor");
        table->clearSelection();
    } else {
        formTitle->setText(QString("Edit doctor #%1").arg(doctorId));
        selectRowWithId(table, doctorId);
    }
}

// ---------------------------------------------------------------------
//  Form
// ---------------------------------------------------------------------

// Reads the form into a Doctor. The ID is checked here (it must be a
// number); everything else is checked by validateDoctor() in doctors.cpp.
bool DoctorTab::readForm(Doctor &doctor)
{
    if (!readIdField(this, idEdit, "Doctor ID", doctor.id)) {
        return false;
    }
    doctor.name = nameEdit->text().toStdString();
    doctor.specialization = specializationBox->currentText().toStdString();
    doctor.phone = phoneEdit->text().toStdString();
    doctor.password = passwordEdit->text().toStdString();
    return true;
}

void DoctorTab::onAdd()
{
    feedbackLabel->clear();
    Doctor doctor;
    if (!readForm(doctor)) {
        return;
    }

    string error;
    if (!addDoctor(doctor, error)) {
        QMessageBox::warning(this, "Cannot Add Doctor", toQ(error));
        return;
    }

    onClear();
    refreshTable();
    QString name = toQ(doctors[findDoctorIndex(doctor.id)].name);
    showFeedback(QString("%1 added to the directory.").arg(name));
    emit statusMessage(QString("Doctor %1 (%2) added and saved to doctors.txt.")
                           .arg(doctor.id).arg(name));
    emit doctorsChanged();
}

void DoctorTab::onUpdate()
{
    feedbackLabel->clear();
    Doctor doctor;
    if (!readForm(doctor)) {
        return;
    }

    string error;
    if (!updateDoctor(doctor, error)) {
        QMessageBox::warning(this, "Cannot Update Doctor", toQ(error));
        return;
    }

    editingId = doctor.id;
    refreshTable();
    setEditing(doctor.id);
    showFeedback("Changes saved.");
    emit statusMessage(QString("Doctor %1 updated and saved to doctors.txt.").arg(doctor.id));
    emit doctorsChanged();
}

void DoctorTab::onDelete()
{
    feedbackLabel->clear();
    int id;
    if (!readIdField(this, idEdit, "Doctor ID", id)) {
        return;
    }

    int index = findDoctorIndex(id);
    if (index == -1) {
        QMessageBox::warning(this, "Cannot Delete Doctor",
                             QString("No doctor with ID %1 exists.").arg(id));
        return;
    }

    QString name = toQ(doctors[index].name);
    int booked = countAppointmentsForDoctor(id);
    QString question = QString("Delete %1 (ID %2)?").arg(name).arg(id);
    if (booked > 0) {
        question += QString("\n\nThis doctor has %1 appointment(s). "
                            "They will be cancelled too.").arg(booked);
    }

    if (QMessageBox::question(this, "Delete Doctor", question) != QMessageBox::Yes) {
        return;
    }

    string error;
    if (!deleteDoctor(id, true, error)) {
        QMessageBox::warning(this, "Cannot Delete Doctor", toQ(error));
        return;
    }

    onClear();
    refreshTable();
    showFeedback(QString("%1 was removed.").arg(name));
    emit statusMessage(booked > 0
                           ? QString("%1 deleted, along with %2 appointment(s).").arg(name).arg(booked)
                           : QString("%1 deleted.").arg(name));
    emit doctorsChanged();
}

void DoctorTab::onClear()
{
    idEdit->setText(QString::number(nextDoctorId()));
    nameEdit->clear();
    specializationBox->setCurrentIndex(-1);
    specializationBox->clearEditText();
    phoneEdit->clear();
    passwordEdit->clear();
    feedbackLabel->clear();
    setEditing(0);
    nameEdit->setFocus();
}

// ---------------------------------------------------------------------
//  Search
// ---------------------------------------------------------------------

void DoctorTab::onSearchModeChanged(int)
{
    int searchBy = searchByBox->currentData().toInt();
    if (searchBy == SEARCH_DOCTOR_BY_SPECIALIZATION) {
        searchEdit->setPlaceholderText("Search specialization, e.g. Cardiology");
    } else if (searchBy == SEARCH_DOCTOR_BY_NAME) {
        searchEdit->setPlaceholderText("Search by name, e.g. Malik");
    } else {
        searchEdit->setPlaceholderText("Doctor ID, e.g. 101");
    }
}

void DoctorTab::onSearch()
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
    if (searchBy == SEARCH_DOCTOR_BY_ID && !parseInteger(query, number)) {
        QMessageBox::warning(this, "Invalid Search", "Doctor ID must be a whole number.");
        searchEdit->setFocus();
        return;
    }

    int results[MAX_DOCTORS];
    int found = searchDoctors(searchBy, query, results);
    if (found == 0) {
        QMessageBox::information(this, "No Results",
                                 QString("No doctor matches \"%1\".").arg(toQ(trim(query))));
        return;
    }
    showRows(results, found);
    emit statusMessage(QString("%1 doctor(s) match \"%2\".").arg(found).arg(toQ(trim(query))));
}

void DoctorTab::onShowAll()
{
    searchEdit->clear();
    refreshTable();
}

// Clicking a row copies that doctor into the form for editing
void DoctorTab::onRowClicked(int row, int)
{
    QTableWidgetItem *idItem = table->item(row, COL_ID);
    if (idItem == nullptr) {
        return;
    }
    int index = findDoctorIndex(idItem->text().toInt());
    if (index == -1) {
        return;
    }

    const Doctor &d = doctors[index];
    idEdit->setText(QString::number(d.id));
    nameEdit->setText(toQ(d.name));
    specializationBox->setEditText(toQ(d.specialization));
    phoneEdit->setText(toQ(d.phone));
    passwordEdit->setText(toQ(d.password));
    feedbackLabel->clear();
    setEditing(d.id);
}
