// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#pragma once
#include <memory>
#include <QtWidgets/QWidget>
#include "CharacterControlCore/CoreTypes.h"

namespace Ui
{
class RigPanel;
}

namespace CharacterControlEditor
{
struct CharacterEditorObj;

// Panel just for editing rigs, either the local rig for a character or rigs that can be saved and reuseda
class RigPanel final : public QWidget
{
	Q_OBJECT

public:
	explicit RigPanel(QWidget* Parent = nullptr);
	~RigPanel() override;

	void SetCharacter(CharacterEditorObj* NewCharacter, StrIdRef LayerToSelect);

Q_SIGNALS:
	void RigChanged();
	void StatusMessage(const QString& Message);

private:
	// Re-adds all the layers from the file 
	void RefreshLayerList();
	// Empties the UI for the layer file
	void ClearLayerDetails();
	// Populates the layer details widget at the bottom
	void ShowLayerDetails(StrIdRef NewSelectedLayerName);
	void UpdateLayerButtons();

	// Adds a layer to the character's local rig
	void AddLayerClicked();
	// Removes a layer from the local rig
	void RemoveLayerClicked();
	// Moves a layer up or down in the list. Up draws first, bottom most draws last.
	void MoveLayerUpClicked();
	void MoveLayerDownClicked();
	// Spawns a dialog box to let you do the rename
	void LayerRenameButtonClicked();

	std::unique_ptr<Ui::RigPanel> QtUi;
	CharacterEditorObj* EditorCharacter = nullptr;
	StrId SelectedLayerName;
};
}
