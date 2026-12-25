// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#include "RigSlotsPanel.h"

#include <QInputDialog>

#include "CharacterEditorObj.h"
#include "PCH.h"
#include "Strings.h"
#include "ui_RigSlotsPanel.h"
#include "CharacterRig/Rig.h"

using namespace CharacterControlEditor;
using namespace CharacterControlOBS;

RigSlotsPanel::RigSlotsPanel(QWidget* Parent)
	: QWidget(Parent), QtUi(std::make_unique<Ui::RigSlotsPanel>())
{
	QtUi->setupUi(this);

	connect(QtUi->slotTree, &QTreeWidget::currentItemChanged, this, &RigSlotsPanel::SlotItemSelected);
	connect(QtUi->addSlotButton, &QPushButton::clicked, this, &RigSlotsPanel::AddSlotButtonClicked);
	connect(QtUi->addStateButton, &QPushButton::clicked, this, &RigSlotsPanel::AddStateButtonClicked);
	connect(QtUi->removeButton, &QToolButton::clicked, this, &RigSlotsPanel::RemoveSelectedButtonClicked);
	connect(QtUi->moveUpButton, &QToolButton::clicked, this, &RigSlotsPanel::MoveSelectedUpButtonClicked);
	connect(QtUi->moveDownButton, &QToolButton::clicked, this, &RigSlotsPanel::MoveSelectedDownButtonClicked);
	connect(QtUi->renameButton, &QPushButton::clicked, this, &RigSlotsPanel::RenameButtonClicked);

	RefreshSlotsTree();
}

RigSlotsPanel::~RigSlotsPanel() = default;

void RigSlotsPanel::SetRig(Rig* NewRig)
{
	EditorRig = NewRig;
	SelectedSlotName.clear();
	SelectedStateName.clear();
	RefreshSlotsTree();
}

void RigSlotsPanel::RefreshSlotsTree()
{
	QSignalBlocker Blocker(QtUi->slotTree);	
	
	QtUi->slotTree->clear();
	
	if(EditorRig)
	{
		setEnabled(true);
		
		QTreeWidgetItem* SelectedItem = nullptr;
		for(auto& Slot : EditorRig->Slots)
		{
			auto SlotItem = new QTreeWidgetItem(QtUi->slotTree, QStringList(ToQString(Slot.Name)));
			if(Slot.Name == SelectedSlotName && SelectedStateName.empty())
			{
				SelectedItem = SlotItem;
			}
			
			for(auto& State : Slot.States)
			{
				const auto StyleItem = new QTreeWidgetItem(SlotItem, QStringList(ToQString(State.Name)));
				if(Slot.Name == SelectedSlotName && State.Name == SelectedStateName)
				{
					SelectedItem = StyleItem;
				}
			}
		}
		
		QtUi->slotTree->expandAll();
		if(SelectedItem)
		{
			QtUi->slotTree->setCurrentItem(SelectedItem);
		}
	} 
	else
	{
		setEnabled(false);
	}

	UpdateSlotButtons();
}

void RigSlotsPanel::SlotItemSelected(QTreeWidgetItem* Current)
{	
	if(!Current)
	{
		SelectedSlotName.clear();
		SelectedStateName.clear();
		
		UpdateSlotButtons();
		return;
	}
	
	if(const QTreeWidgetItem* Parent = Current->parent())
	{
		SelectedSlotName = ToStr(Parent->text(0));
		SelectedStateName = ToStr(Current->text(0));
	} 
	else
	{
		SelectedSlotName = ToStr(Current->text(0));
		SelectedStateName.clear();
	}

	UpdateSlotButtons();
}

void RigSlotsPanel::UpdateSlotButtons()
{
	const bool HasSelectedSlot = !SelectedSlotName.empty();
	
	QtUi->renameButton->setEnabled(HasSelectedSlot);
	QtUi->moveUpButton->setEnabled(HasSelectedSlot);
	QtUi->moveDownButton->setEnabled(HasSelectedSlot);
	QtUi->addSlotButton->setEnabled(true);
	QtUi->addStateButton->setEnabled(HasSelectedSlot);
	QtUi->removeButton->setEnabled(HasSelectedSlot);
}

void RigSlotsPanel::AddSlotButtonClicked()
{
	if(EditorRig)
	{	
		bool Ok = false;
		const QString Text = "";
		const Str NewName = ToStr(QInputDialog::getText(this, "New Slot","Enter new slot name", 
			QLineEdit::Normal,Text, &Ok).trimmed());	
	
		// If user canceled or the name is empty, don't add the slot
		if(!Ok || NewName.empty())
		{
			return;
		}
	
		if(EditorRig->Slots.Find(NewName))
		{
			Q_EMIT StatusMessage(QString("Unable to make slot with name '%1', there is already a slot with this name.").arg(ToQString(NewName)));
			return;
		}
	
		EditorRig->Slots.EmplaceAppend(RigSlot{.Name = NewName});
		SelectedSlotName = NewName;
		SelectedStateName.clear();
		RefreshSlotsTree();
		Q_EMIT RigChanged();
	}
}

