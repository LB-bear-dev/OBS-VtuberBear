// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#include "PCH.h"
#include "Editor/CharacterEditorWindow.h"
#include "ui_CharacterEditorWindow.h"

using namespace CharacterControlEditor;

CharacterEditorWindow::CharacterEditorWindow(QWidget* Parent)
	: QMainWindow(Parent), QtUi(std::make_unique<Ui::CharacterEditorWindow>())
{
	QtUi->setupUi(this);
}

CharacterEditorWindow::~CharacterEditorWindow() = default;
