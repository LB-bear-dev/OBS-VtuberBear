// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#include "Editor/StylesPanel.h"

#include "PCH.h"
#include "ui_StylesPanel.h"
#include "Editor/CharacterEditorObj.h"

using namespace CharacterControlEditor;

StylesPanel::StylesPanel(QWidget* Parent)
	: QWidget(Parent), QtUi(std::make_unique<Ui::StylesPanel>())
{
	QtUi->setupUi(this);
}

StylesPanel::~StylesPanel() = default;

void StylesPanel::SetCharacter(CharacterEditorObj* NewCharacter)
{
	EditorCharacter = NewCharacter;
}
