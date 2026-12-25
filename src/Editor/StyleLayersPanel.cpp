// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#include "Editor/StyleLayersPanel.h"

#include <QInputDialog>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QMenu>
#include <QtWidgets/QMessageBox>
#include <util/base.h>

#include "PCH.h"
#include "Strings.h"
#include "ui_StyleLayersPanel.h"
#include "CharacterControlCore/Messaging.h"
#include "CharacterRig/PathRules.h"
#include "Editor/CharacterEditorObj.h"

using namespace CharacterControlEditor;
using namespace CharacterControlOBS;


namespace
{
// Based on the rig, which holds every slot and each of its states each slot can possibly have, and a list of
// slots we've decided to override on this style for this layer: build the total list of all the permutations of slot states
// that could arise from this choice. So if you have a "speaking state" slot with states "speaking" and "not speaking", and then like
// a mood like "happy, sad, angry", this would give you 6 combinations, "speaking:happy", "speaking: sad", "speaking:angry", 
// "not speaking:happy, "not speaking:sad", "Not speaking:angry" and so on. You can stack as many slots as you want on a layer, but it explodes
// the number of combinations you get each time. You don't have to override each one but technically this represents every meaningful state you've created.
std::vector<SlotStateMap> BuildSlotCombinationMap(const std::vector<RigSlot>& RigSlots, const std::vector<StrId>& PickedSlots)
{
	std::vector<SlotStateMap> SlotCombos;
	SlotCombos.push_back(SlotStateMap({}));
	
	for(const StrId& PickedSlotName : PickedSlots)
	{
		const auto FoundSlot = std::ranges::find_if(RigSlots, [&PickedSlotName](const RigSlot& CurrentSlot)
		{
			return CurrentSlot.Name == PickedSlotName;
		});
		
		if(FoundSlot != RigSlots.end() && !FoundSlot->States().empty())
		{
			// make a new copy of the whole map for this generation, it's size is all the permutations prior
			// multiplied by the new combinations of each state this slot brings.
			std::vector<SlotStateMap> SlotCombosGen;
			SlotCombosGen.reserve(SlotCombos.size() * FoundSlot->States().size());
			
			for(const RigSlotState& States : FoundSlot->States())
			{
				const size_t SlotComboCopyIndex = SlotCombosGen.size();
				// copy the last generated list to this part of the new list, each new state gets a full copy of the last list.
				SlotCombosGen.insert(SlotCombosGen.end(), SlotCombos.begin(), SlotCombos.end());
				for (size_t SlotComboIndex = 0; SlotComboIndex < SlotCombos.size(); ++SlotComboIndex)
				{
					// Fill in each new state to each copy of the previous list.
					SlotCombosGen[SlotComboCopyIndex + SlotComboIndex][FoundSlot->Name] = States.Name;
				}
			}
		
			// Move this generation of the slot combos into the main list, completing this generation
			SlotCombos = std::move(SlotCombosGen);
		}
	}
	
	// Re add an empty one for the default
	if(!SlotCombos.front().empty())
	{		
		SlotCombos.push_back(SlotStateMap({}));
	}
	return SlotCombos;
}
}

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
	connect(QtUi->chooseSlotsButton, &QPushButton::clicked, this, &StyleLayersPanel::ChooseSlotsButtonClicked);
}

StyleLayersPanel::~StyleLayersPanel() = default;

void StyleLayersPanel::SetCharacterStyle(CharacterEditorObj* NewCharacter, StrIdRef StyleName)
{
	EditorCharacter = NewCharacter;
	SelectedStyleName = StyleName;
	
	RefreshStyleLayers();
}

