#include "patientform.h"

#include <QComboBox>
#include <QDate>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QStackedWidget>
#include <QTableWidget>
#include <QVBoxLayout>

#include "database.h"
#include "patients.h"
#include "uihelpers.h"

// Table columns
static const int COL_ID = 0;
static const int COL_NAME = 1;
static const int COL_AGE = 2;
static const int COL_DISEASE = 3;
static const int COL_UPCOMING = 4;

PatientForm::PatientForm(QWidget *parent)
    : QWidget(parent)
    , editingId(0)
{
    setObjectName("PatientForm");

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

QWidget *PatientForm::buildFormBox()
{
    QFrame *card = makeCard();
    formTitle = makeLabel("New patient", "sectionTitle");

    idEdit = new QLineEdit;
    idEdit->setObjectName("patientIdEdit");
    idEdit->setPlaceholderText("e.g. 6");

    nameEdit = new QLineEdit;
    nameEdit->setObjectName("patientNameEdit");
    nameEdit->setPlaceholderText("e.g. Ali Raza");

    ageEdit = new QLineEdit;
    ageEdit->setObjectName("patientAgeEdit");
    ageEdit->setPlaceholderText("1 to 120");

    diseaseEdit = new QLineEdit;
    diseaseEdit->setObjectName("patientDiseaseEdit");
    diseaseEdit->setPlaceholderText("e.g. Hypertension");

    passwordEdit = new QLineEdit;
    passwordEdit->setObjectName("patientPasswordEdit");
    passwordEdit->setPlaceholderText("4 to 20 characters");
    passwordEdit->setToolTip("The patient logs in to the patient portal with their ID and this password");

    QFormLayout *form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setVerticalSpacing(8);
    form->addRow("Patient ID:", idEdit);
    form->addRow("Name:", nameEdit);
    form->addRow("Age:", ageEdit);
    form->addRow("Disease:", diseaseEdit);
    form->addRow("Password:", passwordEdit);

    QPushButton *addButton = makeButton("Add Patient", "primary");
    QPushButton *updateButton = makeButton("Update");
    QPushButton *deleteButton = makeButton("Delete", "danger");
    QPushButton *clearButton = makeButton("Clear / New");
    addButton->setDefault(true);
    addButton->setToolTip("Save the form as a new patient");
    updateButton->setToolTip("Save changes to the patient with this ID");
    deleteButton->setToolTip("Remove the patient with this ID");
    clearButton->setToolTip("Empty the form to add a new patient");

    QGridLayout *buttons = new QGridLayout;
    buttons->setSpacing(6);
    buttons->addWidget(addButton, 0, 0);
    buttons->addWidget(updateButton, 0, 1);
    buttons->addWidget(deleteButton, 1, 0);
    buttons->addWidget(clearButton, 1, 1);

    QLabel *hint = makeLabel("Click a patient in the list to edit or delete it.", "hint");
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

    connect(addButton, &QPushButton::clicked, this, &PatientForm::onAdd);
    connect(updateButton, &QPushButton::clicked, this, &PatientForm::onUpdate);
    connect(deleteButton, &QPushButton::clicked, this, &PatientForm::onDelete);
    connect(clearButton, &QPushButton::clicked, this, &PatientForm::onClear);
    return column;
}

QWidget *PatientForm::buildListBox()
{
    QFrame *card = makeCard();

    // ---------- Search row ----------
    searchByBox = new QComboBox;
    searchByBox->setObjectName("patientSearchByBox");
    searchByBox->addItem("Name", SEARCH_PATIENT_BY_NAME);
    searchByBox->addItem("Disease", SEARCH_PATIENT_BY_DISEASE);
    searchByBox->addItem("Patient ID", SEARCH_PATIENT_BY_ID);

    searchEdit = new QLineEdit;
    searchEdit->setObjectName("patientSearchEdit");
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
    table->setObjectName("patientTable");
    setUpTable(table, { "ID", "Name", "Age", "Disease", "Upcoming" });
    QHeaderView *header = table->horizontalHeader();
    header->setStretchLastSection(false);
    header->setSectionResizeMode(COL_ID, QHeaderView::Fixed);
    header->setSectionResizeMode(COL_NAME, QHeaderView::Stretch);
    header->setSectionResizeMode(COL_AGE, QHeaderView::Fixed);
    header->setSectionResizeMode(COL_DISEASE, QHeaderView::Stretch);
    header->setSectionResizeMode(COL_UPCOMING, QHeaderView::Fixed);
    table->setColumnWidth(COL_ID, 60);
    table->setColumnWidth(COL_AGE, 70);
    table->setColumnWidth(COL_UPCOMING, 80);
    table->horizontalHeaderItem(COL_UPCOMING)->setToolTip("Appointments from today onwards");

    // Shown instead of the table when there are no patients at all
    QLabel *empty = makeLabel("No patients yet. Add one with the form on the left.", "hint");
    empty->setAlignment(Qt::AlignCenter);

    tableStack = new QStackedWidget;
    tableStack->addWidget(table);
    tableStack->addWidget(empty);

    countLabel = makeLabel("", "hint");

    QVBoxLayout *layout = new QVBoxLayout(card);
    layout->setContentsMargins(16, 14, 16, 12);
    layout->setSpacing(10);
    layout->addWidget(makeLabel("Patients", "sectionTitle"));
    layout->addLayout(searchRow);
    layout->addWidget(tableStack, 1);
    layout->addWidget(countLabel);

    connect(searchButton, &QPushButton::clicked, this, &PatientForm::onSearch);
    connect(searchEdit, &QLineEdit::returnPressed, this, &PatientForm::onSearch);
    connect(showAllButton, &QPushButton::clicked, this, &PatientForm::onShowAll);
    connect(table, &QTableWidget::cellClicked, this, &PatientForm::onRowClicked);
    connect(searchByBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &PatientForm::onSearchModeChanged);
    onSearchModeChanged(0);
    return card;
}

// ---------------------------------------------------------------------
//  Table
// ---------------------------------------------------------------------

// Fills the table with the patients at the given array indexes
void PatientForm::showRows(const int indexes[], int count)
{
    string today = QDate::currentDate().toString("yyyy-MM-dd").toStdString();

    table->setRowCount(count);
    for (int row = 0; row < count; row++) {
        const Patient &p = patients[indexes[row]];

        // Appointments for this patient from today onwards
        int upcoming = 0;
        for (int i = 0; i < appointmentCount; i++) {
            if (appointments[i].patientId == p.id && appointments[i].date >= today) {
                upcoming++;
            }
        }

        setCell(table, row, COL_ID, QString::number(p.id));
        setCell(table, row, COL_NAME, toQ(p.name));
        setCell(table, row, COL_AGE, QString::number(p.age));
        setCell(table, row, COL_DISEASE, toQ(p.disease));
        setCell(table, row, COL_UPCOMING, QString::number(upcoming));
    }

    tableStack->setCurrentIndex(patientCount == 0 ? 1 : 0);
    if (count == patientCount) {
        countLabel->setText(QString("%1 patient(s)").arg(patientCount));
    } else {
        countLabel->setText(QString("Showing %1 of %2 patient(s)").arg(count).arg(patientCount));
    }

    if (editingId != 0) {
        selectRowWithId(table, editingId);
    }
}

void PatientForm::refreshTable()
{
    int all[MAX_PATIENTS];
    for (int i = 0; i < patientCount; i++) {
        all[i] = i;
    }
    showRows(all, patientCount);
}

void PatientForm::showFeedback(const QString &text)
{
    feedbackLabel->setText(text);
    setTone(feedbackLabel, "success");
}

// Switches the form between "adding a new patient" and "editing patient N"
void PatientForm::setEditing(int patientId)
{
    editingId = patientId;
    if (patientId == 0) {
        formTitle->setText("New patient");
        table->clearSelection();
    } else {
        formTitle->setText(QString("Edit patient #%1").arg(patientId));
        selectRowWithId(table, patientId);
    }
}

// ---------------------------------------------------------------------
//  Form
// ---------------------------------------------------------------------

// Reads the form into a Patient. The ID and age are checked here (they must
// be numbers); everything else is checked by validatePatient() in patients.cpp.
bool PatientForm::readForm(Patient &patient)
{
    if (!readIdField(this, idEdit, "Patient ID", patient.id)) {
        return false;
    }

    string ageText = ageEdit->text().toStdString();
    if (isBlank(ageText)) {
        QMessageBox::warning(this, "Missing Age", "Please enter the patient's age.");
        ageEdit->setFocus();
        return false;
    }
    if (!parseInteger(ageText, patient.age)) {
        QMessageBox::warning(this, "Invalid Age", "Age must be a whole number (digits only).");
        ageEdit->setFocus();
        ageEdit->selectAll();
        return false;
    }

    patient.name = nameEdit->text().toStdString();
    patient.disease = diseaseEdit->text().toStdString();
    patient.password = passwordEdit->text().toStdString();
    return true;
}

void PatientForm::onAdd()
{
    feedbackLabel->clear();
    Patient patient;
    if (!readForm(patient)) {
        return;
    }

    string error;
    if (!addPatient(patient, error)) {
        QMessageBox::warning(this, "Cannot Add Patient", toQ(error));
        return;
    }

    onClear();
    refreshTable();
    QString name = toQ(patients[findPatientIndex(patient.id)].name);
    showFeedback(QString("%1 added.").arg(name));
    emit statusMessage(QString("Patient %1 (%2) added and saved to patients.txt.")
                           .arg(patient.id).arg(name));
    emit patientsChanged();
}

void PatientForm::onUpdate()
{
    feedbackLabel->clear();
    Patient patient;
    if (!readForm(patient)) {
        return;
    }

    string error;
    if (!updatePatient(patient, error)) {
        QMessageBox::warning(this, "Cannot Update Patient", toQ(error));
        return;
    }

    editingId = patient.id;
    refreshTable();
    setEditing(patient.id);
    showFeedback("Changes saved.");
    emit statusMessage(QString("Patient %1 updated and saved to patients.txt.").arg(patient.id));
    emit patientsChanged();
}

void PatientForm::onDelete()
{
    feedbackLabel->clear();
    int id;
    if (!readIdField(this, idEdit, "Patient ID", id)) {
        return;
    }

    int index = findPatientIndex(id);
    if (index == -1) {
        QMessageBox::warning(this, "Cannot Delete Patient",
                             QString("No patient with ID %1 exists.").arg(id));
        return;
    }

    QString name = toQ(patients[index].name);
    int booked = countAppointmentsForPatient(id);
    QString question = QString("Delete %1 (ID %2)?").arg(name).arg(id);
    if (booked > 0) {
        question += QString("\n\nThis patient has %1 appointment(s). "
                            "They will be cancelled too.").arg(booked);
    }

    if (QMessageBox::question(this, "Delete Patient", question) != QMessageBox::Yes) {
        return;
    }

    string error;
    if (!deletePatient(id, true, error)) {
        QMessageBox::warning(this, "Cannot Delete Patient", toQ(error));
        return;
    }

    onClear();
    refreshTable();
    showFeedback(QString("%1 was removed.").arg(name));
    emit statusMessage(booked > 0
                           ? QString("%1 deleted, along with %2 appointment(s).").arg(name).arg(booked)
                           : QString("%1 deleted.").arg(name));
    emit patientsChanged();
}

void PatientForm::onClear()
{
    idEdit->setText(QString::number(nextPatientId()));
    nameEdit->clear();
    ageEdit->clear();
    diseaseEdit->clear();
    passwordEdit->clear();
    feedbackLabel->clear();
    setEditing(0);
    nameEdit->setFocus();
}

// ---------------------------------------------------------------------
//  Search
// ---------------------------------------------------------------------

void PatientForm::onSearchModeChanged(int)
{
    int searchBy = searchByBox->currentData().toInt();
    if (searchBy == SEARCH_PATIENT_BY_NAME) {
        searchEdit->setPlaceholderText("Search by name, e.g. Ali");
    } else if (searchBy == SEARCH_PATIENT_BY_DISEASE) {
        searchEdit->setPlaceholderText("Search disease, e.g. Diabetes");
    } else {
        searchEdit->setPlaceholderText("Patient ID, e.g. 1");
    }
}

void PatientForm::onSearch()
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
    if (searchBy == SEARCH_PATIENT_BY_ID && !parseInteger(query, number)) {
        QMessageBox::warning(this, "Invalid Search", "Patient ID must be a whole number.");
        searchEdit->setFocus();
        return;
    }

    int results[MAX_PATIENTS];
    int found = searchPatients(searchBy, query, results);
    if (found == 0) {
        QMessageBox::information(this, "No Results",
                                 QString("No patient matches \"%1\".").arg(toQ(trim(query))));
        return;
    }
    showRows(results, found);
    emit statusMessage(QString("%1 patient(s) match \"%2\".").arg(found).arg(toQ(trim(query))));
}

void PatientForm::onShowAll()
{
    searchEdit->clear();
    refreshTable();
}

// Clicking a row copies that patient into the form for editing
void PatientForm::onRowClicked(int row, int)
{
    QTableWidgetItem *idItem = table->item(row, COL_ID);
    if (idItem == nullptr) {
        return;
    }
    int index = findPatientIndex(idItem->text().toInt());
    if (index == -1) {
        return;
    }

    const Patient &p = patients[index];
    idEdit->setText(QString::number(p.id));
    nameEdit->setText(toQ(p.name));
    ageEdit->setText(QString::number(p.age));
    diseaseEdit->setText(toQ(p.disease));
    passwordEdit->setText(toQ(p.password));
    feedbackLabel->clear();
    setEditing(p.id);
}
