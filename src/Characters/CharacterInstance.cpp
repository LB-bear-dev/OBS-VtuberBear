// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#include "PCH.h"
#include "Characters/CharacterInstance.h"

#include <cassert>
#include <ranges>

#include "CharacterRig/CharacterFile.h"

using namespace CharacterControlOBS;

std::optional<CharacterInstance> CharacterInstance::Load(std::shared_ptr<const CharacterFile> SourceFile, FilePath SourceFolder)
{
	if(SourceFile && !SourceFolder.empty())
	{
		return CharacterInstance(std::move(SourceFile), std::move(SourceFolder));
	}

	return {};
}

CharacterInstance::CharacterInstance(std::shared_ptr<const CharacterFile> SourceFile, FilePath SourceFolder)
	: CharacterSourceFile(std::move(SourceFile)), Folder(std::move(SourceFolder))
{
	// We're assuming the only place this can get setup has already validated for null
	assert(CharacterSourceFile != nullptr);
	
	// Add each layer on the rig to the resolved layers list and setup the parent relationships
	for(const RigLayer& Rig : CharacterSourceFile->LocalRig.Layers)
	{
		Layers.Append(ResolvedLayer{.Name = Rig.Name, .Parent = Rig.Parent});
	}
	
	// Preload all of the images we will need from all slot images in all layers for
	// every style.
	for(const StyleGroup& Group : CharacterSourceFile->StyleGroups)
	{
		for(const Style& Style : Group.Styles)
		{
			for(const auto& [LayerName, Layer] : Style.Layers)
			{
				for(const SlotImage& Entry : Layer.Images)
				{
					if(!Entry.Image.File.empty())
					{
						Images.AddImageLibrary(Folder / Entry.Image.File);
					}
				}
			}
		}
	}}

void CharacterInstance::Update(const AttributeMap& Attributes)
{	
	// Clear what was set last update for the image pivot and render image
	for(ResolvedLayer& Layer : Layers)
	{
		Layer.Pivot.reset();
		Layer.Image = nullptr;
		Layer.RenderImage = nullptr;
	}
	
	// Run all the conditions against all the styles and slots in this character independently
	const std::vector<const Style*> ActiveStyles = CharacterSourceFile->EvaluateStyles(Attributes);
	const SlotStateMap ActiveSlots = CharacterSourceFile->LocalRig.EvaluateSlots(Attributes);
	
	// Active styles comes in sorted most important first, so for each active style, 
	// for each layer it owns, fill in which image it should be if it exists
	for(const Style* ActiveStyle : ActiveStyles)
	{
		for(const auto& [ActiveLayerName, ActiveLayer] : ActiveStyle->Layers)
		{
			// The first style that has a layer which results in a usable image takes the layer.
			if(ResolvedLayer* FoundLayer = Layers.Find(ActiveLayerName))
			{
				
				if(FoundLayer->RenderImage == nullptr || !FoundLayer->RenderImage->IsValid())
				{
					FoundLayer->Pivot = ActiveLayer.Pivot;
					FoundLayer->Image = ActiveLayer.FindImage(ActiveSlots);
					if(FoundLayer->Image != nullptr)
					{						
						FoundLayer->RenderImage = Images.FindLayer(Folder / FoundLayer->Image->File, FoundLayer->Image->Layer);
					}
				}
			}
		}
	}
}

void CharacterInstance::Render(const gs_effect_t* Effect) const
{
	const bool Previous = gs_framebuffer_srgb_enabled();
	gs_enable_framebuffer_srgb(true);

	gs_blend_state_push();
	gs_blend_function(GS_BLEND_ONE, GS_BLEND_INVSRCALPHA);

	// Layers are already in Z order
	gs_eparam_t* ImageParam = gs_effect_get_param_by_name(Effect, "image");
	for(const ResolvedLayer& Layer : Layers)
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
}
