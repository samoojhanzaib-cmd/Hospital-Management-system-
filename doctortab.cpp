// doctortab.cpp
// The Doctors tab. The buttons here only read the form and call the
// functions in doctors.cpp, which do the real checking and saving.

#include "doctortab.h"

#include "doctors.h"
#include "uihelpers.h"

DoctorTab::DoctorTab(QWidget *parent)
    : QWidget(parent)
{
    // Form on the left, table on the right (the table gets the extra space)
    QHBoxLayout *page = new QHBoxLayout(this);
    page->addWidget(buildForm());
    page->addWidget(buildList(), 1);

    refreshTable();
    onClear();
}

QWidget *DoctorTab::buildForm()
{
    idEdit = new QLineEdit;
    nameEdit = new QLineEdit;
    phoneEdit = new QLineEdit;
    passwordEdit = new QLineEdit;

    // The common specializations are in the list, but the admin can also
    // type a different one because the box is editable
    specializationBox = new QComboBox;
    specializationBox->setEditable(true);
    specializationBox->addItems({ "General Physician", "Cardiology", "Dermatology",
                                  "ENT", "Gynecology", "Neurology", "Ophthalmology",
                                  "Orthopedics", "Pediatrics", "Psychiatry" });

    // Each row of the form: a label on the left, a box on the right
    QFormLayout *form = new QFormLayout;
    form->addRow("Doctor ID:", idEdit);
    form->addRow("Name:", nameEdit);
    form->addRow("Specialization:", specializationBox);
    form->addRow("Phone:", phoneEdit);
    form->addRow("Password:", passwordEdit);

    // The four buttons. The second word picks the style from app.qss:
    // "primary" is the dark main button and "danger" is the red one.
    QPushButton *addButton = makeButton("Add Doctor", "primary");
    QPushButton *updateButton = makeButton("Update");
    QPushButton *deleteButton = makeButton("Delete", "danger");
    QPushButton *clearButton = makeButton("Clear");

    // Tell Qt which function to run when each button is clicked
    connect(addButton, &QPushButton::clicked, this, &DoctorTab::onAdd);
    connect(updateButton, &QPushButton::clicked, this, &DoctorTab::onUpdate);
    connect(deleteButton, &QPushButton::clicked, this, &DoctorTab::onDelete);
    connect(clearButton, &QPushButton::clicked, this, &DoctorTab::onClear);

    return makeFormCard("Doctor details", 340, form,
                        addButton, updateButton, deleteButton, clearButton);
}

QWidget *DoctorTab::buildList()
{
    // The number stored with each choice is the search type from doctors.h
    searchByBox = new QComboBox;
    searchByBox->addItem("Specialization", SEARCH_DOCTOR_BY_SPECIALIZATION);
    searchByBox->addItem("Name", SEARCH_DOCTOR_BY_NAME);
    searchByBox->addItem("Doctor ID", SEARCH_DOCTOR_BY_ID);

    searchEdit = new QLineEdit;

    QPushButton *searchButton = makeButton("Search");
    QPushButton *showAllButton = makeButton("Show All");

    // The table of doctors. setUpTable() gives it its column titles and
    // makes the cells read-only (editing is done with the form instead).
    table = new QTableWidget;
    setUpTable(table, { "ID", "Name", "Specialization", "Phone", "Upcoming" });

    connect(searchButton, &QPushButton::clicked, this, &DoctorTab::onSearch);
    connect(showAllButton, &QPushButton::clicked, this, &DoctorTab::onShowAll);
    connect(table, &QTableWidget::cellClicked, this, &DoctorTab::onRowClicked);

    return makeListCard("Doctors", searchByBox, searchEdit, searchButton, showAllButton, table);
}

// Fills the table with the doctors at these positions in the array
void DoctorTab::showRows(const int indexes[], int count)
{
    table->setRowCount(count);
    for (int row = 0; row < count; row++) {
        const Doctor &d = doctors[indexes[row]];
        // One text per column. Numbers have to be turned into text first.
        setRow(table, row, { QString::number(d.id), toQ(d.name), toQ(d.specialization), toQ(d.phone),
                             QString::number(countUpcoming(SEARCH_APPOINTMENT_BY_DOCTOR_ID, d.id)) });
    }
}

