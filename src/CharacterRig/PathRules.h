// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#pragma once
#include <optional>
#include <vector>
#include "CharacterControlCore/CoreTypes.h"

namespace CharacterControlOBS
{
inline constexpr auto DefaultCharacterName = u8"default";

// gets a filename from a path that is relative to a folder
std::optional<FilePath> ResolveInsideFolder(FilePathRef Folder, StrRef Path);

// makes a file somewhere else relative to a particular folder
std::optional<FilePath> MakeRelativeToFolder(FilePathRef Folder, FilePathRef Path);

Str LogPath(FilePathRef Path);

FilePath GetContentRoot();

FilePath GetSharedRigsFolder();

FilePath GetCharactersFolder();

std::optional<FilePath> GetCharacterFolder(StrRef Name);

FilePath GetDefaultCharacterFolder();

FilePath CharacterFilePath(FilePathRef Folder);

bool HasCharacterFile(FilePathRef Folder);

std::vector<Str> FindCharacterNames();

FilePath RigFilePath(FilePathRef Folder, StrRef RigName);

std::optional<FilePath> GetRigFolder(StrRef CharacterName, StrRef RigName);
}
