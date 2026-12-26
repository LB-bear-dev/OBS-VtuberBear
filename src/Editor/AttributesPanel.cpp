// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#include "Editor/AttributesPanel.h"

#include "PCH.h"
#include "Editor/AttributeRow.h"
#include "Editor/Strings.h"
#include "ui_AttributesPanel.h"

using namespace CharacterControlEditor;
using namespace CharacterControlOBS;

AttributesPanel::AttributesPanel(QWidget* Parent) : QWidget(Parent), QtUi(std::make_unique<Ui::AttributesPanel>())
{
	QtUi->setupUi(this);

	connect(QtUi->addButton, &QPushButton::clicked, this, &AttributesPanel::AddAttributeClicked);

	RefreshAttributeRows();
}

AttributesPanel::~AttributesPanel() = default;

const AttributeList& AttributesPanel::GetAttributes() const
{
	return EditorAttributes;
}

void AttributesPanel::RefreshAttributeRows()
{
	for(AttributeRow* Row : Rows)
	{
		delete Row;
	}
	Rows.clear();

	for(const Attribute& Source : EditorAttributes)
	{
		const int Index = static_cast<int>(Rows.size());
		auto* Row = new AttributeRow(Source, QtUi->rowsContents);
		QtUi->rowsLayout->insertWidget(Index, Row);
		Rows.push_back(Row);

		connect(Row, &AttributeRow::NameEdited, this, [this, Index](const QString& NewName)
		{
			SetAttributeName(Index, NewName);
		});
		connect(Row, &AttributeRow::TypeChanged, this, [this, Index](int TypeIndex)
		{
			SetAttributeType(Index, TypeIndex);
		});
		connect(Row, &AttributeRow::ValueChanged, this, [this, Index](const Attribute::Value& NewValue)
		{
			SetAttributeValue(Index, NewValue);
		});
		connect(Row, &AttributeRow::RemoveClicked, this, [this, Index]()
		{
			RemoveAttributeClicked(Index);
		}, Qt::QueuedConnection);
	}
}

void AttributesPanel::AddAttributeClicked()
{
	const int NewIndex = static_cast<int>(EditorAttributes().size());
	EditorAttributes.Add(NewIndex, u8"Attribute");
	RefreshAttributeRows();
	
	// Focus the newly added line
	Rows[NewIndex]->FocusName();
	
	Q_EMIT AttributesChanged();
}

void AttributesPanel::RemoveAttributeClicked(int Index)
{
	EditorAttributes.RemoveAt(Index);
	RefreshAttributeRows();
	
	Q_EMIT AttributesChanged();
}

void AttributesPanel::SetAttributeName(int Index, const QString& NewName)
{
	if(EditorAttributes.IndexInBounds(Index))
	{
		if(!EditorAttributes.Rename(EditorAttributes[Index].Name, ToStr(NewName)))
		{
			// Undo naming if the name fails (duplicate names)
			Rows[Index]->ShowName(EditorAttributes[Index].Name);
			StatusMessage(QString("Could not rename %2 to %1").arg(ToStr(NewName)).arg(EditorAttributes[Index].Name));
		}
	}
	
	Q_EMIT AttributesChanged();
}

void AttributesPanel::SetAttributeType(int Index, int TypeIndex)
{
	if(EditorAttributes.IndexInBounds(Index))
	{
		const int OldTypeIndex = static_cast<int>(EditorAttributes[Index].Get().index());
		if(TypeIndex != OldTypeIndex)
		{
			// Set to default of each type
			switch(TypeIndex)
			{
				case 0 :
					EditorAttributes[Index].SetUnsafe(false);
					Rows[Index]->ShowValue(false);
					break;
				case 1 :
					EditorAttributes[Index].SetUnsafe(0.0);
					Rows[Index]->ShowValue(0.0);
					break;
				case 2 :
					EditorAttributes[Index].SetUnsafe(Str());
					Rows[Index]->ShowValue(Str());
			}
		}
	}
	
	Q_EMIT AttributesChanged();
}

void AttributesPanel::SetAttributeValue(int Index, const Attribute::Value& NewValue)
{
	if(EditorAttributes.IndexInBounds(Index))
	{
		EditorAttributes[Index].Set(NewValue);
	}
	
	Q_EMIT AttributesChanged();
}
