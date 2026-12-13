#ifndef DOCTORPORTAL_H
#define DOCTORPORTAL_H

#include <QMainWindow>

class QComboBox;
class QLabel;
class QStackedWidget;
class QTableWidget;

// What a doctor sees after logging in: their own schedule with each
// patient's details. They can mark an appointment as completed or cancel it.
class DoctorPortal : public QMainWindow
{
    Q_OBJECT

public:
    explicit DoctorPortal(int doctorId, QWidget *parent = nullptr);

signals:
    void logoutRequested();

private slots:
    void refreshTable();
    void onComplete();
    void onCancel();

private:
    int doctorId;

    QLabel *summaryLabel;            // "2 today  •  3 upcoming" in the top bar
    QComboBox *filterBox;            // which appointments to show
    QTableWidget *table;
    QStackedWidget *tableStack;      // the table, or an empty-state message
    QLabel *countLabel;
};

#endif // DOCTORPORTAL_H
