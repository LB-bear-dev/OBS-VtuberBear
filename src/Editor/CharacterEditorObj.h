// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#pragma once
#include <optional>
#include <vector>
#include "CharacterControlCore/CoreTypes.h"
#include "CharacterRig/CharacterFile.h"
#include "CharacterRig/Rig.h"

namespace CharacterControlEditor
{
struct RigEditorObj
{
	Str Name;
	CharacterControlOBS::Rig Data;
};

struct CharacterEditorObj
{
	// Character file operations
	
	// Opens character file from disk, path is made from the character name relative to the vtuberbear content directory
	static CharacterEditorObj Open(StrRef CharacterName);
	
	// Creates a new character with just enough to set a single image
	static CharacterEditorObj New(StrRef CharacterName);
	
	// Saves the active character to disk
	bool Save() const;
	
	// Layer operations
	
	// Inserts a layer at this point in the layer tree
	int AddLayer(int Index);
	
	// Removes the layer at the specified index
	bool RemoveLayer(int Index);
	
	// Renames the layer at the specified index
	bool RenameLayer(StrIdRef OldName, StrIdRef NewName);
	
	// Moves a layer at index X to index Y.
	bool MoveLayer(int Index, int NewIndex);
	
	// Sets the image that goes with a slot in a layer
	bool SetLayerSlot(StrIdRef StyleName, StrIdRef LayerName, StrIdRef SlotName, CharacterControlOBS::StyleImage Image);

	// Add a layer override for a style. This is the layer list for a particular style which needs to match with layers on the rig
	bool AddStyleLayer(StrIdRef StyleName, StrIdRef LayerName);
	
	// Remove a layer override for a style. This is the layer list for a particular style which needs to match with layers on the rig
	bool RemoveStyleLayer(StrIdRef StyleName, StrIdRef LayerName);
	
	Str Name;
	CharacterControlOBS::CharacterFile Character;
	std::vector<RigEditorObj> Rigs;
};
}
