#ifndef PATIENTPORTAL_H
#define PATIENTPORTAL_H

// patientportal.h
// What a patient sees after logging in: their details, a form to book an
// appointment with any doctor, and a table of their own appointments,
// which they can cancel.

#include <QMainWindow>

class QComboBox;
class QDateEdit;
class QTableWidget;

class PatientPortal : public QMainWindow
{
    Q_OBJECT

public:
    explicit PatientPortal(int patientId, QWidget *parent = nullptr);

signals:
    void logoutRequested();

private slots:
    void onBook();
    void onCancel();
    void updateBookedSlots();   // marks the times the chosen doctor already has

private:
    QWidget *buildDetailsCard();
    QWidget *buildBookingCard();
    QWidget *buildAppointmentsCard();
    void refreshTable();

    int patientId;              // the patient who is logged in

    QComboBox *doctorBox;
    QDateEdit *dateEdit;
    QComboBox *timeBox;
    QTableWidget *table;
};

#endif // PATIENTPORTAL_H
