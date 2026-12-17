// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#pragma once

#include <memory>
#include <QtWidgets/QWidget>
#include "CharacterControlCore/CoreTypes.h"

class QTreeWidgetItem;
namespace CharacterControlOBS
{
struct Rig;
}

namespace Ui
{
class RigSlotsPanel;
}

namespace CharacterControlEditor
{
struct CharacterEditorObj;

// Panel for handling rig slots, which define categories of sets of states. They determine logical transitions
// inside a style. Each state comes with logic from a set of attributes
class RigSlotsPanel final : public QWidget
{
	Q_OBJECT
public:	
	explicit RigSlotsPanel(QWidget* Parent = nullptr);
	~RigSlotsPanel() override;

	void SetRig(CharacterControlOBS::Rig* NewRig);
	
Q_SIGNALS:
	void RigChanged();
	void StatusMessage(const QString& Message);
	
private:
	void RefreshSlotsTree();	
	
	void SlotItemSelected(QTreeWidgetItem* Current);
	
	void UpdateSlotButtons();
	
	// Adds a slot to the top level list
	void AddSlotButtonClicked();
	
	// Adds a state to a selected slot
	void AddStateButtonClicked();
	
	// Remove whichever, slot or state that was selected
	void RemoveSelectedButtonClicked();
	
	// Move up or down buttons, works on either slots or states
	void MoveSelectedUpButtonClicked();
	void MoveSelectedDownButtonClicked();
	
	// Renames a slot or a state. Remember that doing this has consequences on any characters that
	// rely on those names
	void RenameButtonClicked();
	
	std::unique_ptr<Ui::RigSlotsPanel> QtUi;
	CharacterControlOBS::Rig* EditorRig = nullptr;
	StrId SelectedSlotName;
	StrId SelectedStateName;
};
}