std::optional<FilePath> StyleLayersPanel::CopyImageToCharacterFolder(FilePathRef Folder, FilePathRef ImagePath)
{
	std::error_code EC;
	std::filesystem::create_directories(Folder / "Images", EC);
	
	FilePath FullPath(Folder / "Images" / ImagePath.filename());
	while(exists(FullPath))
	{
		QMessageBox ReplaceDialog(QMessageBox::Icon::Question, "Replace Existing Image?", 
			"Image already exists, replace it?", QMessageBox::NoButton, this);
		auto ReplaceButton = ReplaceDialog.addButton("Replace", QMessageBox::ButtonRole::YesRole);
		auto ChooseNameButton = ReplaceDialog.addButton("Choose Name", QMessageBox::ButtonRole::NoRole);
		auto CancelButton = ReplaceDialog.addButton("Cancel", QMessageBox::ButtonRole::RejectRole);
		
		ReplaceDialog.exec();
		
		// Decided not to save
		if(ReplaceDialog.clickedButton() == CancelButton)
		{
			return {};
		}
		
		// go to copying the file even though it already exists
		if(ReplaceDialog.clickedButton() == ReplaceButton)
		{
			break;
		}
		
		// pick a new name inside the character folder, re check if the name is unique
		if(ReplaceDialog.clickedButton() == ChooseNameButton)
		{		
			auto NewNameDialog = QInputDialog::getText(this, "New Name?", 
			"What do you want to rename to?", QLineEdit::Normal, 
			ToQString(FullPath.filename().u8string()));
		
			if(auto NewPath = ResolveInsideFolder(Folder / "Images", ToStr(NewNameDialog)))
			{
				FullPath = NewPath->replace_extension(ImagePath.extension());
			}
		}
	}
	
	copy_file(ImagePath, FullPath, std::filesystem::copy_options::overwrite_existing, EC);
	if(EC)
	{
		Q_EMIT StatusMessage("Copy to character folder failed");
		return {};
	}
	
	return MakeRelativeToFolder(Folder, FullPath);
}

void StyleLayersPanel::PickImage(const SlotStateMap& States)
{
	Style* SelectedStyle = GetSelectedStyle();
	StyleLayer* SelectedLayer = SelectedStyle ? SelectedStyle->GetLayer(SelectedStyleLayerName) : nullptr;
	if(!SelectedLayer)
	{
		return;
	}
	
	// Find this character's folder. We are assuming that this character exists in its folder structure
	if(const auto CharacterFolder = GetCharacterFolder(EditorCharacter->Name))
	{
		// Open a file dialog to find your image, starting inside the folder
		const auto ChosenImage = QFileDialog::getOpenFileName(this, "Choose Image", ToQString(CharacterFolder->u8string()),
			"Images  (*.png *.jpg *.jpeg *.gif *.bmp *.tga *.psd)");
		
		FilePath ChosenImagePath(ToStr(ChosenImage));
		
		if(!ChosenImage.isEmpty())
		{
			auto FinalImagePath = MakeRelativeToFolder(*CharacterFolder, ChosenImagePath);
			if(!FinalImagePath.has_value())
			{
				FinalImagePath = CopyImageToCharacterFolder(*CharacterFolder, ChosenImagePath);
			} 
				
			if(FinalImagePath.has_value())
			{
				SelectedLayer->SetImage(States, StyleImage{.File = FinalImagePath->generic_u8string()});
				ShowStyleLayerSlots();				
				Q_EMIT StyleChanged();
			}
		}
	}
}

