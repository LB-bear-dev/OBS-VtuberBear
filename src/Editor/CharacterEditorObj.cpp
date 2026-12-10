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
	RigLayer DefaultLayer;
	DefaultLayer.Name = DefaultLayerName;
	EditorCharacter.Character.LocalRig.Layers.emplace_back(std::move(DefaultLayer));
	
	Style NewStyle;
	NewStyle.Name = DefaultStyleName;
	NewStyle.When.Groups.emplace_back().Op = Condition::Operator::All;
	NewStyle.Layers.try_emplace(DefaultLayerName);
	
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

StyleLayer* CharacterEditorObj::GetStyleLayer(StrIdRef StyleName, StrIdRef LayerName)
{
	Style* FoundStyle = Character.GetStyle(StyleName);
	if(!FoundStyle)
	{
		ERROR_("Style name %s does not exist, cannot get layer %s", StyleName.c_str(), LayerName.c_str());
		return nullptr;
	}

	const auto FoundLayer = FoundStyle->Layers.find(LayerName);
	if(FoundLayer == FoundStyle->Layers.end())
	{
		ERROR_("Style %s has no layer %s", StyleName.c_str(), LayerName.c_str());
		return nullptr;
	}

	return &FoundLayer->second;
}

bool CharacterEditorObj::AddStyleLayerSlot(StrIdRef StyleName, StrIdRef LayerName, StrIdRef SlotName)
{
	StyleLayer* FoundLayer = GetStyleLayer(StyleName, LayerName);
	if(!FoundLayer)
	{
		return false;
	}

	if(std::ranges::find(FoundLayer->Slots, SlotName) != FoundLayer->Slots.end())
	{
		WARN_("Layer %s in style %s already has slot %s, not adding slot again", LayerName.c_str(), StyleName.c_str(), SlotName.c_str());
		return false;
	}

	FoundLayer->Slots.push_back(SlotName);
	return true;
}

bool CharacterEditorObj::RemoveStyleLayerSlot(StrIdRef StyleName, StrIdRef LayerName, StrIdRef SlotName)
{
	StyleLayer* FoundLayer = GetStyleLayer(StyleName, LayerName);
	if(!FoundLayer)
	{
		return false;
	}

	if(std::erase(FoundLayer->Slots, SlotName) == 0)
	{
		ERROR_("Layer %s in style %s has no slot %s to remove", LayerName.c_str(), StyleName.c_str(), SlotName.c_str());
		return false;
	}

	return true;
}

bool CharacterEditorObj::SetStyleLayerImage(StrIdRef StyleName, StrIdRef LayerName, const SlotStateMap& States, StyleImage Image)
{
	StyleLayer* FoundLayer = GetStyleLayer(StyleName, LayerName);
	if(!FoundLayer)
	{
		return false;
	}

	for(SlotImage& Existing : FoundLayer->Images)
	{
		if(Existing.States == States)
		{
			Existing.Image = std::move(Image);
			return true;
		}
	}

	FoundLayer->Images.emplace_back(States, std::move(Image));
	return true;
}
