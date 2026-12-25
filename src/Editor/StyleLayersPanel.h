// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#pragma once
#include <memory>
#include <QtWidgets/QWidget>
#include "CharacterControlCore/CoreTypes.h"
#include "CharacterRig/Rig.h"

namespace Ui
{
class StyleLayersPanel;
}

namespace CharacterControlOBS
{
struct Style;
}

namespace CharacterControlEditor
{
struct CharacterEditorObj;

class StyleLayersPanel final : public QWidget
{
	Q_OBJECT

public:
	explicit StyleLayersPanel(QWidget* Parent = nullptr);
	~StyleLayersPanel() override;

	// sets the necessary information to run this panel, we need the character we are editing and the
	// style we are editing within that character
	void SetCharacterStyle(CharacterEditorObj* NewCharacter, StrIdRef StyleName);

	// Given a selected style, re-adds all the layers the style interacts with
	void RefreshStyleLayers();
	
Q_SIGNALS:
	void StyleChanged();
	void StatusMessage(const QString& Message);
	
private:	
	std::optional<FilePath> CopyImageToCharacterFolder(FilePathRef Folder, FilePathRef ImagePath);
	void PickImage(const CharacterControlOBS::SlotStateMap& States);
	
	CharacterControlOBS::Style* GetSelectedStyle() const;

	void ClearStyleLayerSlots();
	// Gets the available slots for a given layer to put images into
	void ShowStyleLayerSlots();
	void UpdateStyleLayerButtons();
	void FillStyleLayerMenu();
	void AddStyleLayerClicked(StrIdRef LayerName);
	void RemoveStyleLayerClicked();
	
	void ChooseSlotsButtonClicked();

	std::unique_ptr<Ui::StyleLayersPanel> QtUi;
	CharacterEditorObj* EditorCharacter = nullptr;
	
	StrId SelectedStyleName;
	StrId SelectedStyleLayerName;
};
}
