// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#pragma once
#include <map>
#include <optional>
#include <vector>

#include "Condition.h"
#include "NamedList.h"
#include "Rig.h"
#include "CharacterControlCore/CoreTypes.h"
#include "box2d/math_functions.h"

namespace CharacterControlOBS
{
inline constexpr char8_t DefaultStyleName[] = u8"Default";
inline constexpr char8_t DefaultGroupStyleName[] = u8"DefaultGroup";

// Represents one discrete image. Could be a single file like a png, or a layer out of a PSD file.
struct StyleImage
{	
	// Path to the image
	Str File;

	// If this is a PSD, which layer to use
	std::optional<StrId> Layer;

	bool operator==(const StyleImage&) const = default;
};

struct SlotImage
{
	SlotStateMap States;
	StyleImage Image;

	bool operator==(const SlotImage&) const = default;
};
using SlotImageList = std::vector<SlotImage>;

// Contains an image for any slots that would change the look of the layer
// For instance you might have a "body" layer which would respond to "speaking" and "not speaking"
// You could also have a "hat" layer which just has one image, for the hat. Swapping hats means swapping styles
// but every hat may never change due to slots changing. Pivots and offsets let you put a hat in the same spot on the character
// and sync it if that spot moves on the character as it animates
struct StyleLayer
{	
	// If it exists, where the placement point is relative to the image.
	std::optional<b2Vec2> Pivot;

	// A mapping of all the images to each possible slot that could fill it. So this could be like "speaking" and "not speaking"
	SlotImageList Images;
	
	std::vector<StrId> Slots;

	// For a style, bind a slot to a particular layer. The expected images are all combinations of values for each slot
	bool AddSlot(StrIdRef SlotName);

	// Remove a slot from a layer. This means images do not need to be bound to the permutations of that slot value combo
	bool RemoveSlot(StrIdRef SlotName);

	// For a layer in a style, we've decided which slots apply. One image corresponds to each permutation of the states in each slot the layer adds.
	void SetImage(const SlotStateMap& States, StyleImage Image);

	// Gets the image that corresponds to the slot choice
	const StyleImage* FindImage(const SlotStateMap& ActiveStates) const;

	bool operator==(const StyleLayer&) const = default;
};
using StyleLayerMap = std::map<StrId, StyleLayer>;

// A style is one "look" for a character, and it is made of a sparse set of layers. They override layers
// and map specific images to slots. Slots are basically events that happen while animations are playing,
// styles swap out how the character looks, and they need to have images to respond to each slot that the character should look different for.
struct Style
{
	// The name of this look, used in display info
	StrId Name;

	// Which layers this style covers
	StyleLayerMap Layers;

	// Based on the available attributes for this character, should this style be activated?
	// Every style that matches its conditions will be activated
	Condition When;

	StyleLayer* GetLayer(StrIdRef LayerName);

	// Add a layer override for a style. This is the layer list for a particular style which needs to match with layers on the rig
	bool AddLayer(StrIdRef LayerName);

	// Remove a layer override for a style. This is the layer list for a particular style which needs to match with layers on the rig
	bool RemoveLayer(StrIdRef LayerName);

	bool operator==(const Style&) const = default;
};
using StyleList = NamedList<Style>;

// Holds a list of styles that are all equal for priority. Styles in this group will replace each other on a first
// come first serve basis, groups act as a bulk priority list in case you want some styles to supercede other styles
struct StyleGroup
{
	// The group's name
	StrId Name;
	
	// The styles in the groups
	StyleList Styles;
	
	bool operator==(const StyleGroup&) const = default;
};
using StyleGroupList = NamedList<StyleGroup>;
}
