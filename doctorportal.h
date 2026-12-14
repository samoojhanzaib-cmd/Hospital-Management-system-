#ifndef DOCTORPORTAL_H
#define DOCTORPORTAL_H

// doctorportal.h
// What a doctor sees after logging in: a table of their own appointments,
// with each patient's age and disease. They can mark an appointment as
// completed, or cancel it.

#include <QMainWindow>

class QTableWidget;

class DoctorPortal : public QMainWindow
{
    Q_OBJECT

public:
    explicit DoctorPortal(int doctorId, QWidget *parent = nullptr);

signals:
    void logoutRequested();

private slots:
    void onComplete();
    void onCancel();

private:
    void refreshTable();

    int doctorId;          // the doctor who is logged in
    QTableWidget *table;
};

#endif // DOCTORPORTAL_H
