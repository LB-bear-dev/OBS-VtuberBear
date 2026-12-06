// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#pragma once
#include <filesystem>
#include <string>
#include <string_view>

using Str = std::u8string;
using StrRef = const Str&;
using StrId = std::u8string;
using StrIdRef = const StrId&;
using FilePath = std::filesystem::path;
using FilePathRef = const FilePath&;

inline Str ToStr(std::string_view Text)
{
	return Str(Text.begin(), Text.end());
}

inline std::string ToStdString(StrRef Text)
{
	return std::string(Text.begin(), Text.end());
}
