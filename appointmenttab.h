#ifndef APPOINTMENTTAB_H
#define APPOINTMENTTAB_H

#include <QWidget>

#include "data.h"

class QComboBox;
class QDateEdit;
class QLabel;
class QLineEdit;
class QTableWidget;

// The "Appointments" tab: book, reschedule and cancel appointments on the
// left, and a searchable table of every appointment on the right.
class AppointmentTab : public QWidget
{
    Q_OBJECT

public:
    explicit AppointmentTab(QWidget *parent = nullptr);

public slots:
    // Redraws everything; call it when patients or doctors change, since the
    // table shows their names.
    void refreshAll();

signals:
    void appointmentsChanged();
    void statusMessage(const QString &message);   // feedback for the status bar

private slots:
    void onBook();
    void onReschedule();
    void onCancel();
    void onClear();
    void onSearch();
    void onShowAll();
    void onRowClicked(int row, int column);
    void updatePatientInfo();
    void updateDoctorInfo();
    void updateSlotHints();      // marks time slots the chosen doctor already has

private:
    void refreshTable();
    void showRows(const int indexes[], int count);
    void showMessage(const QString& text);
    string selectedDate() const;
    string selectedTime() const;
    string today() const;

    QLineEdit *appointmentIdEdit;
    QLineEdit *patientIdEdit;
    QLabel *patientInfoLabel;
    QLineEdit *doctorIdEdit;
    QLabel *doctorInfoLabel;
    QDateEdit *dateEdit;
    QComboBox *timeBox;
    QLabel *messageLabel;

    QComboBox *searchByBox;
    QLineEdit *searchEdit;
    QLabel *countLabel;
    QTableWidget *table;
};

#endif // APPOINTMENTTAB_H
