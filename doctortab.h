#ifndef DOCTORTAB_H
#define DOCTORTAB_H

#include <QWidget>

#include "data.h"

class QComboBox;
class QLabel;
class QLineEdit;
class QTableWidget;

// The "Doctors" tab: a form on the left (add / update / delete) and a
// searchable table of all doctors on the right.
class DoctorTab : public QWidget
{
    Q_OBJECT

public:
    explicit DoctorTab(QWidget *parent = nullptr);

public slots:
    void refreshTable();          // shows every doctor again

signals:
    void doctorsChanged();        // a doctor was added, updated or deleted
    void statusMessage(const QString &message);   // feedback for the status bar

private slots:
    void onAdd();
    void onUpdate();
    void onDelete();
    void onClear();
    void onSearch();
    void onShowAll();
    void onRowClicked(int row, int column);

private:
    bool readForm(Doctor& doctor);
    void showRows(const int indexes[], int count);
    void showMessage(const QString& text);

    QLineEdit *idEdit;
    QLineEdit *nameEdit;
    QComboBox *specializationBox;
    QLineEdit *phoneEdit;
    QLabel *messageLabel;

    QComboBox *searchByBox;
    QLineEdit *searchEdit;
    QLabel *countLabel;
    QTableWidget *table;
};

#endif // DOCTORTAB_H
