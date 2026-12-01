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
	Str Name;
	CharacterControlOBS::CharacterFile Data;
	std::vector<RigEditorObj> Rigs;

	static CharacterEditorObj Open(StrRef CharacterName);
	static CharacterEditorObj New(StrRef CharacterName);

	bool Save() const;
};
}
