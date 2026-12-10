// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#include "Editor/StyleLayersPanel.h"

#include <QtWidgets/QLineEdit>
#include <QtWidgets/QMenu>

#include "PCH.h"
#include "Strings.h"
#include "ui_StyleLayersPanel.h"
#include "Editor/CharacterEditorObj.h"

using namespace CharacterControlEditor;

StyleLayersPanel::StyleLayersPanel(QWidget* Parent)
	: QWidget(Parent), QtUi(std::make_unique<Ui::StyleLayersPanel>())
{
	QtUi->setupUi(this);

	connect(QtUi->styleLayerList, &QListWidget::currentItemChanged, this, [this](const QListWidgetItem* Current, QListWidgetItem*)
	{
		if(!Current)
		{
			SelectedStyleLayerName.clear();
			ClearStyleLayerSlots();
		}
		else
		{
			SelectedStyleLayerName = ToStr(Current->text());
			ShowStyleLayerSlots();
		}
		UpdateStyleLayerButtons();
	});

	const auto AddLayerMenu = new QMenu(QtUi->addStyleLayerButton);
	QtUi->addStyleLayerButton->setMenu(AddLayerMenu);
	connect(AddLayerMenu, &QMenu::aboutToShow, this, &StyleLayersPanel::FillStyleLayerMenu);
	connect(QtUi->removeStyleLayerButton, &QToolButton::clicked, this, &StyleLayersPanel::RemoveStyleLayerClicked);
}

StyleLayersPanel::~StyleLayersPanel() = default;

void StyleLayersPanel::SetCharacterStyle(CharacterEditorObj* NewCharacter, StrIdRef StyleName)
{
	EditorCharacter = NewCharacter;
	SelectedStyleName = StyleName;
	
	RefreshStyleLayers();
}

CharacterControlOBS::Style* StyleLayersPanel::GetSelectedStyle() const
{
	return EditorCharacter ? EditorCharacter->Character.GetStyle(SelectedStyleName) : nullptr;
}

void StyleLayersPanel::RefreshStyleLayers()
{
	QSignalBlocker Blocker(QtUi->styleLayerList);
	QtUi->styleLayerList->clear();
	setEnabled(false);

	// If there's no character being edited, the layer dock shouldn't be active.
	// Same with if there's no selected style
	const auto SelectedStyle = GetSelectedStyle();
	if(!SelectedStyle)
	{
		ClearStyleLayerSlots();
		UpdateStyleLayerButtons();
		return;
	}
	
	// Got a style and a character, display all the layers in this style that match a layer in the rigs
	// (so we don't display old layers that are no longer in the rig)
	// Save removing stale fields from the file to a different button, this just decides not to display them.
	setEnabled(true);
	for(const auto& Key : SelectedStyle->Layers | std::views::keys)
	{
		if(EditorCharacter->Character.GetRigLayer(Key))
		{
			QtUi->styleLayerList->addItem(ToQString(Key));
		}
	}
	
	// Set the selected layer from the saved name
	auto FoundSelectedLayer = QtUi->styleLayerList->findItems(ToQString(SelectedStyleLayerName), Qt::MatchExactly);
	if(!FoundSelectedLayer.isEmpty())
	{
		QtUi->styleLayerList->setCurrentItem(FoundSelectedLayer[0]);
		ShowStyleLayerSlots();
	} 
	else
	{
		SelectedStyleLayerName.clear();
		ClearStyleLayerSlots();
	}
	
	UpdateStyleLayerButtons();
}

void StyleLayersPanel::ClearStyleLayerSlots()
{
	while(QtUi->styleLayerSlotsLayout->rowCount() > 0)
	{
		QtUi->styleLayerSlotsLayout->removeRow(0);
	}

	QtUi->styleLayerDetailsGroup->setTitle("");
	QtUi->styleLayerDetailsGroup->setEnabled(false);
}

void StyleLayersPanel::ShowStyleLayerSlots()
{
	ClearStyleLayerSlots();
	
	const auto SelectedStyle = GetSelectedStyle();
	if(!SelectedStyle)
	{
		return;
	}
	
	const auto SelectedStyleLayer = SelectedStyle->Layers.find(SelectedStyleLayerName);
	if(SelectedStyleLayer == SelectedStyle->Layers.end())
	{
		return;
	}

	QtUi->styleLayerDetailsGroup->setEnabled(true);
	QtUi->styleLayerDetailsGroup->setTitle("Layer: " + ToQString(SelectedStyleLayerName));

	// for each slot, setup which images the layer is going to respond to.
	const auto& SlotImages = SelectedStyleLayer->second.SlotImages;
	for(const auto& Slot : EditorCharacter->Character.LocalRig.Slots)
	{
		const auto Row = new QWidget(QtUi->styleLayerDetailsGroup);
		const auto RowLayout = new QHBoxLayout(Row);
		RowLayout->setContentsMargins(0, 0, 0, 0);

		// Add a line for each slot, and display which image is put for each slot.
		const auto ImageEdit = new QLineEdit(Row);
		ImageEdit->setReadOnly(true);
		ImageEdit->setPlaceholderText("(none)");
		const auto SlotImage = SlotImages.find(Slot.Name);
		if(SlotImage != SlotImages.end())
		{
			ImageEdit->setText(ToQString(SlotImage->second.File));
		}
		RowLayout->addWidget(ImageEdit);

		// Add button to find the image you want for this slot.
		const auto BrowseButton = new QToolButton(Row);
		BrowseButton->setText("...");
		RowLayout->addWidget(BrowseButton);

		QtUi->styleLayerSlotsLayout->addRow(ToQString(Slot.Name), Row);
	}
}

void StyleLayersPanel::UpdateStyleLayerButtons()
{
	bool CanAddLayer = false;
	if(const auto SelectedStyle = GetSelectedStyle())
	{
		for(const auto& Layer : EditorCharacter->Character.LocalRig.Layers)
		{
			if(!SelectedStyle->Layers.contains(Layer.Name))
			{
				CanAddLayer = true;
				break;
			}
		}
	}
	
	// Enable layer add if there's any layers left to add, enable layer remove if there's
	// any layers in the style.
	QtUi->addStyleLayerButton->setEnabled(CanAddLayer);
	QtUi->removeStyleLayerButton->setEnabled(QtUi->styleLayerList->currentRow() != -1);
}

void StyleLayersPanel::FillStyleLayerMenu()
{
	QMenu* Menu = QtUi->addStyleLayerButton->menu();
	Menu->clear();
	
	if(const auto SelectedStyle = GetSelectedStyle())
	{
		for(const auto& Layer : EditorCharacter->Character.LocalRig.Layers)
		{
			if(!SelectedStyle->Layers.contains(Layer.Name))
			{
				const QAction* LayerAction = Menu->addAction(ToQString(Layer.Name));
				connect(LayerAction, &QAction::triggered, this, [this, LayerName = Layer.Name]
				{
					AddStyleLayerClicked(LayerName);
				});
			}
		}
	}
}

void StyleLayersPanel::AddStyleLayerClicked(StrIdRef LayerName)
{
	if(EditorCharacter && EditorCharacter->AddStyleLayer(SelectedStyleName, LayerName))
	{
		SelectedStyleLayerName = LayerName;
		RefreshStyleLayers();
	}
}

void StyleLayersPanel::RemoveStyleLayerClicked()
{
	if(!EditorCharacter || SelectedStyleLayerName.empty())
	{
		return;
	}

	if(EditorCharacter->RemoveStyleLayer(SelectedStyleName, SelectedStyleLayerName))
	{
		RefreshStyleLayers();
	}
}
