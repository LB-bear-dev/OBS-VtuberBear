// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#include "PCH.h"
#include "Editor/CharacterEditorObj.h"
#include "CharacterRig/PathRules.h"

using namespace CharacterControlEditor;
using namespace CharacterControlOBS;

CharacterEditorObj CharacterEditorObj::Open(StrRef CharacterName)
{
	// load the character
	CharacterEditorObj EditorCharacter;
	EditorCharacter.Name = CharacterName;
	EditorCharacter.Data = CharacterFile::Load(CharacterName);

	// load any shared rigs
	for(const RigRef& Ref : EditorCharacter.Data.Rigs)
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
	EditorCharacter.Data.LocalRig.Slots.emplace_back(std::move(DefaultSlot));
	
	Style NewStyle;
	NewStyle.Name = DefaultStyleName;
	NewStyle.When.Groups.emplace_back().Op = Condition::Operator::All;
	
	StyleGroup NewStyleGroup;
	NewStyleGroup.Name = NewStyle.Name;
	NewStyleGroup.Styles.emplace_back(std::move(NewStyle));
	EditorCharacter.Data.StyleGroups.emplace_back(std::move(NewStyleGroup));
	
	return EditorCharacter;
}

bool CharacterEditorObj::Save() const
{
	const std::optional<FilePath> Folder = GetCharacterFolder(Name);
	if(!Folder)
	{
		return false;
	}

	bool AllSaved = Data.Save(*Folder);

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
