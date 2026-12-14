// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#include "Editor/RigPanel.h"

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
	connect(QtUi->layerNameEdit, &QLineEdit::editingFinished, this, &RigPanel::LayerNameEdited);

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
	QtUi->layerNameEdit->clear();

	QtUi->layerDetailsGroup->setEnabled(false);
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

	QtUi->layerDetailsGroup->setEnabled(true);
	{
		QSignalBlocker NameBlocker(QtUi->layerNameEdit);
		QtUi->layerNameEdit->setText(ToQString(SelectedLayerName));
	}
	UpdateLayerButtons();
}

void RigPanel::UpdateLayerButtons()
{
	const int Row = QtUi->layerList->currentRow();
	const int Count = QtUi->layerList->count();

	QtUi->removeLayerButton->setEnabled(Row != -1);
	QtUi->moveLayerUpButton->setEnabled(Row > 0);
	QtUi->moveLayerDownButton->setEnabled(Row != -1 && Row < Count - 1);
}

void RigPanel::AddLayerClicked()
{
	if(!EditorCharacter)
	{
		return;
	}

	const int Row = QtUi->layerList->currentRow();
	const int Count = QtUi->layerList->count();
	const int Index = EditorCharacter->Character.LocalRig.Layers.Add(Row == -1 ? Count : Count - Row, u8"Layer");
	SelectedLayerName = EditorCharacter->Character.LocalRig.Layers()[Index].Name;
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

void RigPanel::LayerNameEdited()
{
	if(!EditorCharacter || SelectedLayerName.empty())
	{
		return;
	}

	const StrId NewName = ToStr(QtUi->layerNameEdit->text().trimmed());
	if(NewName == SelectedLayerName)
	{
		return;
	}

	if(!EditorCharacter->Character.RenameLayer(SelectedLayerName, NewName))
	{
		Q_EMIT StatusMessage(QString("Can't rename layer to \"%1\"").arg(ToQString(NewName)));
		QSignalBlocker NameBlocker(QtUi->layerNameEdit);
		QtUi->layerNameEdit->setText(ToQString(SelectedLayerName));
		return;
	}

	SelectedLayerName = NewName;
	RefreshLayerList();
	Q_EMIT RigChanged();
}
