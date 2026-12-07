#ifndef UIHELPERS_H
#define UIHELPERS_H

// Small helpers shared by the Qt screens. The look of every widget comes
// from style/app.qss; these helpers only tag widgets with the property
// names that stylesheet understands (role, variant, tone).

#include <QFrame>
#include <QHeaderView>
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

// variant: "primary", "secondary", "danger" or "ghost"
inline QPushButton* makeButton(const QString& text, const char* variant)
{
    QPushButton* button = new QPushButton(text);
    button->setProperty("variant", variant);
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

// A label with a stylesheet role such as "cardTitle" or "hint"
inline QLabel* makeLabel(const QString& text, const char* role)
{
    QLabel* label = new QLabel(text);
    label->setProperty("role", role);
    return label;
}

// A white rounded panel that groups related controls
inline QFrame* makeCard()
{
    QFrame* card = new QFrame;
    card->setProperty("role", "card");
    return card;
}

// A 1px horizontal line
inline QFrame* makeDivider()
{
    QFrame* line = new QFrame;
    line->setProperty("role", "divider");
    return line;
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
    table->setShowGrid(false);
    table->setWordWrap(false);   // long names end in "..." instead of a squashed second line
    table->setFrameShape(QFrame::NoFrame);
    table->setFocusPolicy(Qt::NoFocus);
    table->setMouseTracking(true);  // enables the row hover colour
    table->verticalHeader()->setVisible(false);
    table->verticalHeader()->setDefaultSectionSize(40);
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
