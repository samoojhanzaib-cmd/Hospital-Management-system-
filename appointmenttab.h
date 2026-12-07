#ifndef APPOINTMENTTAB_H
#define APPOINTMENTTAB_H

#include <QWidget>

#include "data.h"

class QComboBox;
class QDateEdit;
class QGroupBox;
class QLabel;
class QLineEdit;
class QStackedWidget;
class QTableWidget;

// The "Appointments" tab: a form on the left (book, reschedule, cancel) and
// a searchable list of appointments on the right.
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
    void onSearchModeChanged(int index);
    void updatePatientInfo();
    void updateDoctorInfo();
    void updateSlotHints();      // marks time slots the chosen doctor already has

private:
    QWidget *buildFormBox();
    QWidget *buildListBox();
    void refreshTable();
    void showRows(const int indexes[], int count);
    void showFeedback(const QString &text);
    void setEditing(int appointmentId);   // 0 = booking a new appointment
    string selectedDate() const;
    string selectedTime() const;
    string today() const;

    int editingId;                        // appointment loaded into the form, or 0

    QGroupBox *formBox;                   // title: "New appointment" or "Edit appointment #id"
    QLineEdit *appointmentIdEdit;
    QLineEdit *patientIdEdit;
    QLabel *patientInfoLabel;
    QLineEdit *doctorIdEdit;
    QLabel *doctorInfoLabel;
    QDateEdit *dateEdit;
    QComboBox *timeBox;
    QLabel *feedbackLabel;

    QComboBox *searchByBox;
    QLineEdit *searchEdit;
    QLabel *countLabel;
    QStackedWidget *tableStack;           // the table, or an empty-state message
    QTableWidget *table;
};

#endif // APPOINTMENTTAB_H
