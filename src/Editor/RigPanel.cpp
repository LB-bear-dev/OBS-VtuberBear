// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#include "Editor/RigPanel.h"

#include <QInputDialog>
#include <util/base.h>
#include <CharacterControlCore/Messaging.h>

#include "PCH.h"
#include "ui_RigPanel.h"
#include "Editor/CharacterEditorObj.h"
#include "Editor/Strings.h"

using namespace CharacterControlEditor;
using namespace CharacterControlOBS;

RigPanel::RigPanel(QWidget* Parent)
	: QWidget(Parent), QtUi(std::make_unique<Ui::RigPanel>())
{
	QtUi->setupUi(this);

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
	connect(QtUi->addLayerButton, &QToolButton::clicked, this, &RigPanel::AddLayerClicked);
	connect(QtUi->removeLayerButton, &QToolButton::clicked, this, &RigPanel::RemoveLayerClicked);
	connect(QtUi->moveLayerUpButton, &QToolButton::clicked, this, &RigPanel::MoveLayerUpClicked);
	connect(QtUi->moveLayerDownButton, &QToolButton::clicked, this, &RigPanel::MoveLayerDownClicked);
	connect(QtUi->renameLayerButton, &QToolButton::clicked, this, &RigPanel::LayerRenameButtonClicked);

	RefreshLayerList();
}

RigPanel::~RigPanel() = default;

void RigPanel::SetCharacter(CharacterEditorObj* NewCharacter, StrIdRef LayerToSelect)
{
	EditorCharacter = NewCharacter;
	SelectedLayerName = LayerToSelect;
	RefreshLayerList();
}

void RigPanel::RefreshLayerList()
{
	QSignalBlocker Blocker(QtUi->layerList);
	QtUi->layerList->clear();

	// If there's no character being edited, the layer dock shouldn't be active
	if(!EditorCharacter)
	{
		ClearLayerDetails();
		setEnabled(false);
		return;
	}
	setEnabled(true);

	for(int LayerIndex = static_cast<int>(EditorCharacter->Character.LocalRig.Layers().size()) - 1; LayerIndex >= 0; --LayerIndex)
	{
		const RigLayer& Layer = EditorCharacter->Character.LocalRig.Layers()[LayerIndex];
		QtUi->layerList->addItem(ToQString(Layer.Name));
	}

	const auto SelectedItems = QtUi->layerList->findItems(ToQString(SelectedLayerName), Qt::MatchExactly);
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

void RigPanel::ClearLayerDetails()
{
	SelectedLayerName.clear();
	UpdateLayerButtons();
}

void RigPanel::ShowLayerDetails(StrIdRef NewSelectedLayerName)
{
	if(!EditorCharacter)
	{
		ERROR_("No character active, can't show layer details");
		ClearLayerDetails();
		return;
	}

	SelectedLayerName = NewSelectedLayerName;

	UpdateLayerButtons();
}

void RigPanel::UpdateLayerButtons()
{
	const int Row = QtUi->layerList->currentRow();
	const int Count = QtUi->layerList->count();

	const bool HasSelection = Row != -1;
	const bool NotAtLastLayer = Row < Count - 1;
	const bool NotAtFirstLayer = Row > 0;
	
	QtUi->renameLayerButton->setEnabled(HasSelection);
	QtUi->removeLayerButton->setEnabled(HasSelection);
	QtUi->moveLayerUpButton->setEnabled(HasSelection && NotAtFirstLayer);
	QtUi->moveLayerDownButton->setEnabled(HasSelection && NotAtLastLayer);
}

void RigPanel::AddLayerClicked()
{
	if(!EditorCharacter)
	{
		return;
	}

	const int Row = QtUi->layerList->currentRow();
	const int Count = QtUi->layerList->count();	
	
	bool Ok = false;
	const QString Text = "";
	const Str NewName = ToStr(QInputDialog::getText(this, "New Layer","Enter new layer name", 
		QLineEdit::Normal,Text, &Ok).trimmed());	
	
	// If user canceled or the name is empty, don't add the layer
	if(!Ok || NewName.empty())
	{
		return;
	}
	
	if(EditorCharacter->Character.LocalRig.Layers.Find(NewName))
	{
		Q_EMIT StatusMessage(QString("Unable to make layer with name '%1', there is already a layer with this name.").arg(ToQString(NewName)));
		return;
	}
	
	EditorCharacter->Character.LocalRig.Layers.Append(RigLayer{.Name = NewName, .Parent = u8""});
	
	// Move the new layer to the selected row
	EditorCharacter->Character.LocalRig.Layers.Move(Count, Row == -1 ? Count : Count - Row);
	SelectedLayerName = NewName;
	RefreshLayerList();
	Q_EMIT RigChanged();
}

void RigPanel::RemoveLayerClicked()
{
	const int Row = QtUi->layerList->currentRow();
	if(!EditorCharacter || Row == -1)
	{
		return;
	}

	const int Count = QtUi->layerList->count();
	if(!EditorCharacter->Character.LocalRig.Layers.RemoveAt(Count - 1 - Row))
	{
		return;
	}

	const std::vector<RigLayer>& Layers = EditorCharacter->Character.LocalRig.Layers();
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
	Q_EMIT RigChanged();
}

void RigPanel::MoveLayerUpClicked()
{
	const int Row = QtUi->layerList->currentRow();
	if(!EditorCharacter || Row <= 0)
	{
		return;
	}

	const int Index = QtUi->layerList->count() - 1 - Row;
	if(EditorCharacter->Character.LocalRig.Layers.Move(Index, Index + 1))
	{
		RefreshLayerList();
		Q_EMIT RigChanged();
	}
}

void RigPanel::MoveLayerDownClicked()
{
	const int Row = QtUi->layerList->currentRow();
	if(!EditorCharacter || Row == -1 || Row >= QtUi->layerList->count() - 1)
	{
		return;
	}

	const int Index = QtUi->layerList->count() - 1 - Row;
	if(EditorCharacter->Character.LocalRig.Layers.Move(Index, Index - 1))
	{
		RefreshLayerList();
		Q_EMIT RigChanged();
	}
}

void RigPanel::LayerRenameButtonClicked()
{
	if(!EditorCharacter || SelectedLayerName.empty())
	{
		return;
	}
	
	bool Ok = false;
	const QString Text = ToQString(SelectedLayerName);
	const Str RenameName = ToStr(QInputDialog::getText(this, "Rename Layer", 
		"WARNING: Renaming a rig layer will require manual rework on characters that override this layer.", 
		QLineEdit::Normal,Text, &Ok).trimmed());
	
	// If user canceled or the name didn't change, don't do anything
	if(!Ok || RenameName == SelectedLayerName)
	{
		return;
	}

	if(!EditorCharacter->Character.LocalRig.Layers.Rename(SelectedLayerName, RenameName))
	{
		Q_EMIT StatusMessage(QString("Can't rename layer to \"%1\"").arg(ToQString(RenameName)));
		return;
	}

	SelectedLayerName = RenameName;
	RefreshLayerList();
	Q_EMIT RigChanged();
}
