// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#pragma once

#include <memory>
#include <mutex>
#include <unordered_map>
#include "Characters/CharacterInstance.h"

namespace CharacterControlOBS
{
std::optional<std::filesystem::path> GetGlobalSettingsPath();

class ActiveCharacters
{
public:
	static ActiveCharacters& Get();

	void MakeActiveCharacter(const std::string& Name, CharacterInstance&& NewCharacter);

	std::shared_ptr<CharacterInstance> RemoveActiveCharacter(const std::string& Name);

	std::shared_ptr<CharacterInstance> GetActiveCharacter(const std::string& Name);

private:
	static ActiveCharacters Singleton;

	std::mutex CharactersMutex;
	std::unordered_map<std::string, std::shared_ptr<CharacterInstance>> Characters;
};
}
