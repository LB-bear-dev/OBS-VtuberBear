// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#include "Editor/AttributeRow.h"

#include <QtCore/QSignalBlocker>

#include "PCH.h"
#include "Editor/Strings.h"
#include "ui_AttributeRow.h"

using namespace CharacterControlEditor;
using namespace CharacterControlOBS;

AttributeRow::AttributeRow(const Attribute& Source, QWidget* Parent) : QWidget(Parent), QtUi(std::make_unique<Ui::AttributeRow>())
{
	QtUi->setupUi(this);

	ShowName(Source.Name);
	ShowValue(Source.Get());

	connect(QtUi->nameEdit, &QLineEdit::editingFinished, this, [this]()
	{
		Q_EMIT NameEdited(QtUi->nameEdit->text());
	});
	connect(QtUi->typeCombo, &QComboBox::activated, this, &AttributeRow::TypePicked);
	connect(QtUi->boolEdit, &QCheckBox::toggled, this, [this](bool Checked)
	{
		Q_EMIT ValueChanged(Checked);
	});
	connect(QtUi->numberEdit, &QDoubleSpinBox::valueChanged, this, [this](double Number)
	{
		Q_EMIT ValueChanged(Number);
	});
	connect(QtUi->textEdit, &QLineEdit::textChanged, this, [this](const QString& Text)
	{
		Q_EMIT ValueChanged(ToStr(Text));
	});
	connect(QtUi->removeButton, &QToolButton::clicked, this, &AttributeRow::RemoveClicked);
}

AttributeRow::~AttributeRow() = default;

void AttributeRow::ShowName(StrIdRef Name) const
{
	QtUi->nameEdit->setText(ToQString(Name));
}

void AttributeRow::ShowValue(const Attribute::Value& Value) const
{
	const QSignalBlocker BoolBlocker(QtUi->boolEdit);
	const QSignalBlocker NumberBlocker(QtUi->numberEdit);
	const QSignalBlocker TextBlocker(QtUi->textEdit);

	const int TypeIndex = static_cast<int>(Value.index());
	QtUi->typeCombo->setCurrentIndex(TypeIndex);
	QtUi->valueStack->setCurrentIndex(TypeIndex);
	
	// Routes the attribute value type to the appropriate UI
	switch(TypeIndex)
	{
		case 0 :
			QtUi->boolEdit->setChecked(get<bool>(Value));
			break;
		case 1 :
			QtUi->numberEdit->setValue(get<double>(Value));
			break;
		case 2 :
			QtUi->textEdit->setText(ToQString(get<Str>(Value)));
	}
}

void AttributeRow::FocusName() const
{
	QtUi->nameEdit->setFocus();
	QtUi->nameEdit->selectAll();
}

void AttributeRow::TypePicked(int TypeIndex)
{
	if(TypeIndex != QtUi->valueStack->currentIndex())
	{
		Q_EMIT TypeChanged(TypeIndex);
	}
}
