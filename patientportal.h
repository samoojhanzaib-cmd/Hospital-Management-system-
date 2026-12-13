#ifndef PATIENTPORTAL_H
#define PATIENTPORTAL_H

#include <QMainWindow>

class QComboBox;
class QDateEdit;
class QLabel;
class QStackedWidget;
class QTableWidget;

// What a patient sees after logging in: their details, a form to book an
// appointment with any doctor, and a list of their own appointments
// (which they can cancel).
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
    void updateSlotHints();   // marks times the chosen doctor already has

private:
    QWidget *buildDetailsCard();
    QWidget *buildBookingCard();
    QWidget *buildListCard();
    void refreshTable();

    int patientId;

    QComboBox *doctorBox;
    QDateEdit *dateEdit;
    QComboBox *timeBox;
    QLabel *feedbackLabel;

    QTableWidget *table;
    QStackedWidget *tableStack;      // the table, or an empty-state message
    QLabel *countLabel;
};

#endif // PATIENTPORTAL_H
