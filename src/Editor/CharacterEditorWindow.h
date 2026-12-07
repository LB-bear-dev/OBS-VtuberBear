// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#pragma once
#include <memory>
#include <optional>
#include <QtWidgets/QMainWindow>
#include "Editor/CharacterEditorObj.h"

namespace Ui
{
class CharacterEditorWindow;
}

namespace CharacterControlEditor
{
class CharacterEditorWindow final : public QMainWindow
{
	Q_OBJECT

public:
	explicit CharacterEditorWindow(QWidget* Parent);
	~CharacterEditorWindow() override;

private:
	void OpenCharacter();
	void NewCharacter();
	void SaveCharacter() const;
	
	// Re-adds all the layers from the file 
	void RefreshLayerList();
	// Empties the UI for the layer file
	void ClearLayerDetails();
	// Populates the layer details widget at the bottom
	void ShowLayerDetails(StrIdRef SelectedLayerName);
	void UpdateLayerButtons();

	// Adds a layer to the character's local rig
	void AddLayerClicked();
	// Removes a layer from the local rig
	void RemoveLayerClicked();
	// Moves a layer up or down in the list. Up draws first, bottom most draws last.
	void MoveLayerUpClicked();
	void MoveLayerDownClicked();
	// Carries name edits in the layer editor 
	void LayerNameEdited();

	std::unique_ptr<Ui::CharacterEditorWindow> QtUi;
	std::optional<CharacterEditorObj> EditorCharacter;
	StrId SelectedLayerName;
};
}