void DoctorTab::refreshTable()
{
    // "Every doctor" is just positions 0, 1, 2, ... doctorCount - 1
    int all[MAX_DOCTORS];
    for (int i = 0; i < doctorCount; i++) {
        all[i] = i;
    }
    showRows(all, doctorCount);
}

// Copies the form into a Doctor struct. Only the ID is checked here; the
// other fields are checked by validateDoctor() in doctors.cpp.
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
    Doctor doctor;
    // Copy the form into a Doctor. If the ID is wrong, readForm() has
    // already shown a message, so we just stop here.
    if (!readForm(doctor)) {
        return;
    }

    string error;
    // addDoctor() does all the checking. If something is wrong it
    // returns false and explains why in "error".
    if (!addDoctor(doctor, error)) {
        QMessageBox::warning(this, "Cannot Add Doctor", toQ(error));
        return;
    }

    QMessageBox::information(this, "Doctor Added", "The doctor has been added.");
    onClear();
    refreshTable();
    // Let the main window know, so the other tabs update as well
    emit doctorsChanged();
}

void DoctorTab::onUpdate()
{
    Doctor doctor;
    if (!readForm(doctor)) {
        return;
    }

    string error;
    // Same as adding, but it replaces the doctor that has this ID
    if (!updateDoctor(doctor, error)) {
        QMessageBox::warning(this, "Cannot Update Doctor", toQ(error));
        return;
    }

    QMessageBox::information(this, "Doctor Updated", "The changes have been saved.");
    refreshTable();
    emit doctorsChanged();
}

void DoctorTab::onDelete()
{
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

    // Ask first, and warn if the doctor's appointments will go as well
    QString question = QString("Delete %1?").arg(toQ(doctors[index].name));
    int booked = countAppointmentsForDoctor(id);
    if (booked > 0) {
        question += QString("\nTheir %1 appointment(s) will be cancelled too.").arg(booked);
    }
    if (QMessageBox::question(this, "Delete Doctor", question) != QMessageBox::Yes) {
        return;
    }

    string error;
    // "true" means: also delete this doctor's appointments.
    // The user already agreed to that in the question above.
    if (!deleteDoctor(id, true, error)) {
        QMessageBox::warning(this, "Cannot Delete Doctor", toQ(error));
        return;
    }

    onClear();
    refreshTable();
    emit doctorsChanged();
}

// Empties the form and puts the next free ID in the ID box
void DoctorTab::onClear()
{
    idEdit->setText(QString::number(nextDoctorId()));
    nameEdit->clear();
    specializationBox->setCurrentIndex(-1);
    specializationBox->clearEditText();
    phoneEdit->clear();
    passwordEdit->clear();
    table->clearSelection();
}

void DoctorTab::onSearch()
{
    string query = searchEdit->text().toStdString();
    // The number we stored with each "Search by" choice in buildList()
    int searchBy = searchByBox->currentData().toInt();

    if (isBlank(query)) {
        QMessageBox::warning(this, "Empty Search", "Type something to search for.");
        return;
    }

    // searchDoctors() fills "results" with the positions of the
    // matching doctors in the array, and returns how many it found
    int results[MAX_DOCTORS];
    int found = searchDoctors(searchBy, query, results);
    if (found == 0) {
        QMessageBox::information(this, "No Results", "No doctor matches your search.");
        return;
    }
    // Show only the matching doctors (Show All brings the rest back)
    showRows(results, found);
}

void DoctorTab::onShowAll()
{
    searchEdit->clear();
    refreshTable();
}

// Clicking a row copies that doctor into the form so it can be edited
void DoctorTab::onRowClicked(int row)
{
    int index = findDoctorIndex(table->item(row, 0)->text().toInt());
    if (index == -1) {
        return;
    }

    const Doctor &d = doctors[index];
    idEdit->setText(QString::number(d.id));
    nameEdit->setText(toQ(d.name));
    specializationBox->setEditText(toQ(d.specialization));
    phoneEdit->setText(toQ(d.phone));
    passwordEdit->setText(toQ(d.password));
}
