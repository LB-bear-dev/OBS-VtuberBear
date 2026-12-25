// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#include "Editor/CharacterEditorWindow.h"

#include <CharacterControlCore/Messaging.h>
#include <QtWidgets/QInputDialog>
#include <QtWidgets/QStatusBar>

#include "PCH.h"
#include "ui_CharacterEditorWindow.h"
#include "CharacterRig/PathRules.h"
#include "Editor/RigPanel.h"
#include "Editor/RigSlotsPanel.h"
#include "Editor/StylesPanel.h"
#include "Editor/StyleLayersPanel.h"
#include "Editor/Strings.h"

using namespace CharacterControlEditor;
using namespace CharacterControlOBS;

CharacterEditorWindow::CharacterEditorWindow(QWidget* Parent)
	: QMainWindow(Parent), QtUi(std::make_unique<Ui::CharacterEditorWindow>())
{
	QtUi->setupUi(this);

	connect(QtUi->actionOpenCharacter, &QAction::triggered, this, &CharacterEditorWindow::OpenCharacter);
	connect(QtUi->actionSaveCharacter, &QAction::triggered, this, &CharacterEditorWindow::SaveCharacter);
	connect(QtUi->actionNewCharacter, &QAction::triggered, this, &CharacterEditorWindow::NewCharacter);
	connect(QtUi->rigPanel, &RigPanel::StatusMessage, this, [this](const QString& Message)
	{
		statusBar()->showMessage(Message);
	});
	connect(QtUi->rigSlotsPanel, &RigSlotsPanel::StatusMessage, this, [this](const QString& Message)
	{
		statusBar()->showMessage(Message);
	});
	connect(QtUi->styleLayersPanel, &StyleLayersPanel::StatusMessage, this, [this](const QString& Message)
	{
		statusBar()->showMessage(Message);
	});
	connect(QtUi->stylesPanel, &StylesPanel::StyleSelected, this, [this](StrIdRef StyleName)
	{
			QtUi->styleLayersPanel->SetCharacterStyle(&EditorCharacter, StyleName);
	});
	connect(QtUi->rigPanel, &RigPanel::RigChanged, QtUi->styleLayersPanel, &StyleLayersPanel::RefreshStyleLayers);
	connect(QtUi->rigSlotsPanel, &RigSlotsPanel::RigChanged, QtUi->styleLayersPanel, &StyleLayersPanel::RefreshStyleLayers);

	QtUi->rigPanel->SetCharacter(nullptr, StrId());
	QtUi->rigSlotsPanel->SetRig(nullptr);
	QtUi->stylesPanel->SetCharacter(nullptr);
	QtUi->styleLayersPanel->SetCharacterStyle(nullptr, StrId());
}

CharacterEditorWindow::~CharacterEditorWindow() = default;

void CharacterEditorWindow::OpenCharacter()
{
	QStringList Items;
	for(StrRef Name : FindCharacterNames())
	{
		Items.append(ToQString(Name));
	}
	
	Seat& PreviewSeat = QtUi->centralwidget->GetSeat();

	bool Accepted = false;
	const QString OpenedCharacter = QInputDialog::getItem(this, "Open Character", "Character:", Items, 0, false, &Accepted);
	if(Accepted && !OpenedCharacter.isEmpty())
	{
		const Str OpenedCharacterStr = ToStr(OpenedCharacter);
		EditorCharacter = CharacterEditorObj::Open(OpenedCharacterStr);
		
		if(const std::optional<FilePath> Folder = GetCharacterFolder(OpenedCharacterStr))
		{
			PreviewSeat.SetCharacter(EditorCharacter.Character, *Folder);
				
			QtUi->rigPanel->SetCharacter(&EditorCharacter, StrId());
			QtUi->rigSlotsPanel->SetRig(&EditorCharacter.Character.LocalRig);
			QtUi->stylesPanel->SetCharacter(&EditorCharacter);
			QtUi->styleLayersPanel->SetCharacterStyle(&EditorCharacter, StrId());

			setWindowTitle("Character Editor - " + OpenedCharacter);
			statusBar()->showMessage(QString("Opened %1").arg(OpenedCharacter));
			return;
		}
		
		// Couldn't make the character, clear and exit.
		const QString ErrorStr = QString("Failed to open character %1").arg(OpenedCharacter);
		ERROR_("%s", ToStr(ErrorStr).c_str());
		statusBar()->showMessage(ErrorStr);
		PreviewSeat.ClearCharacter();
		QtUi->rigPanel->SetCharacter(nullptr, StrId());
		QtUi->rigSlotsPanel->SetRig(nullptr);
		QtUi->stylesPanel->SetCharacter(nullptr);
		QtUi->styleLayersPanel->SetCharacterStyle(nullptr, StrId());
	
		setWindowTitle("Character Editor");
	}
}

void CharacterEditorWindow::NewCharacter()
{
	bool Accepted = false;
	const QString CharacterQName = QInputDialog::getText(this, "New Character", "CharacterName: ", QLineEdit::Normal, "", &Accepted);
	
	if(!Accepted)
	{
		return;
	}

	const Str CharacterName = ToStr(CharacterQName.trimmed());
	if(CharacterName.empty())
	{
		const QString ErrorStr("Failed to make new character, character name empty");
		ERROR_("%s", ToStr(ErrorStr).c_str());
		statusBar()->showMessage(ErrorStr);
		return;
	}
	
	std::optional<FilePath> Folder = GetCharacterFolder(CharacterName);
	if(!Folder.has_value())
	{
		const auto ErrorStr = QString("Failed to make new character, Character name %1 is invalid").arg(CharacterName);
		ERROR_("%s", ToStr(ErrorStr).c_str());
		statusBar()->showMessage(ErrorStr);
		return;
	}
	
	if(HasCharacterFile(*Folder))
	{
		const auto ErrorStr = QString("Failed to make new character, Character name %1 already exists").arg(CharacterName);
		ERROR_("%s", ToStr(ErrorStr).c_str());
		statusBar()->showMessage(ErrorStr);
		return;
	}
	
	EditorCharacter = CharacterEditorObj::New(CharacterName);	
	
	Seat& PreviewSeat = QtUi->centralwidget->GetSeat();
	PreviewSeat.SetCharacter(EditorCharacter.Character, *Folder);
	
	QtUi->rigPanel->SetCharacter(&EditorCharacter, DefaultLayerName);
	QtUi->rigSlotsPanel->SetRig(&EditorCharacter.Character.LocalRig);
	QtUi->stylesPanel->SetCharacter(&EditorCharacter);
	QtUi->styleLayersPanel->SetCharacterStyle(&EditorCharacter, DefaultStyleName);
	
	setWindowTitle("Character Editor - " + ToQString(CharacterName));
	
	statusBar()->showMessage(QString("Created character %1").arg(CharacterName));
}

void CharacterEditorWindow::SaveCharacter() const
{
	if(!EditorCharacter.Name.empty())
	{
		if(EditorCharacter.Save())
		{
			statusBar()->showMessage("Saved " + ToQString(EditorCharacter.Name));
		} 
		else
		{
			statusBar()->showMessage(QString("Save failed, check the OBS log"));
		}
	}
}
