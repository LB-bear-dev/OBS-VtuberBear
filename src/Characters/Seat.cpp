// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#include "Characters/Seat.h"

#include <obs.h>

using namespace CharacterControlOBS;
void Seat::SetCharacter(CharacterFileRef SourceFile)
{
	auto NewInstance = std::make_unique<CharacterInstance>(SourceFile);
	MaxResolution = NewInstance->GetMaxResolution();
	
	// Make sure the incoming instance matches the current attribute state
	NewInstance->ResolveAsync(Attributes);
	
	// Technically could be rendering right now, probably should handle this better
	obs_enter_graphics();
	RenderThreadInstance = std::move(NewInstance);
	obs_leave_graphics();
}

void Seat::ClearCharacter()
{
	obs_enter_graphics();
	MaxResolution = b2Vec2_zero;
	RenderThreadInstance = nullptr;
	obs_leave_graphics();
}

// ReSharper disable once CppPassValueParameterByConstReference
// Passing by value is intentional as we want the copy
void Seat::SetAttributes(AttributeList NewAttributes)
{
	Attributes = std::move(NewAttributes);
	if(RenderThreadInstance)
	{
		RenderThreadInstance->ResolveAsync(Attributes);
	}
}

void Seat::Render(const gs_effect_t* Effect, const b2Vec2& FrameResolution) const
{
	if(RenderThreadInstance && (MaxResolution.x > 0 && MaxResolution.y > 0))
	{
		gs_matrix_push();
		
		// Figure out how much to scale to fit inside the dimensions
		auto ScaledDimensions = b2Vec2{FrameResolution.x / MaxResolution.x, FrameResolution.y / MaxResolution.y};
		if(ScaleToFrame != ScaleToFramePolicy::FitToFrame)
		{
			if(ScaleToFrame == ScaleToFramePolicy::FitKeepAspectRatio)
			{
				// Default behavior: keep aspect ratio and fit the largest dimension inside the frame.
				ScaledDimensions.x = ScaledDimensions.y = std::min(ScaledDimensions.x, ScaledDimensions.y);
			}
			else
			{
				// Alternate: Keep aspect ratio and fit the largest dimension inside the frame. This may make the
				// frame skip a bit
				ScaledDimensions.x = ScaledDimensions.y = std::max(ScaledDimensions.x, ScaledDimensions.y);
			}
			
			auto OffsetFromMin = b2Vec2 {MaxResolution.x * ScaledDimensions.x, MaxResolution.y * ScaledDimensions.y};
		
			// Translate to the bottom left corner
			gs_matrix_translate3f((FrameResolution.x - OffsetFromMin.x) / 2, (FrameResolution.y - OffsetFromMin.y) / 2, 0.0f);
		}
		
		gs_matrix_scale3f(ScaledDimensions.x, ScaledDimensions.y, 1.0f);
		
		RenderThreadInstance->Render(Effect);

		gs_matrix_pop();
	}
}
