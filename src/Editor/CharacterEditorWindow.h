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
	
	// re-adds all the styles from the character
	void RefreshStyleTree();
	// Given a selected style, re-adds all the layers the style interacts with
	void RefreshStyleLayers();
	void ShowStyleLayerSlots();
	

	std::unique_ptr<Ui::CharacterEditorWindow> QtUi;
	std::optional<CharacterEditorObj> EditorCharacter;
	StrId SelectedStyleName;
	StrId SelectedStyleLayerName;
	
};
}