void RigSlotsPanel::AddStateButtonClicked()
{
	if(!EditorRig)
	{
		return;
	}
	
	// States need a slot to add to
	if(RigSlot* SelectedSlot = EditorRig->Slots.Find(SelectedSlotName))
	{
		bool Ok = false;
		const QString Text = "";
		const Str NewName = ToStr(QInputDialog::getText(this, "New State","Enter new state name", 
			QLineEdit::Normal,Text, &Ok).trimmed());	
	
		// If user canceled or the name is empty, don't add the state
		if(!Ok || NewName.empty())
		{
			return;
		}
	
		if(SelectedSlot->States.Find(NewName))
		{
			Q_EMIT StatusMessage(QString("Unable to make state with name '%1', there is already a state with this name in slot '%2'.")
				.arg(ToQString(NewName)).arg(ToQString(SelectedSlotName)));
			return;
		}
	
		SelectedSlot->States.EmplaceAppend(RigSlotState{.Name = NewName});
		SelectedStateName = NewName;
		RefreshSlotsTree();
		Q_EMIT RigChanged();
	}
}

void RigSlotsPanel::RemoveSelectedButtonClicked()
{
	if(!EditorRig)
	{
		return;
	}
	
	if(RigSlot* SelectedSlot = EditorRig->Slots.Find(SelectedSlotName))
	{
		if(SelectedSlot->States.Find(SelectedStateName))
		{
			const int RemovedRow = SelectedSlot->States.IndexOf(SelectedStateName);
			SelectedSlot->States.RemoveAt(SelectedStateName);
			const std::vector<RigSlotState>& States = SelectedSlot->States();
			if(States.empty())
			{
				SelectedStateName.clear();
			}
			else
			{
				const int LastRow = static_cast<int>(States.size()) - 1;
				const int NewRow = RemovedRow < LastRow ? RemovedRow : LastRow;
				SelectedStateName = States[NewRow].Name;
			}
		} 
		else
		{
			const int RemovedRow = EditorRig->Slots.IndexOf(SelectedSlotName);
			EditorRig->Slots.RemoveAt(SelectedSlotName);
			const std::vector<RigSlot>& Slots = EditorRig->Slots();
			if(Slots.empty())
			{
				SelectedSlotName.clear();
			}
			else
			{
				const int LastRow = static_cast<int>(Slots.size()) - 1;
				const int NewRow = RemovedRow < LastRow ? RemovedRow : LastRow;
				SelectedSlotName = Slots[NewRow].Name;
			}
		}
		
		RefreshSlotsTree();
		Q_EMIT RigChanged();
	}
}

void RigSlotsPanel::MoveSelectedUpButtonClicked()
{
	if(!EditorRig)
	{
		return;
	}
	
	if(RigSlot* SelectedSlot = EditorRig->Slots.Find(SelectedSlotName))
	{
		if(SelectedSlot->States.Find(SelectedStateName))
		{
			const int Index = SelectedSlot->States.IndexOf(SelectedStateName);
			if(SelectedSlot->States.Move(Index, Index - 1))
			{
				RefreshSlotsTree();
				Q_EMIT RigChanged();
			}
		}
		else
		{
			const int Index = EditorRig->Slots.IndexOf(SelectedSlotName);
			if(EditorRig->Slots.Move(Index, Index - 1))
			{
				RefreshSlotsTree();
				Q_EMIT RigChanged();
			}
		}
	}
}

void RigSlotsPanel::MoveSelectedDownButtonClicked()
{	
	if(!EditorRig)
	{
		return;
	}
	
	if(RigSlot* SelectedSlot = EditorRig->Slots.Find(SelectedSlotName))
	{
		if(SelectedSlot->States.Find(SelectedStateName))
		{
			const int Index = SelectedSlot->States.IndexOf(SelectedStateName);
			if(SelectedSlot->States.Move(Index, Index + 1))
			{
				RefreshSlotsTree();
				Q_EMIT RigChanged();
			}
		}
		else
		{
			const int Index = EditorRig->Slots.IndexOf(SelectedSlotName);
			if(EditorRig->Slots.Move(Index, Index + 1))
			{
				RefreshSlotsTree();
				Q_EMIT RigChanged();
			}
		}
	}
}

void RigSlotsPanel::RenameButtonClicked()
{
	if(!EditorRig)
	{
		return;
	}
	
	if(RigSlot* SelectedSlot = EditorRig->Slots.Find(SelectedSlotName))
	{
		if(SelectedSlot->States.Find(SelectedStateName))
		{
			bool Ok = false;
			const QString Text = ToQString(SelectedStateName);
			const Str RenameName = ToStr(QInputDialog::getText(this, "Rename State", 
				"WARNING: Renaming a rig state will require manual rework on characters that override this state.", 
				QLineEdit::Normal,Text, &Ok).trimmed());
	
			// If user canceled or the name didn't change, don't do anything
			if(!Ok || RenameName == SelectedStateName)
			{
				return;
			}
			
			if(!SelectedSlot->States.Rename(SelectedStateName, RenameName))
			{
				Q_EMIT StatusMessage(QString("Can't rename state to \"%1\"").arg(ToQString(RenameName)));
				return;
			}
	
			SelectedStateName = RenameName;
		}
		else
		{
			bool Ok = false;
			const QString Text = ToQString(SelectedSlotName);
			const Str RenameName = ToStr(QInputDialog::getText(this, "Rename Slot", 
				"WARNING: Renaming a rig slot will require manual rework on characters that override this slot.", 
				QLineEdit::Normal,Text, &Ok).trimmed());
	
			// If user canceled or the name didn't change, don't do anything
			if(!Ok || RenameName == SelectedSlotName)
			{
				return;
			}
			
			if(!EditorRig->Slots.Rename(SelectedSlotName, RenameName))
			{
				Q_EMIT StatusMessage(QString("Can't rename slot to \"%1\"").arg(ToQString(RenameName)));
				return;
			}
	
			SelectedSlotName = RenameName;
		}
		
		RefreshSlotsTree();
		Q_EMIT RigChanged();
	}
}
