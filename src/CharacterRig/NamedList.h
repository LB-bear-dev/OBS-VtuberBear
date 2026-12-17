// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#pragma once
#include <algorithm>
#include <string>
#include <vector>
#include <glaze/forward.hpp>
#include <util/base.h>
#include "CharacterControlCore/CoreTypes.h"
#include "CharacterControlCore/Messaging.h"

namespace CharacterControlOBS
{
template<typename T>
class NamedList
{
public:
	const std::vector<T>& operator()() const
	{
		return Items;
	}

	auto begin()
	{
		return Items.begin();
	}

	auto end()
	{
		return Items.end();
	}

	auto begin() const
	{
		return Items.begin();
	}

	auto end() const
	{
		return Items.end();
	}

	T* Find(StrIdRef Name)
	{
		const auto FoundItem = std::ranges::find_if(Items.begin(), Items.end(),
			[&Name](const T& Item)
			{
				return Item.Name == Name;
			});

		if(FoundItem != Items.end())
		{
			return &*FoundItem;
		}

		return nullptr;
	}

	const T* Find(StrIdRef Name) const
	{
		const auto FoundItem = std::ranges::find_if(Items.begin(), Items.end(),
			[&Name](const T& Item)
			{
				return Item.Name == Name;
			});

		if(FoundItem != Items.end())
		{
			return &*FoundItem;
		}

		return nullptr;
	}

	// Get the index specifically
	int IndexOf(StrIdRef Name) const
	{
		const T* FoundItem = Find(Name);
		return FoundItem ? static_cast<int>(std::distance(Items.data(), FoundItem)) : -1;
	}

	// Inserts an item at this point in the list
	int Add(int Index, StrIdRef Prefix)
	{
		// sanitize
		Index = std::clamp(Index, 0, static_cast<int>(Items.size()));

		T NewItem;
		NewItem.Name = FindUnusedName(Prefix);
		Items.insert(Items.begin() + Index, std::move(NewItem));

		return Index;
	}

	bool Append(T Item)
	{
		if(Find(Item.Name))
		{
			ERROR_("Name %s already exists, cannot add", Item.Name.c_str());
			return false;
		}

		Items.emplace_back(std::move(Item));
		return true;
	}

	// Removes the item at the specified index
	bool RemoveAt(int Index)
	{
		if(!IndexInBounds(Index))
		{
			ERROR_("Index %d out of bounds, cannot remove", Index);
			return false;
		}

		Items.erase(Items.begin() + Index);
		return true;
	}
	
	bool RemoveAt(StrIdRef Name)
	{
		int Index = IndexOf(Name);
		if(!IndexInBounds(Index))
		{
			ERROR_("Index %d out of bounds, cannot remove", Index);
			return false;
		}

		Items.erase(Items.begin() + Index);
		return true;
	}

	bool Rename(StrIdRef OldName, StrIdRef NewName)
	{
		T* RenamedItem = Find(OldName);
		if(!RenamedItem)
		{
			ERROR_("Name %s does not exist, cannot rename", OldName.c_str());
			return false;
		}

		if(NewName.empty())
		{
			ERROR_("Name %s is empty, cannot rename", OldName.c_str());
			return false;
		}

		if(Find(NewName))
		{
			ERROR_("Name %s already exists, cannot rename", NewName.c_str());
			return false;
		}

		RenamedItem->Name = NewName;
		return true;
	}

	// Moves an item at index X to index Y.
	bool Move(int Index, int NewIndex)
	{
		if(!IndexInBounds(Index) || !IndexInBounds(NewIndex))
		{
			return false;
		}

		T Item = std::move(Items[Index]);
		Items.erase(Items.begin() + Index);
		Items.insert(Items.begin() + NewIndex, std::move(Item));
		return true;
	}

	bool operator==(const NamedList&) const = default;

private:
	bool IndexInBounds(int Index) const
	{
		return Index >= 0 && static_cast<size_t>(Index) < std::size(Items);
	}

	// Look for the first name like "Prefix X" where X is a number we don't have yet
	StrId FindUnusedName(StrIdRef Prefix) const
	{
		int NameIndex = 1;
		StrId Name = Prefix + u8" 1";

		for(size_t ItemIndex = 0; ItemIndex < Items.size(); ++ItemIndex)
		{
			if(Items[ItemIndex].Name == Name)
			{
				++NameIndex;
				Name = Prefix + u8" " + ToStr(std::to_string(NameIndex));
				// going to increment back to 0 immediately
				ItemIndex = -1;
			}
		}

		return Name;
	}

	std::vector<T> Items;

	friend struct glz::meta<NamedList>;
};
}

template<typename T>
struct glz::meta<CharacterControlOBS::NamedList<T>>
{
	static constexpr auto value = &CharacterControlOBS::NamedList<T>::Items;
};
