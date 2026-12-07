// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#include "Editor/CharacterEditorWindow.h"

#include <CharacterControlCore/Messaging.h>
#include <QtWidgets/QInputDialog>
#include <QtWidgets/QStatusBar>

#include "PCH.h"
#include "ui_CharacterEditorWindow.h"
#include "CharacterRig/PathRules.h"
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
	connect(QtUi->layerList, &QListWidget::currentItemChanged, this, [this](QListWidgetItem* Current, QListWidgetItem*)
	{
		if(!Current)
		{
			ClearLayerDetails();
		} 
		else
		{
			ShowLayerDetails(ToStr(Current->text()));
		}
	});
	connect(QtUi->addLayerButton, &QToolButton::clicked, this, &CharacterEditorWindow::AddLayerClicked);
	connect(QtUi->removeLayerButton, &QToolButton::clicked, this, &CharacterEditorWindow::RemoveLayerClicked);
	connect(QtUi->moveLayerUpButton, &QToolButton::clicked, this, &CharacterEditorWindow::MoveLayerUpClicked);
	connect(QtUi->moveLayerDownButton, &QToolButton::clicked, this, &CharacterEditorWindow::MoveLayerDownClicked);
	connect(QtUi->layerNameEdit, &QLineEdit::editingFinished, this, &CharacterEditorWindow::LayerNameEdited);
	
	SelectedLayerName = DefaultLayerName;
	
	RefreshLayerList();
}

CharacterEditorWindow::~CharacterEditorWindow() = default;

