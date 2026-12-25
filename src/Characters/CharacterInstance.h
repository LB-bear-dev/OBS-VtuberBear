// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#pragma once
#include "CharacterControlCore/CoreTypes.h"
#include "CharacterRig/Attribute.h"
#include "CharacterRig/CharacterFile.h"
#include "CharacterRig/NamedList.h"
#include "Render/WatchedImage.h"

namespace CharacterControlOBS
{
struct StyleImage;

// Pulls from the rig and styles to provide the actual answer to "what are we drawing this frame?".
struct ResolvedLayer
{
	// The name of the layer, should match across all areas we are grabbing from.
	const StrId Name;

	// Which layer is this layer's parent in the hierarchy?
	const std::optional<StrId> Parent;

	// Where this layer is relative to its parent
	std::optional<b2Vec2> Pivot;

	// The thing to display at this layer
	const CharacterControlRender::FileLayer* RenderImage = nullptr;

	bool operator==(const ResolvedLayer&) const = default;
};
using ResolvedLayerList = NamedList<ResolvedLayer>;

// Represents one character
class CharacterInstance
{
public:
	CharacterInstance(const CharacterFile& SourceFile, const FilePathRef SourceFolder);

	// Figures out based on the current attributes what the layers are we need to draw. This can happen
	// off the render thread so we need to synchronize with the render thread.
	void ResolveAsync(const AttributeList& Attributes);

	// Nw that we've resolved the exact images we want to render on each layer, draw them in order.
	void Render(const gs_effect_t* Effect) const;
	
	b2Vec2 GetMaxResolution() const;

private:
	// Does all of the work to produce the list of images in order they need to be drawn in, based on running
	// the rules in the Character file against the current attribute.
	ResolvedLayerList ResolveLayersAsync(const AttributeList& Attributes) const;

	// We want to hand off the state once we build it. Needs to be synchronized since this can happen off the
	// render thread.
	void MoveResolvedLayersAsync(ResolvedLayerList&& NewState);
	
	// Data loaded from disk that dictactes what images should show when that conditions are true. The data in here
	// isn't a lot so we copy it to avoid weirdness in case the character source is being edited at the same time.
	// This means each instance is frozen whenever it was created, so if you want to see changes to the character file
	// you have to remake the instance. Should make it safe to do updates async
	const CharacterFile CharacterSourceFile;
	const FilePath Folder;
	
	// This pulls from a shared library (in case we reuse a character etc.) but should live on the render thread.
	// If we want to do async loading I expect the Image Library would be responsible for loading somewhere else
	// and copying in to avoid synchronization.
	CharacterControlRender::CharacterImageLibrary Images;

	// This should be the up-to-date order list for what we need to draw each frame. Gets rebuilt whenever there are updates.
	ResolvedLayerList ResolvedLayers;
};
}
