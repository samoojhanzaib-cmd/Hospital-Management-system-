#ifndef PATIENTFORM_H
#define PATIENTFORM_H

// patientform.h
// The "Patients" tab in the admin window: a form on the left for adding,
// updating and deleting patients, and a table of patients on the right.

#include <QWidget>

#include "data.h"

class QComboBox;
class QLineEdit;
class QTableWidget;

class PatientForm : public QWidget
{
    Q_OBJECT

public:
    explicit PatientForm(QWidget *parent = nullptr);

public slots:
    void refreshTable();     // shows every patient again

signals:
    void patientsChanged();  // a patient was added, updated or deleted

private slots:
    // One slot for each button, plus clicking on a row
    void onAdd();
    void onUpdate();
    void onDelete();
    void onClear();
    void onSearch();
    void onShowAll();
    void onRowClicked(int row);

private:
    QWidget *buildForm();
    QWidget *buildList();
    bool readForm(Patient &patient);
    void showRows(const int indexes[], int count);

    // The form
    QLineEdit *idEdit;
    QLineEdit *nameEdit;
    QLineEdit *ageEdit;
    QLineEdit *diseaseEdit;
    QLineEdit *passwordEdit;   // the password for the patient portal

    // The search row and the table
    QComboBox *searchByBox;
    QLineEdit *searchEdit;
    QTableWidget *table;
};

#endif // PATIENTFORM_H
