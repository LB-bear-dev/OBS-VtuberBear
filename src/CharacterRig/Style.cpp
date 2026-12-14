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

void StyleLayer::SetImage(const SlotStateMap& States, StyleImage Image)
{
	for(SlotImage& Existing : Images)
	{
		if(Existing.States == States)
		{
			Existing.Image = std::move(Image);
			return;
		}
	}

	Images.emplace_back(States, std::move(Image));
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
