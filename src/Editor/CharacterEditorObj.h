// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#pragma once
#include <optional>
#include <vector>
#include "CharacterControlCore/CoreTypes.h"
#include "CharacterRig/CharacterFile.h"
#include "CharacterRig/NamedList.h"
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
	
	Str Name;
	CharacterControlOBS::CharacterFile Character;
	CharacterControlOBS::NamedList<RigEditorObj> Rigs;
};
}