void CharacterEditorWindow::OpenCharacter()
{
	QStringList Items;
	for(StrRef Name : FindCharacterNames())
	{
		Items.append(ToQString(Name));
	}

	bool Accepted = false;
	const QString OpenedCharacter = QInputDialog::getItem(this, "Open Character", "Character:", Items, 0, false, &Accepted);
	if(Accepted && !OpenedCharacter.isEmpty())
	{
		EditorCharacter = CharacterEditorObj::Open(ToStr(OpenedCharacter));
		
		SelectedLayerName.clear();
		RefreshLayerList();
		
		setWindowTitle("Character Editor - " + OpenedCharacter);
		statusBar()->showMessage(QString("Opened %1").arg(OpenedCharacter));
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
	
	Str CharacterName = ToStr(CharacterQName.trimmed());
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
	
	SelectedLayerName = DefaultLayerName;
	RefreshLayerList();
	
	setWindowTitle("Character Editor - " + ToQString(CharacterName));
	
	statusBar()->showMessage(QString("Created character %1").arg(CharacterName));
}

void CharacterEditorWindow::SaveCharacter() const
{
	if(EditorCharacter)
	{
		if(EditorCharacter->Save())
		{
			statusBar()->showMessage("Saved " + ToQString(EditorCharacter->Name));
		} 
		else
		{
			statusBar()->showMessage(QString("Save failed, check the OBS log"));
		}
	}
}

void CharacterEditorWindow::RefreshLayerList()
{
	QSignalBlocker Blocker(QtUi->layerList);
	QtUi->layerList->clear();
	
	// If there's no character being edited, the layer dock shouldn't be active
	if(!EditorCharacter.has_value())
	{
		ClearLayerDetails();
		QtUi->rigDock->setEnabled(false);
		return;
	}
	QtUi->rigDock->setEnabled(true);
	
	
	for(int LayerIndex = static_cast<int>(EditorCharacter->Character.LocalRig.Layers.size()) - 1; LayerIndex >= 0; --LayerIndex)
	{
		auto& LocalRig = EditorCharacter->Character.LocalRig.Layers[LayerIndex];
		QtUi->layerList->addItem(ToQString(LocalRig.Name));
	}
	
	auto SelectedItems = QtUi->layerList->findItems(ToQString(SelectedLayerName), Qt::MatchExactly);
	if(!SelectedItems.isEmpty())
	{
		QtUi->layerList->setCurrentItem(SelectedItems.first());
		ShowLayerDetails(SelectedLayerName);
	} 
	else
	{
		ClearLayerDetails();
	}
}

void CharacterEditorWindow::ClearLayerDetails()
{
	QtUi->layerNameEdit->clear();
	
	QtUi->layerDetailsGroup->setEnabled(false);
	SelectedLayerName.clear();
	UpdateLayerButtons();
}

void CharacterEditorWindow::ShowLayerDetails(StrIdRef NewSelectedLayerName)
{
	if(!EditorCharacter.has_value())
	{
		ERROR_("No character active, can't show layer details");
		ClearLayerDetails();
		return;
	}

	SelectedLayerName = NewSelectedLayerName;
	
	QtUi->layerDetailsGroup->setEnabled(true);
	{
		QSignalBlocker NameBlocker(QtUi->layerNameEdit);
		QtUi->layerNameEdit->setText(ToQString(SelectedLayerName));
	}
	UpdateLayerButtons();
}

void CharacterEditorWindow::UpdateLayerButtons()
{
	const int Row = QtUi->layerList->currentRow();
	const int Count = QtUi->layerList->count();

	QtUi->removeLayerButton->setEnabled(Row != -1);
	QtUi->moveLayerUpButton->setEnabled(Row > 0);
	QtUi->moveLayerDownButton->setEnabled(Row != -1 && Row < Count - 1);
}

void CharacterEditorWindow::AddLayerClicked()
{
	if(!EditorCharacter.has_value())
	{
		return;
	}

	const int Row = QtUi->layerList->currentRow();
	const int Count = QtUi->layerList->count();
	const int Index = EditorCharacter->AddLayer(Row == -1 ? Count : Count - Row);
	SelectedLayerName = EditorCharacter->Character.LocalRig.Layers[Index].Name;
	RefreshLayerList();
}

void CharacterEditorWindow::RemoveLayerClicked()
{
	const int Row = QtUi->layerList->currentRow();
	if(!EditorCharacter.has_value() || Row == -1)
	{
		return;
	}

	const int Count = QtUi->layerList->count();
	if(!EditorCharacter->RemoveLayer(Count - 1 - Row))
	{
		return;
	}

	const RigLayerList& Layers = EditorCharacter->Character.LocalRig.Layers;
	if(Layers.empty())
	{
		SelectedLayerName.clear();
	}
	else
	{
		const int LastRow = static_cast<int>(Layers.size()) - 1;
		const int NewRow = Row < LastRow ? Row : LastRow;
		SelectedLayerName = Layers[LastRow - NewRow].Name;
	}
	RefreshLayerList();
}

void CharacterEditorWindow::MoveLayerUpClicked()
{
	const int Row = QtUi->layerList->currentRow();
	if(!EditorCharacter.has_value() || Row <= 0)
	{
		return;
	}

	const int Index = QtUi->layerList->count() - 1 - Row;
	if(EditorCharacter->MoveLayer(Index, Index + 1))
	{
		RefreshLayerList();
	}
}

void CharacterEditorWindow::MoveLayerDownClicked()
{
	const int Row = QtUi->layerList->currentRow();
	if(!EditorCharacter.has_value() || Row == -1 || Row >= QtUi->layerList->count() - 1)
	{
		return;
	}

	const int Index = QtUi->layerList->count() - 1 - Row;
	if(EditorCharacter->MoveLayer(Index, Index - 1))
	{
		RefreshLayerList();
	}
}

void CharacterEditorWindow::LayerNameEdited()
{
	if(!EditorCharacter.has_value() || SelectedLayerName.empty())
	{
		return;
	}

	const StrId NewName = ToStr(QtUi->layerNameEdit->text().trimmed());
	if(NewName == SelectedLayerName)
	{
		return;
	}

	if(!EditorCharacter->RenameLayer(SelectedLayerName, NewName))
	{
		statusBar()->showMessage(QString("Can't rename layer to \"%1\"").arg(ToQString(NewName)));
		QSignalBlocker NameBlocker(QtUi->layerNameEdit);
		QtUi->layerNameEdit->setText(ToQString(SelectedLayerName));
		return;
	}

	SelectedLayerName = NewName;
	RefreshLayerList();
}
