// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#pragma once
#include <memory>

#include "CharacterControlCore/CoreTypes.h"
#include "CharacterRig/Attribute.h"
#include "CharacterRig/CharacterFile.h"
#include "Characters/CharacterInstance.h"

namespace CharacterControlOBS
{
enum class ScaleToFramePolicy
{
	FitKeepAspectRatio,
	FitKeepAspectRatioBig,
	FitToFrame
};

class Seat
{
public:	
	// Puts a character into this seat
	void SetCharacter(CharacterFileRef SourceFile, FilePathRef SourceFolder);
	
	// Removes a character from the seat
	void ClearCharacter();
	
	// Draws the current character, and applies any seat specific modifiers to it.
	void Render(const gs_effect_t* Effect, const b2Vec2& FrameResolution) const;

private:
	// Keeps a copy of this seat's attributes as sources update them.
	AttributeListView Attributes;
	
	// Who's sitting in this seat. Lives on the render thread so access to it that isn't rendering
	// needs to be guarded by locks
	std::unique_ptr<CharacterInstance> InstanceRenderThread;
	
	// Should be the biggest this image can get
	b2Vec2 MaxResolution {};	
	
	ScaleToFramePolicy ScaleToFrame = ScaleToFramePolicy::FitKeepAspectRatio;
};
}
