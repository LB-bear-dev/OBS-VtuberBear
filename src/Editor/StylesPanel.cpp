// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#include "Editor/StylesPanel.h"

#include <ObjectArray.h>

#include "PCH.h"
#include "ui_StylesPanel.h"
#include "Editor/CharacterEditorObj.h"
#include "Editor/Strings.h"

using namespace CharacterControlEditor;

StylesPanel::StylesPanel(QWidget* Parent)
	: QWidget(Parent), QtUi(std::make_unique<Ui::StylesPanel>())
{
	QtUi->setupUi(this);

	connect(QtUi->styleTree, &QTreeWidget::currentItemChanged, this, [this](QTreeWidgetItem* Current, QTreeWidgetItem*)
	{
		StyleItemChanged(Current);
	});
}

StylesPanel::~StylesPanel() = default;

void StylesPanel::SetCharacter(CharacterEditorObj* NewCharacter)
{
	EditorCharacter = NewCharacter;
	SetToDefaultStyle();
}

void StylesPanel::RefreshStyleTree()
{
	QSignalBlocker Blocker(QtUi->styleTree);
	QtUi->styleTree->clear();
	setEnabled(false);
	
	if(EditorCharacter)
	{
		setEnabled(true);

		QTreeWidgetItem* SelectedItem = nullptr;
		for(auto& Group : EditorCharacter->Character.StyleGroups)
		{
			auto GroupItem = new QTreeWidgetItem(QtUi->styleTree, QStringList(ToQString(Group.Name)));
			if(Group.Name == SelectedStyleGroupName)
			{
				SelectedItem = GroupItem;
			}
			
			for(auto& Style : Group.Styles)
			{
				const auto StyleItem = new QTreeWidgetItem(GroupItem, QStringList(ToQString(Style.Name)));
				if(Style.Name == SelectedStyleGroupName)
				{
					SelectedItem = StyleItem;
				}
			}
		}
		
		QtUi->styleTree->expandAll();
		if(SelectedItem)
		{
			QtUi->styleTree->setCurrentItem(SelectedItem);
		}
	}
}

void StylesPanel::StyleItemChanged(QTreeWidgetItem* Current)
{
	if(!Current)
	{
		SetToDefaultStyle();
		return;
	}
	
	SelectedStyleGroupName = ToStr(Current->text(0));
	
	const bool IsGroup = Current->parent() == nullptr;
	if(IsGroup)
	{
		Q_EMIT StyleGroupSelected(SelectedStyleGroupName);
	}
	else
	{
		Q_EMIT StyleSelected(SelectedStyleGroupName);
		Q_EMIT StyleGroupSelected(u8"");
	}
}

void StylesPanel::SetToDefaultStyle()
{
	Q_EMIT StyleGroupSelected(u8"");
	
	// If one exists, get the fir
	if(EditorCharacter && !EditorCharacter->Character.StyleGroups().empty())
	{
		const auto& [Name, Styles] = EditorCharacter->Character.StyleGroups()[0];
		if(!Styles().empty())
		{
			SelectedStyleGroupName = Styles()[0].Name;
			Q_EMIT StyleSelected(SelectedStyleGroupName);
			RefreshStyleTree();
			return;
		}
	}
	
	Q_EMIT StyleSelected(u8"");
	SelectedStyleGroupName.clear();
	RefreshStyleTree();
}