Style* StyleLayersPanel::GetSelectedStyle() const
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
	// (so we don't display old layers that are no longer in the rig).
	// Save removing stale fields from the file to a different button, this just decides not to display them.
	setEnabled(true);
	for(const auto& LayerName : SelectedStyle->Layers | std::views::keys)
	{
		if(EditorCharacter->Character.GetRigLayer(LayerName))
		{
			QtUi->styleLayerList->addItem(ToQString(LayerName));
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
	const StyleLayer& Layer = SelectedStyleLayer->second;	
	const auto& SlotCombos = BuildSlotCombinationMap(EditorCharacter->Character.LocalRig.Slots(), SelectedStyleLayer->second.Slots);
	for(const auto& Combo : SlotCombos)
	{
		const auto Row = new QWidget(QtUi->styleLayerDetailsGroup);
		const auto RowLayout = new QHBoxLayout(Row);
		RowLayout->setContentsMargins(0, 0, 0, 0);

		// Add a line for each slot state combo, and display which image is assigned to it.
		const auto ImageEdit = new QLineEdit(Row);
		ImageEdit->setReadOnly(true);
		ImageEdit->setPlaceholderText("(none)");
		for(const SlotImage& Entry : Layer.Images)
		{
			if(Entry.States == Combo)
			{
				ImageEdit->setText(ToQString(Entry.Image.File));
				break;
			}
		}

		RowLayout->addWidget(ImageEdit);

		// Add button to find the image you want for this slot.
		const auto BrowseButton = new QToolButton(Row);
		BrowseButton->setText("...");
		RowLayout->addWidget(BrowseButton);
		connect(BrowseButton, &QToolButton::clicked, this, [this, Combo]
		{
			PickImage(Combo);
		}, Qt::QueuedConnection);
		
		QStringList StateNames;
		for(const auto& [SlotName, StateName] : Combo)
		{
			StateNames.append(ToQString(StateName));
		}
		const QString Label = StateNames.isEmpty() ? QString("Default") : StateNames.join(", ");

		QtUi->styleLayerSlotsLayout->addRow(Label, Row);
	}
}

void StyleLayersPanel::UpdateStyleLayerButtons()
{
	bool CanAddLayer = false;
	if(const auto SelectedStyle = GetSelectedStyle())
	{
		for(const auto& Layer : EditorCharacter->Character.LocalRig.Layers())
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
		for(const auto& Layer : EditorCharacter->Character.LocalRig.Layers())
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
	Style* SelectedStyle = GetSelectedStyle();
	if(!SelectedStyle)
	{
		ERROR_("Style name %s does not exist, cannot add layer %s", SelectedStyleName.c_str(), LayerName.c_str());
		return;
	}

	if(!EditorCharacter->Character.GetRigLayer(LayerName))
	{
		ERROR_("Character rig does not have layer %s, cannot add layer to style %s", LayerName.c_str(), SelectedStyleName.c_str());
		return;
	}

	if(SelectedStyle->AddLayer(LayerName))
	{
		SelectedStyleLayerName = LayerName;
		RefreshStyleLayers();		
		Q_EMIT StyleChanged();
	}
}

void StyleLayersPanel::RemoveStyleLayerClicked()
{
	Style* SelectedStyle = GetSelectedStyle();
	if(!SelectedStyle || SelectedStyleLayerName.empty())
	{
		return;
	}

	if(SelectedStyle->RemoveLayer(SelectedStyleLayerName))
	{
		RefreshStyleLayers();		
		Q_EMIT StyleChanged();
	}
}

void StyleLayersPanel::ChooseSlotsButtonClicked()
{
	Style* SelectedStyle = GetSelectedStyle();
	StyleLayer* SelectedLayer = SelectedStyle ? SelectedStyle->GetLayer(SelectedStyleLayerName) : nullptr;
	if(!SelectedLayer)
	{
		return;
	}
	
	// Spawn a popout box that has a list of check boxes to select the slots.
	QDialog SlotsPickerWindow(this);
	SlotsPickerWindow.setWindowTitle("Choose Slots");	
	const auto SlotsPickerLayout = new QVBoxLayout(&SlotsPickerWindow);
	
	std::vector<QCheckBox*> SlotsPickerCheckBoxes;
	for(auto& Slot : EditorCharacter->Character.LocalRig.Slots)
	{
		auto Checkbox = new QCheckBox(ToQString(Slot.Name));
		Checkbox->setChecked(std::ranges::contains(SelectedLayer->Slots, Slot.Name));
		SlotsPickerLayout->addWidget(Checkbox);
		SlotsPickerCheckBoxes.push_back(Checkbox);
	}
	
	for(auto& Rig : EditorCharacter->Character.Rigs)
	{
		if(Rig.LoadedRig.get())
		{
			for(auto& Slot : Rig.LoadedRig->Slots)
			{
				auto Checkbox = new QCheckBox(ToQString(Slot.Name));
				Checkbox->setChecked(std::ranges::contains(SelectedLayer->Slots, Slot.Name));
				SlotsPickerLayout->addWidget(Checkbox);
				SlotsPickerCheckBoxes.push_back(Checkbox);
			}
		}
	}

	// Add standard Ok/Cancel functionality
	const auto SlotsPickerDialog = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
	connect(SlotsPickerDialog, &QDialogButtonBox::accepted, &SlotsPickerWindow, &QDialog::accept);
	connect(SlotsPickerDialog, &QDialogButtonBox::rejected, &SlotsPickerWindow, &QDialog::reject);
	SlotsPickerLayout->addWidget(SlotsPickerDialog);
	
	if(SlotsPickerWindow.exec() )
	{
		for(const auto Slot : SlotsPickerCheckBoxes)
		{
			auto FoundSlot = std::ranges::find(SelectedLayer->Slots, ToStr(Slot->text()));

			// UI checked, but no slot with that name exists, add the slot
			if(Slot->checkState() == Qt::CheckState::Checked && FoundSlot == SelectedLayer->Slots.end())
			{
				SelectedLayer->AddSlot(ToStr(Slot->text()));
			}

			// UI unchecked, but slot is in the list, remove the slot
			if(Slot->checkState() != Qt::CheckState::Checked && FoundSlot != SelectedLayer->Slots.end())
			{
				SelectedLayer->RemoveSlot(ToStr(Slot->text()));
			}
		}	

		Q_EMIT StyleChanged();
	}

	ShowStyleLayerSlots();
}
