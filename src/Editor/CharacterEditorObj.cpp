// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#include "Editor/CharacterEditorObj.h"
#include "PCH.h"

#include <span>
#include <util/base.h>

#include "plugin-macros.h"
#include "CharacterControlCore/Messaging.h"
#include "CharacterRig/PathRules.h"

using namespace CharacterControlEditor;
using namespace CharacterControlOBS;

namespace
{
template <typename ContainerType>
bool IndexInBounds(const ContainerType& Container, int Index)
{
	return Index >= 0 && static_cast<size_t>(Index) < std::size(Container);
}
}

CharacterEditorObj CharacterEditorObj::Open(StrRef CharacterName)
{
	// load the character
	CharacterEditorObj EditorCharacter;
	EditorCharacter.Name = CharacterName;
	EditorCharacter.Character = CharacterFile::Load(CharacterName);

	// load any shared rigs
	for(const RigRef& Ref : EditorCharacter.Character.Rigs)
	{
		RigEditorObj& RigDoc = EditorCharacter.Rigs.emplace_back();
		RigDoc.Name = Ref.Name;
		if(const std::optional<FilePath> Folder = GetRigFolder(CharacterName, Ref.Name))
		{
			RigDoc.Data = Rig::Load(RigFilePath(*Folder, RigDoc.Name));
		}
	}

	return EditorCharacter;
}

CharacterEditorObj CharacterEditorObj::New(StrRef CharacterName)
{
	CharacterEditorObj EditorCharacter;
	EditorCharacter.Name = CharacterName;
	
	// This is the minimum amount of setup to get a single image to show up.
	RigSlot DefaultSlot;
	DefaultSlot.Name = DefaultSlotName;
	DefaultSlot.When.emplace_back().Op = Condition::Operator::All;	
	EditorCharacter.Character.LocalRig.Slots.emplace_back(std::move(DefaultSlot));
	
	RigLayer DefaultLayer;
	DefaultLayer.Name = DefaultLayerName;
	EditorCharacter.Character.LocalRig.Layers.emplace_back(std::move(DefaultLayer));
	
	Style NewStyle;
	NewStyle.Name = DefaultStyleName;
	NewStyle.When.Groups.emplace_back().Op = Condition::Operator::All;
	
	StyleGroup NewStyleGroup;
	NewStyleGroup.Name = DefaultGroupStyleName;
	NewStyleGroup.Styles.emplace_back(std::move(NewStyle));
	EditorCharacter.Character.StyleGroups.emplace_back(std::move(NewStyleGroup));
	
	return EditorCharacter;
}

bool CharacterEditorObj::Save() const
{
	const std::optional<FilePath> Folder = GetCharacterFolder(Name);
	if(!Folder)
	{
		return false;
	}

	bool AllSaved = Character.Save(*Folder);

	for(const RigEditorObj& RigDoc : Rigs)
	{
		if(const std::optional<FilePath> RigFolder = GetRigFolder(Name, RigDoc.Name))
		{
			if(!RigDoc.Data.Save(RigFilePath(*RigFolder, RigDoc.Name)))
			{
				AllSaved = false;
			}
		}
	}

	return AllSaved;
}

namespace
{
// Look for the first name like "Layer X" where X is a number we don't have yet
Str FindLayerName(const RigLayerList& Layers)
{
	int LayerNameIndex = 1;	
	StrId LayerName = u8"Layer 1";
	
	for(size_t LayerIndex = 0; LayerIndex < Layers.size(); ++LayerIndex)
	{
		if(Layers[LayerIndex].Name == LayerName)
		{
			++LayerNameIndex;
			LayerName = u8"Layer " + ToStr(std::to_string(LayerNameIndex));
			// going to increment back to 0 immediately
			LayerIndex = -1;
		}
	}
	
	return LayerName;
}
}

int CharacterEditorObj::AddLayer(int Index)
{
	// sanitize
	Index = std::clamp(Index, 0, static_cast<int>(Character.LocalRig.Layers.size()));
	
	RigLayer NewLayer;
	NewLayer.Name = FindLayerName(Character.LocalRig.Layers);
	Character.LocalRig.Layers.insert(Character.LocalRig.Layers.begin() + Index, std::move(NewLayer));
		
	return Index;
}

