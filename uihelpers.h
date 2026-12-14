#ifndef UIHELPERS_H
#define UIHELPERS_H

// uihelpers.h
// Small helper functions used by all the Qt screens, so we do not repeat
// the same few lines in every file. The colours and borders themselves
// are in style/app.qss.

#include <QComboBox>
#include <QDate>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QStyle>
#include <QTableWidget>

#include "appointments.h"
#include "database.h"

// Qt uses QString and our logic uses std::string, so we convert a lot
inline QString toQ(const string& text)
{
    return QString::fromStdString(text);
}

// Today's date as "YYYY-MM-DD", the same format the appointments use
inline string todayText()
{
    return QDate::currentDate().toString("yyyy-MM-dd").toStdString();
}

// A push button. 'variant' picks the style from app.qss:
// "primary" for the main action (black), "danger" for delete/cancel (red),
// or nothing for a normal button.
inline QPushButton* makeButton(const QString& text, const char* variant = "")
{
    QPushButton* button = new QPushButton(text);
    button->setProperty("variant", variant);
    return button;
}

// A label with a 'role' that app.qss uses to style it, e.g. "sectionTitle"
inline QLabel* makeLabel(const QString& text, const char* role)
{
    QLabel* label = new QLabel(text);
    label->setProperty("role", role);
    return label;
}

// A white box with a thin border, used to group a form or a table
inline QFrame* makeCard()
{
    QFrame* card = new QFrame;
    card->setProperty("role", "card");
    return card;
}

// Changes a label's colour (e.g. "success" = green) while the program runs.
// Qt only reads the stylesheet again if we "unpolish" and "polish" it.
inline void setTone(QWidget* widget, const char* tone)
{
    widget->setProperty("tone", tone);
    widget->style()->unpolish(widget);
    widget->style()->polish(widget);
}

// The bar at the top of every window: who is logged in, and Log Out.
inline QWidget* makeHeader(const QString& loggedInAs, QPushButton* logoutButton)
{
    QWidget* header = new QWidget;
    QHBoxLayout* layout = new QHBoxLayout(header);
    layout->setContentsMargins(16, 10, 16, 0);
    layout->addWidget(new QLabel("Logged in as: " + loggedInAs));
    layout->addStretch(1);   // pushes the button to the right
    layout->addWidget(logoutButton);
    return header;
}

// Reads an ID typed into a text box. If the box is empty, has letters in
// it, or the number is 0 or less, it shows a warning and returns false.
inline bool readIdField(QWidget* parent, QLineEdit* field, const QString& label, int& id)
{
    if (isBlank(field->text().toStdString())) {
        QMessageBox::warning(parent, "Missing " + label, "Please enter the " + label + ".");
        field->setFocus();
        return false;
    }
    if (!parseInteger(field->text().toStdString(), id) || id <= 0) {
        QMessageBox::warning(parent, "Invalid " + label,
                             label + " must be a whole number greater than zero.");
        field->setFocus();
        return false;
    }
    return true;
}

// Sets up a table the same way on every screen: column titles, read-only
// cells, and clicking selects the whole row.
inline void setUpTable(QTableWidget* table, const QStringList& headers)
{
    table->setColumnCount(headers.size());
    table->setHorizontalHeaderLabels(headers);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->verticalHeader()->setVisible(false);   // hide the row numbers on the left
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    // The ID column only holds short numbers, so it only gets the space it
    // needs and the other columns (names, diseases...) get the rest
    table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
}

// Puts some text into one cell of a table
inline QTableWidgetItem* setCell(QTableWidget* table, int row, int column, const QString& text)
{
    QTableWidgetItem* item = new QTableWidgetItem(text);
    table->setItem(row, column, item);
    return item;
}

// Every table has the ID in column 0. This returns the ID of the row the
// user clicked on, or 0 if no row is selected.
inline int selectedRowId(QTableWidget* table)
{
    int row = table->currentRow();
    if (row < 0 || table->item(row, 0) == nullptr) {
        return 0;
    }
    return table->item(row, 0)->text().toInt();
}

// Highlights the row that has this ID in column 0
inline void selectRowWithId(QTableWidget* table, int id)
{
    for (int row = 0; row < table->rowCount(); row++) {
        if (table->item(row, 0)->text().toInt() == id) {
            table->selectRow(row);
            return;
        }
    }
    table->clearSelection();
}

// Fills a drop-down with half-hour time slots from 09:00 to 16:30.
// The real time ("10:00") is stored as the item's data, so we can change
// the text the user sees to "10:00 (booked)" without losing the time.
inline void fillTimeSlots(QComboBox* timeBox)
{
    for (int hour = 9; hour <= 16; hour++) {
        QString h = QString::number(hour).rightJustified(2, '0');   // 9 -> "09"
        timeBox->addItem(h + ":00", h + ":00");
        timeBox->addItem(h + ":30", h + ":30");
    }
}

// Adds "(booked)" after every time this doctor already has on this date.
// ignoreId is the appointment being rescheduled, so it does not count.
inline void markBookedSlots(QComboBox* timeBox, int doctorId, const string& date, int ignoreId)
{
    for (int i = 0; i < timeBox->count(); i++) {
        QString slot = timeBox->itemData(i).toString();
        bool taken = findDoctorClash(doctorId, date, slot.toStdString(), ignoreId) != -1;
        if (taken) {
            timeBox->setItemText(i, slot + " (booked)");
        } else {
            timeBox->setItemText(i, slot);
        }
    }
}

#endif // UIHELPERS_H
