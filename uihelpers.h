#ifndef UIHELPERS_H
#define UIHELPERS_H

// Small helpers shared by the Qt screens (doctor and appointment tabs,
// and the patient tab can use them too).

#include <QHeaderView>
#include <QLineEdit>
#include <QMessageBox>
#include <QString>
#include <QStringList>
#include <QTableWidget>

#include "database.h"

// std::string -> QString
inline QString toQ(const string& text)
{
    return QString::fromStdString(text);
}

// Reads a whole-number ID (greater than zero) from a text box.
// Shows a warning and returns false if the box is empty, has letters in it,
// or holds zero or a negative number.
inline bool readIdField(QWidget* parent, QLineEdit* field, const QString& label, int& id)
{
    string text = field->text().toStdString();
    if (isBlank(text)) {
        QMessageBox::warning(parent, "Missing " + label,
                             "Please enter the " + label + ".");
        field->setFocus();
        return false;
    }
    if (!parseInteger(text, id)) {
        QMessageBox::warning(parent, "Invalid " + label,
                             label + " must be a whole number (digits only).");
        field->setFocus();
        field->selectAll();
        return false;
    }
    if (id <= 0) {
        QMessageBox::warning(parent, "Invalid " + label,
                             label + " must be greater than zero.");
        field->setFocus();
        field->selectAll();
        return false;
    }
    return true;
}

// Gives a table the same read-only, whole-row-select look on every screen
inline void setUpTable(QTableWidget* table, const QStringList& headers)
{
    table->setColumnCount(headers.size());
    table->setHorizontalHeaderLabels(headers);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setAlternatingRowColors(true);
    table->setWordWrap(false);   // long names end in "..." instead of a squashed second line
    table->verticalHeader()->setVisible(false);
    table->horizontalHeader()->setStretchLastSection(true);
    table->horizontalHeader()->setHighlightSections(false);
}

inline void setCell(QTableWidget* table, int row, int column, const QString& text)
{
    table->setItem(row, column, new QTableWidgetItem(text));
}

#endif // UIHELPERS_H