bool CharacterEditorObj::RemoveLayer(int Index)
{
	if(!IndexInBounds(Character.LocalRig.Layers, Index))
	{
		ERROR_("Index %d out of bounds, cannot remove layer", Index);
		return false;
	}
	
	Character.LocalRig.Layers.erase(Character.LocalRig.Layers.begin() + Index);
	return true;
}

bool CharacterEditorObj::RenameLayer(StrIdRef OldName, StrIdRef NewName)
{
	RigLayer* RenamedLayer = Character.GetRigLayer(OldName);
	if(!RenamedLayer)
	{
		ERROR_("Layer name %s does not exist, cannot rename layer", OldName.c_str());
		return false;
	}
	
	if(NewName.empty())
	{
		ERROR_("Layer name %s is empty, cannot rename layer", OldName.c_str());
		return false;
	}

	if(Character.GetRigLayer(NewName))
	{
		ERROR_("Layer name %s already exists, cannot rename layer", NewName.c_str());
		return false;
	}
	
	RenamedLayer->Name = NewName;
	
	for(auto& [StyleGroupName, Styles] : Character.StyleGroups)
	{
		for(Style& RenameStyle : Styles)
		{
			if(RenameStyle.Layers.contains(OldName))
			{
				RenameStyle.Layers[NewName] = RenameStyle.Layers[OldName];			
				RenameStyle.Layers.erase(OldName);
			}
		}
	}
	
	return true;
}

bool CharacterEditorObj::MoveLayer(int Index, int NewIndex)
{
	if(!IndexInBounds(Character.LocalRig.Layers, Index) || 
		!IndexInBounds(Character.LocalRig.Layers, NewIndex))
	{
		return false;
	}
	
	RigLayer Item = std::move(Character.LocalRig.Layers[Index]);
	Character.LocalRig.Layers.erase(Character.LocalRig.Layers.begin() + Index);
	Character.LocalRig.Layers.insert(Character.LocalRig.Layers.begin() + NewIndex, std::move(Item));
	return true;
}

bool CharacterEditorObj::SetLayerSlot(StrIdRef StyleName, StrIdRef LayerName, StrIdRef SlotName, StyleImage Image)
{
	Style* FoundStyle = Character.GetStyle(StyleName);
	if(!FoundStyle)
	{
		ERROR_("Style name %s does not exist, cannot set slot", StyleName.c_str());
		return false;
	}
	
	FoundStyle->Layers[LayerName].SlotImages.insert_or_assign(SlotName, std::move(Image));
	return true;
}

bool CharacterEditorObj::AddStyleLayer(StrIdRef StyleName, StrIdRef LayerName)
{
	Style* FoundStyle = Character.GetStyle(StyleName);
	if(!FoundStyle)
	{
		ERROR_("Style name %s does not exist, cannot add layer %s", StyleName.c_str(), LayerName.c_str());
		return false;
	}
	
	if(!Character.GetRigLayer(LayerName))
	{
		ERROR_("Character rig does not have layer %s, cannot add layer to style %s", LayerName.c_str(), StyleName.c_str());
		return false;
	}

	if(!FoundStyle->Layers.try_emplace(LayerName).second)
	{
		WARN_("Style %s already has layer %s, not adding layer again", StyleName.c_str(), LayerName.c_str());
		return false;
	}

	return true;
}

bool CharacterEditorObj::RemoveStyleLayer(StrIdRef StyleName, StrIdRef LayerName)
{
	Style* FoundStyle = Character.GetStyle(StyleName);
	if(!FoundStyle)
	{
		ERROR_("Style name %s does not exist, cannot remove layer %s", StyleName.c_str(), LayerName.c_str());
		return false;
	}
	
	if(FoundStyle->Layers.erase(LayerName) == 0)
	{
		ERROR_("Style %s has no layer %s to remove", StyleName.c_str(), LayerName.c_str());
		return false;
	}

	return true;
}
