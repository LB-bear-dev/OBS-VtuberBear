// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#include "PCH.h"
#include "Characters/CharacterInstance.h"

#include <cassert>
#include <obs.h>
#include <ranges>

#include "CharacterRig/CharacterFile.h"

using namespace CharacterControlOBS;

CharacterInstance::CharacterInstance(const CharacterFile& SourceFile) : CharacterSourceFile(SourceFile)
{	
	// Preload all of the images we will need from all slot images in all layers for
	// every style.
	for(const StyleGroup& Group : CharacterSourceFile.StyleGroups)
	{
		for(const Style& Style : Group.Styles)
		{
			for(const auto& [LayerName, Layer] : Style.Layers)
			{
				for(const SlotImage& Entry : Layer.Images)
				{
					if(!Entry.Image.File.empty())
					{
						Images.AddImageLibrary(CharacterSourceFile.CharacterFolder / Entry.Image.File);
					}
				}
			}
		}
	}
}

void CharacterInstance::MoveResolvedLayersAsync(ResolvedLayerList&& NewState)
{
	// This is a render thread resource, so we need to coordinate
	obs_enter_graphics();
	ResolvedLayers = std::move(NewState);
	obs_leave_graphics();
}

void CharacterInstance::ResolveAsync(const AttributeList& Attributes)
{
	MoveResolvedLayersAsync(ResolveLayersAsync(Attributes));
}

void CharacterInstance::Render(const gs_effect_t* Effect) const
{
	constexpr float DebugMarkerColor[] {0.0f, 0.5f, 0.5f, 1.0f};
	gs_debug_marker_begin_format(DebugMarkerColor, "Character %s", CharacterSourceFile.CharacterFolder.filename().u8string().c_str());
	
	const bool Previous = gs_framebuffer_srgb_enabled();
	gs_enable_framebuffer_srgb(true);

	gs_blend_state_push();
	gs_blend_function(GS_BLEND_ONE, GS_BLEND_INVSRCALPHA);

	// Layers are already in Z order
	gs_eparam_t* ImageParam = gs_effect_get_param_by_name(Effect, "image");
	for(const ResolvedLayer& Layer : ResolvedLayers)
	{
		if(Layer.RenderImage && Layer.RenderImage->IsValid())
		{
			const gs_image_file_ex& RenderImage = *Layer.RenderImage->Image;
			gs_matrix_push();
			gs_matrix_translate3f(Layer.RenderImage->Offset.x, Layer.RenderImage->Offset.y, 0);
			gs_effect_set_texture_srgb(ImageParam, RenderImage.texture);
			gs_draw_sprite(RenderImage.texture, 0, RenderImage.cx, RenderImage.cy);
			gs_matrix_pop();
		}
	}

	gs_blend_state_pop();
	gs_enable_framebuffer_srgb(Previous);

	gs_debug_marker_end();
}

b2Vec2 CharacterInstance::GetMaxResolution() const
{
	return Images.GetMaxResolution();
}

ResolvedLayerList CharacterInstance::ResolveLayersAsync(const AttributeList& Attributes) const
{
	ResolvedLayerList NewResolvedLayers;

	// Add each layer on the rig to the resolved layers list and setup the parent relationships
	for(const RigLayer& Layer : CharacterSourceFile.LocalRig.Layers)
	{
		NewResolvedLayers.EmplaceAppend(ResolvedLayer{.Name = Layer.Name, .Parent = Layer.Parent});
	}

	// Run all the conditions against all the styles and slots in this character independently
	const std::vector<const Style*> ActiveStyles = CharacterSourceFile.EvaluateStyles(Attributes);
	const SlotStateMap ActiveSlots = CharacterSourceFile.LocalRig.EvaluateSlots(Attributes);

	// Active styles comes in sorted most important first, so for each active style, 
	// for each layer it owns, fill in which image it should be if it exists
	for(const Style* ActiveStyle : ActiveStyles)
	{
		for(const auto& [ActiveLayerName, ActiveLayer] : ActiveStyle->Layers)
		{
			// The first style that has a layer which results in a usable image takes the layer.
			if(ResolvedLayer* FoundLayer = NewResolvedLayers.Find(ActiveLayerName))
			{
				if(FoundLayer->RenderImage == nullptr || !FoundLayer->RenderImage->IsValid())
				{
					FoundLayer->Pivot = ActiveLayer.Pivot;
					if(const StyleImage* Image = ActiveLayer.FindImage(ActiveSlots))
					{
						FoundLayer->RenderImage = Images.FindLayer(CharacterSourceFile.CharacterFolder / Image->File, Image->Layer);
					}
				}
			}
		}
	}

	return NewResolvedLayers;
}
