// patientform.cpp
// The Patients tab. The buttons here only read the form and call the
// functions in patients.cpp, which do the real checking and saving.

#include "patientform.h"

#include <QFormLayout>
#include <QGridLayout>
#include <QVBoxLayout>

#include "patients.h"
#include "uihelpers.h"

// Column numbers in the table
const int COL_ID = 0;
const int COL_NAME = 1;
const int COL_AGE = 2;
const int COL_DISEASE = 3;
const int COL_UPCOMING = 4;

PatientForm::PatientForm(QWidget *parent)
    : QWidget(parent)
{
    // Form on the left, table on the right. The layout is made with new,
    // so 'page' is a pointer and we call its functions with ->
    QHBoxLayout *page = new QHBoxLayout(this);
    page->addWidget(buildForm());
    page->addWidget(buildList(), 1);   // the 1 gives the table the extra space

    refreshTable();
    onClear();
}

QWidget *PatientForm::buildForm()
{
    idEdit = new QLineEdit;
    nameEdit = new QLineEdit;
    ageEdit = new QLineEdit;
    diseaseEdit = new QLineEdit;
    passwordEdit = new QLineEdit;

    // Object names let our test program find these boxes
    idEdit->setObjectName("patientIdEdit");
    nameEdit->setObjectName("patientNameEdit");
    ageEdit->setObjectName("patientAgeEdit");
    diseaseEdit->setObjectName("patientDiseaseEdit");
    passwordEdit->setObjectName("patientPasswordEdit");

    // Each row of the form: a label on the left, a box on the right
    QFormLayout *form = new QFormLayout;
    form->addRow("Patient ID:", idEdit);
    form->addRow("Name:", nameEdit);
    form->addRow("Age:", ageEdit);
    form->addRow("Disease:", diseaseEdit);
    form->addRow("Password:", passwordEdit);

    // The four buttons. The second word picks the style from app.qss:
    // "primary" is the dark main button and "danger" is the red one.
    QPushButton *addButton = makeButton("Add Patient", "primary");
    QPushButton *updateButton = makeButton("Update");
    QPushButton *deleteButton = makeButton("Delete", "danger");
    QPushButton *clearButton = makeButton("Clear");

    // Two rows of two buttons
    QGridLayout *buttons = new QGridLayout;
    buttons->addWidget(addButton, 0, 0);
    buttons->addWidget(updateButton, 0, 1);
    buttons->addWidget(deleteButton, 1, 0);
    buttons->addWidget(clearButton, 1, 1);

    // Put the title, the form and the buttons together in one white card
    QFrame *card = makeCard();
    card->setFixedWidth(340);
    QVBoxLayout *layout = new QVBoxLayout(card);
    layout->addWidget(makeLabel("Patient details", "sectionTitle"));
    layout->addLayout(form);
    layout->addLayout(buttons);
    layout->addStretch(1);   // keeps the form at the top of the card

    // Tell Qt which function to run when each button is clicked
    connect(addButton, &QPushButton::clicked, this, &PatientForm::onAdd);
    connect(updateButton, &QPushButton::clicked, this, &PatientForm::onUpdate);
    connect(deleteButton, &QPushButton::clicked, this, &PatientForm::onDelete);
    connect(clearButton, &QPushButton::clicked, this, &PatientForm::onClear);
    return card;
}

QWidget *PatientForm::buildList()
{
    // The number stored with each choice is the search type from patients.h
    searchByBox = new QComboBox;
    searchByBox->addItem("Name", SEARCH_PATIENT_BY_NAME);
    searchByBox->addItem("Disease", SEARCH_PATIENT_BY_DISEASE);
    searchByBox->addItem("Patient ID", SEARCH_PATIENT_BY_ID);
    searchByBox->setObjectName("patientSearchByBox");

    searchEdit = new QLineEdit;
    searchEdit->setObjectName("patientSearchEdit");

    // The search row: [Search by] [text box] [Search] [Show All]
    QPushButton *searchButton = makeButton("Search");
    QPushButton *showAllButton = makeButton("Show All");

    QHBoxLayout *searchRow = new QHBoxLayout;
    searchRow->addWidget(new QLabel("Search by:"));
    searchRow->addWidget(searchByBox);
    searchRow->addWidget(searchEdit, 1);
    searchRow->addWidget(searchButton);
    searchRow->addWidget(showAllButton);

    // The table of patients. setUpTable() gives it its column titles and
    // makes the cells read-only (editing is done with the form instead).
    table = new QTableWidget;
    table->setObjectName("patientTable");
    setUpTable(table, { "ID", "Name", "Age", "Disease", "Upcoming" });

    // The title, the search row and the table go in the second card
    QFrame *card = makeCard();
    QVBoxLayout *layout = new QVBoxLayout(card);
    layout->addWidget(makeLabel("Patients", "sectionTitle"));
    layout->addLayout(searchRow);
    layout->addWidget(table);

    connect(searchButton, &QPushButton::clicked, this, &PatientForm::onSearch);
    connect(searchEdit, &QLineEdit::returnPressed, this, &PatientForm::onSearch);   // Enter key
    connect(showAllButton, &QPushButton::clicked, this, &PatientForm::onShowAll);
    connect(table, &QTableWidget::cellClicked, this, &PatientForm::onRowClicked);
    return card;
}

