// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#include "Editor/CharacterEditorObj.h"
#include "PCH.h"

#include <util/base.h>

#include "plugin-macros.h"
#include "CharacterControlCore/Messaging.h"
#include "CharacterRig/PathRules.h"

using namespace CharacterControlEditor;
using namespace CharacterControlOBS;

CharacterEditorObj CharacterEditorObj::Open(StrRef CharacterName)
{
	// load the character
	CharacterEditorObj EditorCharacter;
	EditorCharacter.Name = CharacterName;
	EditorCharacter.Character = CharacterFile::Load(CharacterName);

	// load any shared rigs
	for(const RigRef& Ref : EditorCharacter.Character.Rigs)
	{
		RigEditorObj RigDoc;
		RigDoc.Name = Ref.Name;
		if(const std::optional<FilePath> Folder = GetRigFolder(CharacterName, Ref.Name))
		{
			RigDoc.Data = Rig::Load(RigFilePath(*Folder, RigDoc.Name));
		}
		EditorCharacter.Rigs.EmplaceAppend(std::move(RigDoc));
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
	EditorCharacter.Character.LocalRig.Layers.EmplaceAppend(std::move(DefaultLayer));
	
	Style NewStyle;
	NewStyle.Name = DefaultStyleName;
	NewStyle.When.Groups.emplace_back().Op = Condition::Operator::All;
	NewStyle.Layers.try_emplace(DefaultLayerName);
	
	StyleGroup NewStyleGroup;
	NewStyleGroup.Name = DefaultGroupStyleName;
	NewStyleGroup.Styles.EmplaceAppend(std::move(NewStyle));
	EditorCharacter.Character.StyleGroups.EmplaceAppend(std::move(NewStyleGroup));
	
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
