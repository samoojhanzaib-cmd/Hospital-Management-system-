#ifndef PATIENTFORM_H
#define PATIENTFORM_H

#include <QWidget>

#include "data.h"

class QComboBox;
class QLabel;
class QLineEdit;
class QStackedWidget;
class QTableWidget;

// The "Patients" tab: a form on the left (add / update / delete) and a
// searchable list of patients on the right.
class PatientForm : public QWidget
{
    Q_OBJECT

public:
    explicit PatientForm(QWidget *parent = nullptr);

public slots:
    void refreshTable();          // shows every patient again

signals:
    void patientsChanged();       // a patient was added, updated or deleted
    void statusMessage(const QString &message);   // feedback for the status bar

private slots:
    void onAdd();
    void onUpdate();
    void onDelete();
    void onClear();
    void onSearch();
    void onShowAll();
    void onRowClicked(int row, int column);
    void onSearchModeChanged(int index);

private:
    QWidget *buildFormBox();
    QWidget *buildListBox();
    bool readForm(Patient &patient);
    void showRows(const int indexes[], int count);
    void showFeedback(const QString &text);
    void setEditing(int patientId);  // 0 = adding a new patient

    int editingId;                   // patient loaded into the form, or 0

    QLabel *formTitle;               // "New patient" or "Edit patient #id"
    QLineEdit *idEdit;
    QLineEdit *nameEdit;
    QLineEdit *ageEdit;
    QLineEdit *diseaseEdit;
    QLineEdit *passwordEdit;         // the patient's portal password
    QLabel *feedbackLabel;

    QComboBox *searchByBox;
    QLineEdit *searchEdit;
    QLabel *countLabel;
    QStackedWidget *tableStack;      // the table, or an empty-state message
    QTableWidget *table;
};

#endif // PATIENTFORM_H
