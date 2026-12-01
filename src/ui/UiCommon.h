#pragma once

#include "domain/Core.h"

#include <QString>
#include <exception>
#include <QStringList>
#include <QBrush>
#include <QColor>
#include <QHeaderView>
#include <QTableWidget>

class QWidget;

namespace UiMessages {

void showError(QWidget* parent, const AppException& error);
void showUnexpected(QWidget* parent, const std::exception& error);
void info(QWidget* parent, const QString& text);
void warning(QWidget* parent, const QString& text);
bool confirm(QWidget* parent, const QString& text);

template <class Action>
bool run(QWidget* parent, Action&& action)
{
    try {
        action();
        return true;
    } catch (const AppException& e) {
        showError(parent, e);
    } catch (const std::exception& e) {
        showUnexpected(parent, e);
    }
    return false;
}

}

class QDoubleSpinBox;
class QLineEdit;
class QWidget;

namespace UiValidators {

void setUsernameValidator(QLineEdit* edit);
void setPhoneValidator(QLineEdit* edit);
void setPersonNameValidator(QLineEdit* edit);
void setupMoneyBox(QDoubleSpinBox* box);

}

class FormErrors
{
public:
    void check(bool ok, QWidget* field, const QString& message);
    bool isEmpty() const { return m_messages.isEmpty(); }

    bool showIfAny(QWidget* parent) const;

private:
    QStringList m_messages;
    QWidget* m_firstInvalid = nullptr;
};

namespace Tables {

inline void setup(QTableWidget* table, const QStringList& headers)
{
    table->setColumnCount(static_cast<int>(headers.size()));
    table->setHorizontalHeaderLabels(headers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setAlternatingRowColors(true);
    table->verticalHeader()->setVisible(false);
    table->horizontalHeader()->setStretchLastSection(true);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
}

inline void clear(QTableWidget* table)
{
    table->setRowCount(0);
}

inline int addRow(QTableWidget* table, int id, const QStringList& cells)
{
    const int row = table->rowCount();
    table->insertRow(row);
    for (int c = 0; c < cells.size() && c < table->columnCount(); ++c) {
        auto* item = new QTableWidgetItem(cells.at(c));
        if (c == 0)
            item->setData(Qt::UserRole, id);
        table->setItem(row, c, item);
    }
    return row;
}

inline void colorRow(QTableWidget* table, int row, const QColor& background)
{
    for (int c = 0; c < table->columnCount(); ++c)
        if (auto* item = table->item(row, c)) {
            item->setBackground(QBrush(background));
            item->setForeground(QBrush(Qt::black));
        }
}

inline int selectedId(const QTableWidget* table)
{
    const int row = table->currentRow();
    if (row < 0 || !table->item(row, 0))
        return 0;
    return table->item(row, 0)->data(Qt::UserRole).toInt();
}

inline void finish(QTableWidget* table)
{
    table->resizeColumnsToContents();
    table->horizontalHeader()->setStretchLastSection(true);
}

}
