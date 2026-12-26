// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#pragma once
#include <memory>
#include <unordered_map>
#include <variant>

#include "NamedList.h"
#include "CharacterControlCore/CoreTypes.h"

namespace CharacterControlOBS
{
// Attributes are meant to be set from some sort of provider, usually a component. They control state or preferences that the rig
// can look at to decide its visual state.
class Attribute
{
public:
	StrId Name;
	
	// Holds some value that takes up 8 bits
	using Value = std::variant<bool, double, Str>;

	explicit Attribute(Value Default = false);

	// Maps this attribute's type with its string name
	const char* GetTypeName() const;

	// Gets the value, but does not resolve the type
	const Value& Get() const;

	// Gets the value when you do know the type
	template<typename T>
	const T* Get() const
	{
		return std::get_if<T>(&Current);
	}

	// Sets the value
	bool Set(const Value& NewValue);
	
	// Set which allows you to change the type. Generally speaking I'm marking as 
	// "unsafe" because it's really only for editor code. At runtime providers shouldn't
	// call this as the compare functions assume a type.
	void SetUnsafe(const Value& NewValue);

	// Maps the actual type with its string name
	static const char* GetTypeName(const Value& Val);

private:
	Value Current;
};

using AttributeList = NamedList<Attribute>;
using AttributeListView = NamedListView<Attribute>;
}
