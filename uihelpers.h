#ifndef UIHELPERS_H
#define UIHELPERS_H

// Small helpers shared by the Qt screens. The look of every widget comes
// from style/app.qss; these helpers only tag widgets with the property
// names that stylesheet understands (role, variant, tone).

#include <QColor>
#include <QDate>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLocale>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QString>
#include <QStringList>
#include <QStyle>
#include <QTableWidget>

#include "database.h"

// std::string -> QString
inline QString toQ(const string& text)
{
    return QString::fromStdString(text);
}

// Re-applies the stylesheet after a property changed while the app runs
inline void repolish(QWidget* widget)
{
    widget->style()->unpolish(widget);
    widget->style()->polish(widget);
    widget->update();
}

// tone: "success", "danger", "warning", "neutral" or "" (none)
inline void setTone(QWidget* widget, const char* tone)
{
    widget->setProperty("tone", tone);
    repolish(widget);
}

// variant: "primary" (the main action), "danger" (deletes something)
// or "" for a normal button
inline QPushButton* makeButton(const QString& text, const char* variant = "")
{
    QPushButton* button = new QPushButton(text);
    button->setProperty("variant", variant);
    return button;
}

// A label with a stylesheet role such as "hint" or "feedback"
inline QLabel* makeLabel(const QString& text, const char* role)
{
    QLabel* label = new QLabel(text);
    label->setProperty("role", role);
    return label;
}


// A flat white panel with a thin border that groups related controls
inline QFrame* makeCard()
{
    QFrame* card = new QFrame;
    card->setProperty("role", "card");
    return card;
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
    table->setShowGrid(false);    // rows are separated by a thin line in app.qss
    table->setWordWrap(false);   // long names end in "..." instead of a squashed second line
    table->setFocusPolicy(Qt::NoFocus);
    table->setMouseTracking(true);  // needed for the row hover colour
    table->verticalHeader()->setVisible(false);
    table->verticalHeader()->setDefaultSectionSize(36);
    table->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    table->horizontalHeader()->setHighlightSections(false);
    table->horizontalHeader()->setStretchLastSection(true);
}

inline QTableWidgetItem* setCell(QTableWidget* table, int row, int column, const QString& text)
{
    QTableWidgetItem* item = new QTableWidgetItem(text);
    table->setItem(row, column, item);
    return item;
}

// "2026-12-14" -> "Mon 14 Dec 2026"
inline QString friendlyDate(const string& date)
{
    QDate d = QDate::fromString(toQ(date), "yyyy-MM-dd");
    return d.isValid() ? QLocale(QLocale::English).toString(d, "ddd d MMM yyyy") : toQ(date);
}

// Today's date as "YYYY-MM-DD"
inline string todayText()
{
    return QDate::currentDate().toString("yyyy-MM-dd").toStdString();
}

// The ID in the first column of the selected table row, or 0 if no row is selected
inline int selectedRowId(QTableWidget* table)
{
    QList<QTableWidgetItem*> items = table->selectedItems();
    if (items.isEmpty()) {
        return 0;
    }
    QTableWidgetItem* idItem = table->item(items.first()->row(), 0);
    return idItem == nullptr ? 0 : idItem->text().toInt();
}

// The slim white strip at the top of every window:
//   "Hospital Management System  |  <portal>"      <info>   [Log out]
inline QFrame* makeTopBar(const QString& portal, QLabel* info, QPushButton* logoutButton)
{
    QFrame* bar = new QFrame;
    bar->setProperty("role", "topbar");
    bar->setFixedHeight(44);

    QHBoxLayout* layout = new QHBoxLayout(bar);
    layout->setContentsMargins(16, 0, 12, 0);
    layout->setSpacing(10);
    layout->addWidget(makeLabel("Hospital Management System", "appName"));
    layout->addWidget(makeLabel("|", "summary"));
    layout->addWidget(makeLabel(portal, "summary"));
    layout->addStretch(1);
    layout->addWidget(info);
    layout->addSpacing(6);
    layout->addWidget(logoutButton);
    return bar;
}

// Text colour for an appointment status in tables
inline QColor statusColorFor(const QString& status)
{
    if (status == "Today") {
        return QColor("#A16207");
    }
    if (status == "Upcoming") {
        return QColor("#15803D");
    }
    if (status == "Completed") {
        return QColor("#18181B");
    }
    return QColor("#6B7280");
}

// Highlights the row whose first column holds this ID (if it is shown)
inline void selectRowWithId(QTableWidget* table, int id)
{
    QString wanted = QString::number(id);
    for (int row = 0; row < table->rowCount(); row++) {
        QTableWidgetItem* item = table->item(row, 0);
        if (item != nullptr && item->text() == wanted) {
            table->selectRow(row);
            table->scrollToItem(item);
            return;
        }
    }
    table->clearSelection();
}

#endif // UIHELPERS_H
