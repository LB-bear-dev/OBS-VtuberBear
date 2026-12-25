// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#pragma once
#include <map>
#include <memory>
#include <vector>
#include <glaze/forward.hpp>
#include <glaze/core/common.hpp>

#include "CharacterControlCore/CoreTypes.h"
#include "CharacterRig/Attribute.h"
#include "CharacterRig/NamedList.h"
#include "CharacterRig/Rig.h"
#include "CharacterRig/Style.h"

namespace CharacterControlOBS
{
using CharacterNameAliases = std::map<StrId, std::vector<StrId>>;

// Characters can incorporate pre-baked rigs that add rig functionality. These are loaded
// read-only on the character
struct RigRef
{
	Str Name;

	std::shared_ptr<const Rig> LoadedRig;

	// Loads a referenced rig from its own file
	bool Load(StrRef CharacterName);

	bool operator==(const RigRef& Other) const
	{
		return Name == Other.Name;
	}
};
using RigRefList = NamedList<RigRef>;

struct CharacterFile
{
	// Holds any rig changes that are specific to this character and not shared.
	Rig LocalRig;

	// The files that compose the available layers and slots, and the conditions that choose which slots are
	// active based on attributes. Rigs are allowed to be composed out of multiple files, so you could make rigs
	// for particular features and compose them together to get the final set of functionality
	RigRefList Rigs;

	// A list of alternative names for the character. Think like Twitch name, Discord ID etc, whatever another
	// attribute provider might need to like attributes it wants to set to a particular character.
	CharacterNameAliases Aliases;

	// Mapping of this specific character's images to the rig. Sparse and partial implementations are accepted,
	// in the way that multiple styles can be active at once, so a layer's slot will look through any active style
	// to apply an image. If a layer ends up with a slot no active style fills, the layer will have no image.
	// Styles are grouped into priority groups. For each layer, the highest priority style wins. If there is a tie,
	// the most recently activated style wins.
	StyleGroupList StyleGroups;
	
	// Where did this file come from? Lots of things want to know where this folder is and the plugin creates
	// a relative folder structure for each character to store its assets, so knowing this turns out to be pretty
	// useful
	FilePath CharacterFolder;
	
	// Loading, saving
	static CharacterFile Load(StrRef Name);
	static CharacterFile New(StrRef Name);
	bool Save() const;

	// Loads every character into the loaded characters array
	static void LoadAll();
	
	// Gets a style by name
	Style* GetStyle(StrRef StyleName);
	
	// Gets a layer from any associated rig (the local rig, or any loaded rig reference) that has this name
	const RigLayer* GetRigLayer(StrRef LayerName) const;

	// Evaluate each logic statement that activates each style, and return a priority ordered
	// list of styles who meet all of their conditions
	std::vector<const Style*> EvaluateStyles(const AttributeList& Attributes) const;

	bool operator==(const CharacterFile&) const = default;
};
using CharacterFileRef = const CharacterFile&;

std::shared_ptr<const CharacterFile> FindCharacterByName(StrRef Name);

std::shared_ptr<const CharacterFile> FindCharacterByAlias(StrIdRef Service, StrIdRef Id);
}

template<>
struct glz::meta<CharacterControlOBS::RigRef>
{
	static constexpr auto value = &CharacterControlOBS::RigRef::Name;
};
template<>
struct glz::meta<CharacterControlOBS::CharacterFile>
{
	using T = CharacterControlOBS::CharacterFile;
	static constexpr auto value = object(
		"LocalRig", &T::LocalRig, "Rigs", &T::Rigs,
		"Aliases", &T::Aliases, "StyleGroups", &T::StyleGroups);
};