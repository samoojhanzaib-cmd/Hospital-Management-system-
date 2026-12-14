#ifndef DOCTORTAB_H
#define DOCTORTAB_H

// doctortab.h
// The "Doctors" tab in the admin window: a form on the left for adding,
// updating and deleting doctors, and a table of doctors on the right.

#include <QWidget>

#include "data.h"

class QComboBox;
class QLineEdit;
class QTableWidget;

class DoctorTab : public QWidget
{
    Q_OBJECT

public:
    explicit DoctorTab(QWidget *parent = nullptr);

public slots:
    void refreshTable();   // shows every doctor again

signals:
    void doctorsChanged(); // a doctor was added, updated or deleted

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
    bool readForm(Doctor &doctor);
    void showRows(const int indexes[], int count);

    // The form
    QLineEdit *idEdit;
    QLineEdit *nameEdit;
    QComboBox *specializationBox;
    QLineEdit *phoneEdit;
    QLineEdit *passwordEdit;

    // The search row and the table
    QComboBox *searchByBox;
    QLineEdit *searchEdit;
    QTableWidget *table;
};

#endif // DOCTORTAB_H
