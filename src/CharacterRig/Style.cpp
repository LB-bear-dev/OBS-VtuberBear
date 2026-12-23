// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#include "CharacterRig/Style.h"
#include <algorithm>
#include <util/base.h>
#include "CharacterControlCore/Messaging.h"

using namespace CharacterControlOBS;

bool StyleLayer::AddSlot(StrIdRef SlotName)
{
	if(std::ranges::find(Slots, SlotName) != Slots.end())
	{
		WARN_("Layer already has slot %s, not adding slot again", SlotName.c_str());
		return false;
	}

	Slots.push_back(SlotName);
	return true;
}

bool StyleLayer::RemoveSlot(StrIdRef SlotName)
{
	if(std::erase(Slots, SlotName) == 0)
	{
		ERROR_("Layer has no slot %s to remove", SlotName.c_str());
		return false;
	}

	return true;
}

void StyleLayer::SetImage(const SlotStateMap& States, StyleImage InImage)
{
	for(SlotImage& Image : Images)
	{
		if(Image.States == States)
		{
			Image.Image = std::move(InImage);
			return;
		}
	}

	// Insert above default, so the default slot stays at the bottom.
	const auto Position = States.empty() ? Images.end() : Images.begin();
	Images.insert(Position, SlotImage{States, std::move(InImage)});
}

const StyleImage* StyleLayer::FindImage(const SlotStateMap& ActiveStates) const
{
	for(const SlotImage& Image : Images)
	{
		bool IsSlotStateMatch = true;
		for(auto& ImageExpectedState : Image.States)
		{
			// Check this image's intended slots against our layer's active slot list.
			// This could be and old Image that shouldn't be used. eg. We turn off "speaking"
			// for this layer but there's still an image that references the speaking state in here
			// That's an automatic disqualification.
			if(!std::ranges::contains(Slots, ImageExpectedState.first))
			{
				IsSlotStateMatch = false;
				break;
			}			
			
			auto FoundSlot = ActiveStates.find(ImageExpectedState.first);
			if(FoundSlot != ActiveStates.end())
			{
				if(ImageExpectedState.second != FoundSlot->second)
				{
					IsSlotStateMatch = false;
					break;
				}
			}
			else
			{
				IsSlotStateMatch = false;
				break;
			}
		}
		
		if(IsSlotStateMatch)
		{
			return &Image.Image;
		}
	}
	
	return nullptr;
}

StyleLayer* Style::GetLayer(StrIdRef LayerName)
{
	const auto FoundLayer = Layers.find(LayerName);
	return FoundLayer != Layers.end() ? &FoundLayer->second : nullptr;
}

bool Style::AddLayer(StrIdRef LayerName)
{
	if(!Layers.try_emplace(LayerName).second)
	{
		WARN_("Style %s already has layer %s, not adding layer again", Name.c_str(), LayerName.c_str());
		return false;
	}

	return true;
}

bool Style::RemoveLayer(StrIdRef LayerName)
{
	if(Layers.erase(LayerName) == 0)
	{
		ERROR_("Style %s has no layer %s to remove", Name.c_str(), LayerName.c_str());
		return false;
	}

	return true;
}
