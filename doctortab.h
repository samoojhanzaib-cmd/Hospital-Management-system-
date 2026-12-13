#ifndef DOCTORTAB_H
#define DOCTORTAB_H

#include <QWidget>

#include "data.h"

class QComboBox;
class QLabel;
class QLineEdit;
class QStackedWidget;
class QTableWidget;

// The "Doctors" tab: a form on the left (add / update / delete) and a
// searchable list of doctors on the right.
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
    void onSearchModeChanged(int index);

private:
    QWidget *buildFormBox();
    QWidget *buildListBox();
    bool readForm(Doctor &doctor);
    void showRows(const int indexes[], int count);
    void showFeedback(const QString &text);
    void setEditing(int doctorId);   // 0 = adding a new doctor

    int editingId;                   // doctor loaded into the form, or 0

    QLabel *formTitle;               // "New doctor" or "Edit doctor #id"
    QLineEdit *idEdit;
    QLineEdit *nameEdit;
    QComboBox *specializationBox;
    QLineEdit *phoneEdit;
    QLineEdit *passwordEdit;         // the doctor's portal password
    QLabel *feedbackLabel;

    QComboBox *searchByBox;
    QLineEdit *searchEdit;
    QLabel *countLabel;
    QStackedWidget *tableStack;      // the table, or an empty-state message
    QTableWidget *table;
};

#endif // DOCTORTAB_H
