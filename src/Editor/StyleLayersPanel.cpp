// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#include "Editor/StyleLayersPanel.h"

#include "PCH.h"
#include "ui_StyleLayersPanel.h"
#include "Editor/CharacterEditorObj.h"

using namespace CharacterControlEditor;

StyleLayersPanel::StyleLayersPanel(QWidget* Parent)
	: QWidget(Parent), QtUi(std::make_unique<Ui::StyleLayersPanel>())
{
	QtUi->setupUi(this);
}

StyleLayersPanel::~StyleLayersPanel() = default;

void StyleLayersPanel::SetCharacter(CharacterEditorObj* NewCharacter)
{
	EditorCharacter = NewCharacter;
}
