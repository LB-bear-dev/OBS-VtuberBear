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
// Simple vector of items that are assumed to contain a Str called "Name". Can use like a const
// vector or lookup by name like a map. For smallish lists performance shouldn't matter
template<typename T>
class NamedList
{
public:
	// Get const access to all the vector stuff
	const std::vector<T>& operator()() const
	{
		return Items;
	}
	
	T& operator[](int Index) { return Items[Index];	}
	
	// Pattern for allowing iterators to work on these, like for(auto item : items)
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
	
private:
	const T* FindInternal(StrIdRef Name) const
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
	
public:

	// Name based lookup
	const T* Find(StrIdRef Name) const
	{
		return FindInternal(Name);
	}
	
	// Name based lookup
	T* Find(StrIdRef Name)
	{
		return const_cast<T*>(FindInternal(Name));
	}

	// Get the index specifically
	int IndexOf(StrIdRef Name) const
	{
		const T* FoundItem = Find(Name);
		return FoundItem ? static_cast<int>(std::distance(Items.data(), FoundItem)) : -1;
	}

	// Inserts an item at this point in the list. Also makes sure the item has a name that is unique
	int Add(int Index, StrIdRef Prefix)
	{
		// sanitize
		Index = std::clamp(Index, 0, static_cast<int>(Items.size()));

		T NewItem;
		NewItem.Name = FindUnusedName(Prefix);
		Items.insert(Items.begin() + Index, std::move(NewItem));

		return Index;
	}

	// Puts the item at the end of the vector, if the item has a unique name
	bool EmplaceAppend(T&& Item)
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
	
	// Name based 
	bool RemoveAt(StrIdRef Name)
	{
		const int Index = IndexOf(Name);
		return RemoveAt(Index);
	}

	// Allows changing a name in the list, as long as it is unique
	bool Rename(StrIdRef OldName, StrIdRef NewName)
	{
		// Trivial case, just exit if we are renaming to the same thing we already are
		if(OldName == NewName)
		{
			return true;
		}
		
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
	
	bool IndexInBounds(int Index) const
	{
		return Index >= 0 && static_cast<size_t>(Index) < std::size(Items);
	}

	bool operator==(const NamedList&) const = default;

private:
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

// Idea is this lets you have a fixed list that doesn't change, but the items themselves are still mutable
template<typename T>
class NamedListView : public NamedList<T>
{
	int Add(int Index, StrIdRef Prefix) = delete;
	bool EmplaceAppend(T&& Item) = delete;
	bool RemoveAt(int Index) = delete;
	bool RemoveAt(StrIdRef Name) = delete;
	bool Rename(StrIdRef OldName, StrIdRef NewName) = delete;
	bool Move(int Index, int NewIndex) = delete;
};
}

template<typename T>
struct glz::meta<CharacterControlOBS::NamedList<T>>
{
	static constexpr auto value = &CharacterControlOBS::NamedList<T>::Items;
};
