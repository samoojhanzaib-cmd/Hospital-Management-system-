#include "doctortab.h"

#include <QComboBox>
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

#include "database.h"
#include "doctors.h"
#include "uihelpers.h"

DoctorTab::DoctorTab(QWidget *parent)
    : QWidget(parent)
{
    // ---------- Left side: the doctor form ----------
    idEdit = new QLineEdit;
    idEdit->setPlaceholderText("e.g. 106");

    nameEdit = new QLineEdit;
    nameEdit->setPlaceholderText("e.g. Dr. Ahmed Ali");

    specializationBox = new QComboBox;
    specializationBox->setEditable(true);   // common choices, but any text is allowed
    specializationBox->setInsertPolicy(QComboBox::NoInsert);
    specializationBox->addItems({ "General Physician", "Cardiology", "Dermatology",
                                  "ENT", "Gynecology", "Neurology", "Ophthalmology",
                                  "Orthopedics", "Pediatrics", "Psychiatry" });

    phoneEdit = new QLineEdit;
    phoneEdit->setPlaceholderText("e.g. 0300-1234567");

    QFormLayout *form = new QFormLayout;
    form->addRow("Doctor ID:", idEdit);
    form->addRow("Name:", nameEdit);
    form->addRow("Specialization:", specializationBox);
    form->addRow("Phone:", phoneEdit);

    QPushButton *addButton = new QPushButton("Add Doctor");
    QPushButton *updateButton = new QPushButton("Update");
    QPushButton *deleteButton = new QPushButton("Delete");
    QPushButton *clearButton = new QPushButton("Clear Form");
    addButton->setDefault(true);

    QGridLayout *buttons = new QGridLayout;
    buttons->addWidget(addButton, 0, 0);
    buttons->addWidget(updateButton, 0, 1);
    buttons->addWidget(deleteButton, 1, 0);
    buttons->addWidget(clearButton, 1, 1);

    QLabel *hint = new QLabel("Click a doctor in the table to load it here, "
                              "then edit and press Update, or press Delete.");
    hint->setWordWrap(true);
    hint->setStyleSheet("color: gray;");

    messageLabel = new QLabel;
    messageLabel->setWordWrap(true);
    messageLabel->setStyleSheet("color: #1b7f3b;");

    QVBoxLayout *formColumn = new QVBoxLayout;
    formColumn->addLayout(form);
    formColumn->addLayout(buttons);
    formColumn->addWidget(hint);
    formColumn->addWidget(messageLabel);
    formColumn->addStretch();

    QGroupBox *formBox = new QGroupBox("Doctor Details");
    formBox->setLayout(formColumn);
    formBox->setFixedWidth(320);

    // ---------- Right side: search bar and table ----------
    searchByBox = new QComboBox;
    searchByBox->addItem("Specialization", SEARCH_DOCTOR_BY_SPECIALIZATION);
    searchByBox->addItem("Name", SEARCH_DOCTOR_BY_NAME);
    searchByBox->addItem("Doctor ID", SEARCH_DOCTOR_BY_ID);

    searchEdit = new QLineEdit;
    searchEdit->setPlaceholderText("Search doctors...");

    QPushButton *searchButton = new QPushButton("Search");
    QPushButton *showAllButton = new QPushButton("Show All");

    QHBoxLayout *searchRow = new QHBoxLayout;
    searchRow->addWidget(new QLabel("Search by:"));
    searchRow->addWidget(searchByBox);
    searchRow->addWidget(searchEdit, 1);
    searchRow->addWidget(searchButton);
    searchRow->addWidget(showAllButton);

    table = new QTableWidget;
    setUpTable(table, { "ID", "Name", "Specialization", "Phone" });
    table->setColumnWidth(0, 70);
    table->setColumnWidth(1, 200);
    table->setColumnWidth(2, 170);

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
    idEdit->setObjectName("doctorIdEdit");
    nameEdit->setObjectName("doctorNameEdit");
    specializationBox->setObjectName("specializationBox");
    phoneEdit->setObjectName("doctorPhoneEdit");
    searchByBox->setObjectName("doctorSearchByBox");
    searchEdit->setObjectName("doctorSearchEdit");
    table->setObjectName("doctorTable");

    // ---------- Connections ----------
    connect(addButton, &QPushButton::clicked, this, &DoctorTab::onAdd);
    connect(updateButton, &QPushButton::clicked, this, &DoctorTab::onUpdate);
    connect(deleteButton, &QPushButton::clicked, this, &DoctorTab::onDelete);
    connect(clearButton, &QPushButton::clicked, this, &DoctorTab::onClear);
    connect(searchButton, &QPushButton::clicked, this, &DoctorTab::onSearch);
    connect(searchEdit, &QLineEdit::returnPressed, this, &DoctorTab::onSearch);
    connect(showAllButton, &QPushButton::clicked, this, &DoctorTab::onShowAll);
    connect(table, &QTableWidget::cellClicked, this, &DoctorTab::onRowClicked);

    refreshTable();
    onClear();
}

// Fills the table with the doctors at the given array indexes
void DoctorTab::showRows(const int indexes[], int count)
{
    table->setRowCount(count);
    for (int row = 0; row < count; row++) {
        const Doctor &d = doctors[indexes[row]];
        setCell(table, row, 0, QString::number(d.id));
        setCell(table, row, 1, toQ(d.name));
        setCell(table, row, 2, toQ(d.specialization));
        setCell(table, row, 3, toQ(d.phone));
    }

    if (count == doctorCount) {
        countLabel->setText(QString("%1 doctor(s)").arg(doctorCount));
    } else {
        countLabel->setText(QString("Showing %1 of %2 doctor(s)").arg(count).arg(doctorCount));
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

void DoctorTab::showMessage(const QString &text)
{
    messageLabel->setText(text);
}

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
    return true;
}

void DoctorTab::onAdd()
{
    messageLabel->clear();
    Doctor doctor;
    if (!readForm(doctor)) {
        return;
    }

    string error;
    if (!addDoctor(doctor, error)) {
        QMessageBox::warning(this, "Cannot Add Doctor", toQ(error));
        return;
    }

    refreshTable();
    onClear();
    showMessage(QString("Doctor %1 added.").arg(doctor.id));
    emit doctorsChanged();
}

void DoctorTab::onUpdate()
{
    messageLabel->clear();
    Doctor doctor;
    if (!readForm(doctor)) {
        return;
    }

    string error;
    if (!updateDoctor(doctor, error)) {
        QMessageBox::warning(this, "Cannot Update Doctor", toQ(error));
        return;
    }

    refreshTable();
    showMessage(QString("Doctor %1 updated.").arg(doctor.id));
    emit doctorsChanged();
}

void DoctorTab::onDelete()
{
    messageLabel->clear();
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

    refreshTable();
    onClear();
    showMessage(QString("%1 deleted.").arg(name));
    emit doctorsChanged();
}

void DoctorTab::onClear()
{
    idEdit->setText(QString::number(nextDoctorId()));
    nameEdit->clear();
    specializationBox->setCurrentIndex(-1);
    specializationBox->clearEditText();
    phoneEdit->clear();
    messageLabel->clear();
    table->clearSelection();
    nameEdit->setFocus();
}

void DoctorTab::onSearch()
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
}

void DoctorTab::onShowAll()
{
    searchEdit->clear();
    refreshTable();
}

// Clicking a row copies that doctor into the form for editing
void DoctorTab::onRowClicked(int row, int)
{
    QTableWidgetItem *idItem = table->item(row, 0);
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
    messageLabel->clear();
}
