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
	
	// Add a layer override for a style. This is the layer list for a particular style which needs to match with layers on the rig
	bool AddStyleLayer(StrIdRef StyleName, StrIdRef LayerName);
	
	// Remove a layer override for a style. This is the layer list for a particular style which needs to match with layers on the rig
	bool RemoveStyleLayer(StrIdRef StyleName, StrIdRef LayerName);

	CharacterControlOBS::StyleLayer* GetStyleLayer(StrIdRef StyleName, StrIdRef LayerName);

	// For a style, bind a slot to a particular layer. The expected images are all combinations of values for each slot
	bool AddStyleLayerSlot(StrIdRef StyleName, StrIdRef LayerName, StrIdRef SlotName);

	// Remove a slot from a layer. This means images do not need to be bound to the permutations of that slot value combo
	bool RemoveStyleLayerSlot(StrIdRef StyleName, StrIdRef LayerName, StrIdRef SlotName);

	// For a layer in a style, we've decided which slots apply. One image corresponds to each permutation of the states in each slot the layer adds.
	bool SetStyleLayerImage(StrIdRef StyleName, StrIdRef LayerName, const CharacterControlOBS::SlotStateMap& States, CharacterControlOBS::StyleImage Image);
	
	Str Name;
	CharacterControlOBS::CharacterFile Character;
	std::vector<RigEditorObj> Rigs;
};
}
