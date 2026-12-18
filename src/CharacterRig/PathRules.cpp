// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#include "CharacterRig/PathRules.h"
#include <filesystem>
#include <vector>
#include <util/base.h>
#include "CharacterControlCore/Messaging.h"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <ShlObj.h>

namespace
{
FilePath RigsFolder(FilePathRef Folder)
{
	return Folder / "Rigs";
}

FilePath FindContentRoot()
{
	FilePath Root;

	PWSTR Documents = nullptr;
	const HRESULT Result = SHGetKnownFolderPath(FOLDERID_Documents, KF_FLAG_DEFAULT, nullptr, &Documents);
	if(SUCCEEDED(Result))
	{
		Root = FilePath(Documents) / "VTuberBear";
	}
	else
	{
		ERROR_("Cannot find the Documents folder");
	}

	CoTaskMemFree(Documents);
	return Root;
}
}

std::optional<FilePath> CharacterControlOBS::ResolveInsideFolder(FilePathRef Folder, StrRef Path)
{
	const FilePath Relative = FilePath(std::u8string(Path.begin(), Path.end())).lexically_normal();

	// Make sure the relative path is actually relative. It can't try to escape the current folder or name a drive if it's relative.
	if(Relative.empty() || Relative == "." || Relative.has_root_name() || Relative.has_root_directory() || *Relative.begin() == FilePath(".."))
	{
		return {};
	}

	return Folder / Relative;
}

std::optional<FilePath> CharacterControlOBS::MakeRelativeToFolder(FilePathRef Folder, FilePathRef Path)
{
	std::error_code EC;
	FilePath RelPath = std::filesystem::relative(Path, Folder, EC);
	if(!EC && ResolveInsideFolder(Folder, RelPath.u8string()))
	{
		return RelPath;
	}
	
	return {};
}

Str CharacterControlOBS::LogPath(FilePathRef Path)
{
	const std::u8string Utf8 = Path.u8string();
	return {Utf8.begin(), Utf8.end()};
}

FilePath CharacterControlOBS::GetContentRoot()
{
	static const FilePath Root = FindContentRoot();
	return Root;
}

FilePath CharacterControlOBS::GetSharedRigsFolder()
{
	return RigsFolder(GetContentRoot());
}

FilePath CharacterControlOBS::GetCharactersFolder()
{
	return GetContentRoot() / "Characters";
}

std::optional<FilePath> CharacterControlOBS::GetCharacterFolder(StrRef Name)
{
	return ResolveInsideFolder(GetCharactersFolder(), Name);
}

FilePath CharacterControlOBS::GetDefaultCharacterFolder()
{
	return GetCharactersFolder() / DefaultCharacterName;
}

FilePath CharacterControlOBS::CharacterFilePath(FilePathRef Folder)
{
	return Folder / "character.json";
}

bool CharacterControlOBS::HasCharacterFile(FilePathRef Folder)
{
	std::error_code Error;
	return is_regular_file(CharacterFilePath(Folder), Error);
}

std::vector<Str> CharacterControlOBS::FindCharacterNames()
{
	std::vector<Str> Names;

	std::error_code Error;
	for(const auto& Entry : std::filesystem::directory_iterator(GetCharactersFolder(), Error))
	{
		if(HasCharacterFile(Entry.path()))
		{
			Names.push_back(Entry.path().filename().u8string());
		}
	}

	return Names;
}

FilePath CharacterControlOBS::RigFilePath(FilePathRef Folder, StrRef RigName)
{
	return Folder / (RigName + u8".Json");
}

std::optional<FilePath> CharacterControlOBS::GetRigFolder(StrRef CharacterName, StrRef RigName)
{
	std::vector<FilePath> SearchFolders;
	if(const std::optional<FilePath> Character = GetCharacterFolder(CharacterName))
	{
		SearchFolders.push_back(RigsFolder(*Character));
	}

	SearchFolders.push_back(GetSharedRigsFolder());

	for(FilePathRef Folder : SearchFolders)
	{
		const std::optional<FilePath> Path = ResolveInsideFolder(Folder, RigName + u8".Json");
		if(std::error_code Error; Path && is_regular_file(*Path, Error))
		{
			return Folder.lexically_normal();
		}
	}

	return {};
}
