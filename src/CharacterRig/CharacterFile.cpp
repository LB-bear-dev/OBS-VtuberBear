// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#include "CharacterRig/CharacterFile.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <glaze/glaze.hpp>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <ranges>
#include <util/base.h>
#include "CharacterControlCore/Messaging.h"
#include "CharacterRig/PathRules.h"

using namespace CharacterControlOBS;

namespace
{
std::map<FilePath, std::shared_ptr<const Rig>> LoadedRigs;
std::map<Str, std::shared_ptr<const CharacterFile>> LoadedCharacters;
}

bool RigRef::Load(StrRef CharacterName)
{
	if(const std::optional<FilePath> FoundRigFolder = GetRigFolder(CharacterName, Name); FoundRigFolder.has_value())
	{
		const FilePath FoundRigPath = RigFilePath(*FoundRigFolder, Name);
		auto [FoundRig, Added] = LoadedRigs.try_emplace(FoundRigPath);

		if(Added)
		{
			FoundRig->second = std::make_shared<const Rig>(Rig::Load(FoundRigPath));
		}

		LoadedRig = FoundRig->second;

		INFO_("Loaded Rig \"%s\" from path \"%s\"", Name.c_str(), LogPath(FoundRigPath).c_str());
		return true;
	}

	WARN_("Could not load Rig \"%s\" from any source", Name.c_str());
	return false;
}

CharacterFile CharacterFile::Load(StrRef Name)
{
	CharacterFile Character;

	const std::optional<FilePath> Folder = GetCharacterFolder(Name);
	if(!Folder)
	{
		ERROR_("\"%s\" is not a valid character name.", Name.c_str());
		return Character;
	}

	const FilePath Path = CharacterFilePath(*Folder);

	std::ifstream File(Path, std::ios::binary);
	if(!File)
	{
		ERROR_("Cannot open %s.", LogPath(Path).c_str());
		return Character;
	}

	const Str FileContents{std::istreambuf_iterator(File), std::istreambuf_iterator<char>()};
	if(const auto Error = glz::read<glz::opts{.error_on_unknown_keys = false}>(Character, FileContents))
	{
		ERROR_("%s has errors, character may be incomplete.\n%s", LogPath(Path).c_str(), format_error(Error, FileContents).c_str());
	}

	INFO_("Character file %s loaded", LogPath(Path).c_str());

	for(auto& RigRef : Character.Rigs)
	{
		RigRef.Load(Name);
	}

	return Character;
}

void CharacterFile::LoadAll()
{
	LoadedCharacters.clear();

	for(StrRef Name : FindCharacterNames())
	{
		LoadedCharacters[Name] = std::make_shared<const CharacterFile>(Load(Name));
	}
}

bool CharacterFile::Save(FilePathRef Folder) const
{
	const FilePath Path = CharacterFilePath(Folder);

	std::error_code Ec;
	std::filesystem::create_directories(Folder, Ec);

	std::string FileContents;
	if(const auto Error = glz::write<glz::opts{.minified = true}>(*this, FileContents))
	{
		ERROR_("Cannot write character %s.\n%s", LogPath(Path).c_str(), format_error(Error, FileContents).c_str());
		return false;
	}

	std::ofstream File(Path, std::ios::binary);
	if(!(File << FileContents))
	{
		ERROR_("Cannot save to disk %s.", LogPath(Path).c_str());
		return false;
	}

	INFO_("Character file %s written successfully", LogPath(Path).c_str());

	return true;
}

Style* CharacterFile::GetStyle(StrRef StyleName)
{
	for(auto& [Name, Styles] : StyleGroups)
	{
		auto FoundStyle = std::ranges::find_if(Styles.begin(), Styles.end(),
			[&StyleName](const Style& Style)
			{
				return Style.Name == StyleName;
			});
		
		if(FoundStyle != Styles.end())
		{
			return &*FoundStyle;
		}
	}
	
	return nullptr;
}

const RigLayer* CharacterFile::GetRigLayer(StrRef LayerName) const
{
	for(auto& Rig : Rigs)
	{
		if(Rig.LoadedRig)
		{
			if(const RigLayer* FoundLayer = Rig.LoadedRig->Layers.Find(LayerName))
			{
				return FoundLayer;
			}
		}
	}	
	
	if(const RigLayer* FoundLayer = LocalRig.Layers.Find(LayerName))
	{
		return FoundLayer;
	}
	
	return nullptr;
}

bool CharacterFile::RenameLayer(StrIdRef OldName, StrIdRef NewName)
{
	if(!GetRigLayer(OldName))
	{
		ERROR_("Layer name %s does not exist, cannot rename layer", OldName.c_str());
		return false;
	}

	if(NewName.empty())
	{
		ERROR_("Layer name %s is empty, cannot rename layer", OldName.c_str());
		return false;
	}

	if(GetRigLayer(NewName))
	{
		ERROR_("Layer name %s already exists, cannot rename layer", NewName.c_str());
		return false;
	}

	if(!LocalRig.Layers.Rename(OldName, NewName))
	{
		return false;
	}

	for(auto& [StyleGroupName, Styles] : StyleGroups)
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

std::shared_ptr<const CharacterFile> CharacterControlOBS::FindCharacterByName(StrRef Name)
{
	const auto Found = LoadedCharacters.find(Name);
	return Found != LoadedCharacters.end() ? Found->second : nullptr;
}

std::shared_ptr<const CharacterFile> CharacterControlOBS::FindCharacterByAlias(StrIdRef Service, StrIdRef Id)
{
	if(!Id.empty())
	{
		for(const std::shared_ptr<const CharacterFile>& Character : LoadedCharacters | std::views::values)
		{
			const auto Ids = Character->Aliases.find(Service);
			if(Ids != Character->Aliases.end() && std::ranges::find(Ids->second, Id) != Ids->second.end())
			{
				return Character;
			}
		}
	}

	ERROR_("Character %s was not found, trying default", Id.c_str());
	if(std::shared_ptr<const CharacterFile> Default = FindCharacterByName(DefaultCharacterName))
	{
		return Default;
	}

	ERROR_("Default character also not found");
	return {};
}
