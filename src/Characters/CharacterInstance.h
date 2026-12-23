// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#pragma once
#include <memory>
#include <optional>
#include "CharacterRig/Attribute.h"
#include "CharacterRig/NamedList.h"
#include "CharacterRig/Style.h"
#include "Render/WatchedImage.h"
#include "box2d/math_functions.h"

namespace CharacterControlOBS
{
struct CharacterFile;

// Pulls from the rig and styles to provide the actual answer to "what are we drawing this frame?".
struct ResolvedLayer
{
	// The name of the layer, should match across all areas we are grabbing from.
	const StrId Name;

	// Which layer is this layer's parent in the hierarchy?
	const std::optional<StrId> Parent;

	// Where this layer is relative to its parent
	std::optional<b2Vec2> Pivot;

	// The current image to display
	const StyleImage* Image = nullptr;

	const CharacterControlRender::FileLayer* RenderImage = nullptr;

	bool operator==(const ResolvedLayer&) const = default;
};
using ResolvedLayerList = NamedList<ResolvedLayer>;

// Represents one character
class CharacterInstance
{
public:
	// Init the character from a loaded file. Guarantees that if you have a CharacterInstance it's holding a pointer to a character file
	static std::optional<CharacterInstance> Load(std::shared_ptr<const CharacterFile> SourceFile, FilePath SourceFolder);
	
	// Run all the logic for styles and slots against the attributes we have, and prepare everything for render
	void Update(const AttributeMap& Attributes);

	// Do the actual render, now that we've resolved the exact images we want to render on each layer, and the order
	// we want to render in
	void Render(const gs_effect_t* Effect) const;

private:
	CharacterInstance(std::shared_ptr<const CharacterFile> SourceFile, FilePath SourceFolder);

	std::shared_ptr<const CharacterFile> CharacterSourceFile;

	FilePath Folder;

	CharacterControlRender::CharacterImageLibrary Images;

	ResolvedLayerList Layers;
};
}