// Fills the table with the patients at these positions in the array
void PatientForm::showRows(const int indexes[], int count)
{
    string today = todayText();
    table->setRowCount(count);

    for (int row = 0; row < count; row++) {
        const Patient &p = patients[indexes[row]];

        // Count this patient's appointments from today onwards that are not
        // done yet. Dates are YYYY-MM-DD, so ">=" on the strings works like
        // on real dates.
        int upcoming = 0;
        for (int i = 0; i < appointmentCount; i++) {
            if (appointments[i].patientId == p.id && appointments[i].date >= today &&
                appointments[i].status == STATUS_BOOKED) {
                upcoming++;
            }
        }

        // One cell per column. Numbers have to be turned into text first.
        setCell(table, row, COL_ID, QString::number(p.id));
        setCell(table, row, COL_NAME, toQ(p.name));
        setCell(table, row, COL_AGE, QString::number(p.age));
        setCell(table, row, COL_DISEASE, toQ(p.disease));
        setCell(table, row, COL_UPCOMING, QString::number(upcoming));
    }
}

void PatientForm::refreshTable()
{
    // "Every patient" is just positions 0, 1, 2, ... patientCount - 1
    int all[MAX_PATIENTS];
    for (int i = 0; i < patientCount; i++) {
        all[i] = i;
    }
    showRows(all, patientCount);
}

// Copies the form into a Patient struct. The ID and age are checked here
// because they must be numbers; everything else is checked by
// validatePatient() in patients.cpp.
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
    // parseInteger() refuses things like "abc", "12a" or "3.5"
    if (!parseInteger(ageText, patient.age)) {
        QMessageBox::warning(this, "Invalid Age", "Age must be a whole number (digits only).");
        ageEdit->setFocus();
        return false;
    }

    patient.name = nameEdit->text().toStdString();
    patient.disease = diseaseEdit->text().toStdString();
    patient.password = passwordEdit->text().toStdString();
    return true;
}

void PatientForm::onAdd()
{
    // If something in the form is wrong, readForm() has already said so
    Patient patient;
    if (!readForm(patient)) {
        return;
    }

    // addPatient() does all the other checks. If something is wrong it
    // returns false and explains why in "error".
    string error;
    if (!addPatient(patient, error)) {
        QMessageBox::warning(this, "Cannot Add Patient", toQ(error));
        return;
    }

    QMessageBox::information(this, "Patient Added", "The patient has been added.");
    onClear();
    refreshTable();
    emit patientsChanged();   // the main window tells the other tabs
}

void PatientForm::onUpdate()
{
    Patient patient;
    if (!readForm(patient)) {
        return;
    }

    // Same as adding, but it replaces the patient that has this ID
    string error;
    if (!updatePatient(patient, error)) {
        QMessageBox::warning(this, "Cannot Update Patient", toQ(error));
        return;
    }

    QMessageBox::information(this, "Patient Updated", "The changes have been saved.");
    refreshTable();
    emit patientsChanged();
}

void PatientForm::onDelete()
{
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

    // Ask first, and warn if the patient's appointments will go as well
    QString question = QString("Delete %1 (ID %2)?").arg(toQ(patients[index].name)).arg(id);
    int booked = countAppointmentsForPatient(id);
    if (booked > 0) {
        question += QString("\nTheir %1 appointment(s) will be cancelled too.").arg(booked);
    }
    if (QMessageBox::question(this, "Delete Patient", question) != QMessageBox::Yes) {
        return;
    }

    // "true" means: also delete this patient's appointments.
    // The user already agreed to that in the question above.
    string error;
    if (!deletePatient(id, true, error)) {
        QMessageBox::warning(this, "Cannot Delete Patient", toQ(error));
        return;
    }

    onClear();
    refreshTable();
    emit patientsChanged();
}

// Empties the form and puts the next free ID in the ID box
void PatientForm::onClear()
{
    idEdit->setText(QString::number(nextPatientId()));
    nameEdit->clear();
    ageEdit->clear();
    diseaseEdit->clear();
    passwordEdit->clear();
    table->clearSelection();
}

void PatientForm::onSearch()
{
    string query = searchEdit->text().toStdString();
    int searchBy = searchByBox->currentData().toInt();   // stored in buildList()

    if (isBlank(query)) {
        QMessageBox::warning(this, "Empty Search", "Type something to search for.");
        return;
    }
    int number;
    if (searchBy == SEARCH_PATIENT_BY_ID && !parseInteger(query, number)) {
        QMessageBox::warning(this, "Invalid Search", "Patient ID must be a whole number.");
        return;
    }

    // searchPatients() fills "results" with the positions of the matching
    // patients in the array, and returns how many it found
    int results[MAX_PATIENTS];
    int found = searchPatients(searchBy, query, results);
    if (found == 0) {
        QMessageBox::information(this, "No Results", "No patient matches your search.");
        return;
    }
    showRows(results, found);   // Show All brings the rest back
}

void PatientForm::onShowAll()
{
    searchEdit->clear();
    refreshTable();
}

// Clicking a row copies that patient into the form so it can be edited
void PatientForm::onRowClicked(int row)
{
    int index = findPatientIndex(table->item(row, COL_ID)->text().toInt());
    if (index == -1) {
        return;
    }

    const Patient &p = patients[index];
    idEdit->setText(QString::number(p.id));
    nameEdit->setText(toQ(p.name));
    ageEdit->setText(QString::number(p.age));
    diseaseEdit->setText(toQ(p.disease));
    passwordEdit->setText(toQ(p.password));
}
