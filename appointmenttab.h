#ifndef APPOINTMENTTAB_H
#define APPOINTMENTTAB_H

// appointmenttab.h
// The "Appointments" tab in the admin window: a form on the left for
// booking, rescheduling and cancelling, and a table of appointments on
// the right.

#include <QWidget>

#include "data.h"

class QComboBox;
class QDateEdit;
class QLineEdit;
class QTableWidget;

class AppointmentTab : public QWidget
{
    Q_OBJECT

public:
    explicit AppointmentTab(QWidget *parent = nullptr);

public slots:
    // Redraws the whole tab. The main window calls this when patients or
    // doctors change, because the drop-downs and the table show their names.
    void refreshAll();

signals:
    void appointmentsChanged();

private slots:
    void onBook();
    void onReschedule();
    void onCancel();
    void onClear();
    void onSearch();
    void onShowAll();
    void onRowClicked(int row);
    void updateBookedSlots();   // marks the times the chosen doctor already has

private:
    QWidget *buildForm();
    QWidget *buildList();
    void fillPatientAndDoctorBoxes();
    void refreshTable();
    void showRows(const int indexes[], int count);
    string selectedDate();
    string selectedTime();

    // The form
    QLineEdit *appointmentIdEdit;   // read-only, shows which appointment is selected
    QComboBox *patientBox;
    QComboBox *doctorBox;
    QDateEdit *dateEdit;
    QComboBox *timeBox;

    // The search row and the table
    QComboBox *searchByBox;
    QLineEdit *searchEdit;
    QTableWidget *table;
};

#endif // APPOINTMENTTAB_H
