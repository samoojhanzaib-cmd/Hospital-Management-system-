#ifndef UIHELPERS_H
#define UIHELPERS_H

// uihelpers.h
// Small helper functions used by all the Qt screens, so we do not repeat
// the same few lines in every file. The colours and borders themselves
// are in style/app.qss.

#include <QApplication>
#include <QComboBox>
#include <QDateEdit>
#include <QDateTime>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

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

// The date and time right now, for example "2026-12-14 15:30"
inline string nowText()
{
    return QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm").toStdString();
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

// The card on the left of each admin tab: a title, the form, and four
// buttons in two rows of two.
inline QFrame* makeFormCard(const QString& title, int width, QFormLayout* form,
                            QPushButton* button1, QPushButton* button2,
                            QPushButton* button3, QPushButton* button4)
{
    QGridLayout* buttons = new QGridLayout;
    buttons->addWidget(button1, 0, 0);
    buttons->addWidget(button2, 0, 1);
    buttons->addWidget(button3, 1, 0);
    buttons->addWidget(button4, 1, 1);

    QFrame* card = makeCard();
    card->setFixedWidth(width);
    QVBoxLayout* layout = new QVBoxLayout(card);
    layout->addWidget(makeLabel(title, "sectionTitle"));
    layout->addLayout(form);
    layout->addLayout(buttons);
    layout->addStretch(1);   // keeps the form at the top of the card
    return card;
}

// The card on the right of each admin tab: a title, the search row and the
// table. The search row is [Search by] [text box] [Search] [Show All].
inline QFrame* makeListCard(const QString& title, QComboBox* searchByBox, QLineEdit* searchEdit,
                            QPushButton* searchButton, QPushButton* showAllButton,
                            QTableWidget* table)
{
    QHBoxLayout* searchRow = new QHBoxLayout;
    searchRow->addWidget(new QLabel("Search by:"));
    searchRow->addWidget(searchByBox);
    searchRow->addWidget(searchEdit, 1);
    searchRow->addWidget(searchButton);
    searchRow->addWidget(showAllButton);

    // Pressing Enter in the search box works the same as clicking Search
    QObject::connect(searchEdit, &QLineEdit::returnPressed, searchButton, &QPushButton::click);

    QFrame* card = makeCard();
    QVBoxLayout* layout = new QVBoxLayout(card);
    layout->addWidget(makeLabel(title, "sectionTitle"));
    layout->addLayout(searchRow);
    layout->addWidget(table);
    return card;
}

// Log Out ends app.exec() in main.cpp with this number, so main() knows to
// show the login screen again. Closing the window with the X gives 0.
const int LOGGED_OUT = 1;

// The bar at the top of every window: who is logged in, and Log Out.
inline QWidget* makeHeader(const QString& loggedInAs)
{
    QPushButton* logoutButton = makeButton("Log Out");
    QObject::connect(logoutButton, &QPushButton::clicked, []() { QApplication::exit(LOGGED_OUT); });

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
inline void setCell(QTableWidget* table, int row, int column, const QString& text)
{
    table->setItem(row, column, new QTableWidgetItem(text));
}

// Fills a whole row, one text for each column from left to right
inline void setRow(QTableWidget* table, int row, const QStringList& texts)
{
    for (int column = 0; column < texts.size(); column++) {
        setCell(table, row, column, texts[column]);
    }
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

// How many appointments this person still has from today onwards that are
// not done yet. searchBy says if the ID is a patient's or a doctor's.
inline int countUpcoming(int searchBy, int id)
{
    int found[MAX_APPOINTMENTS];
    int count = searchAppointments(searchBy, to_string(id), found);

    int upcoming = 0;
    for (int i = 0; i < count; i++) {
        const Appointment& a = appointments[found[i]];
        // Dates are YYYY-MM-DD, so ">=" on the text works like on real dates
        if (a.date >= todayText() && a.status == STATUS_BOOKED) {
            upcoming++;
        }
    }
    return upcoming;
}

// Asks "are you sure?" and cancels the appointment. Returns true if it was
// cancelled, so the screen knows that its table has to be redrawn.
inline bool askAndCancel(QWidget* parent, int id, const QString& question)
{
    // No point asking about something we cannot cancel anyway
    if (appointments[findAppointmentIndex(id)].status == STATUS_COMPLETED) {
        QMessageBox::warning(parent, "Cannot Cancel", "This appointment is already completed.");
        return false;
    }
    if (QMessageBox::question(parent, "Cancel Appointment", question) != QMessageBox::Yes) {
        return false;
    }

    string error;
    if (!cancelAppointment(id, error)) {
        QMessageBox::warning(parent, "Cannot Cancel", toQ(error));
        return false;
    }
    return true;
}

// A date box with a small calendar, and the date in it as "YYYY-MM-DD"
inline QDateEdit* makeDateBox()
{
    QDateEdit* dateBox = new QDateEdit;
    dateBox->setDisplayFormat("yyyy-MM-dd");
    dateBox->setCalendarPopup(true);
    return dateBox;
}

inline string chosenDate(QDateEdit* dateBox)
{
    return dateBox->date().toString("yyyy-MM-dd").toStdString();
}

// The time picked in a time box, without the "(booked)" text
inline string chosenTime(QComboBox* timeBox)
{
    return timeBox->currentData().toString().toStdString();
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
        timeBox->setItemText(i, taken ? slot + " (booked)" : slot);
    }
}

#endif // UIHELPERS_H
