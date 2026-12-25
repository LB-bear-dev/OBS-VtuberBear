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
	EditorCharacter.Character = CharacterFile::New(CharacterName);
	
	return EditorCharacter;
}

bool CharacterEditorObj::Save() const
{
	bool AllSaved = Character.Save();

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
