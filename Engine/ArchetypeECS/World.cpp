#pragma once
#include "World.h"

Weave::ECS::EntityID Weave::ECS::ArchetypeWorld::CreateEntity()
{
	if (!availableEntityIDs.empty())
		return availableEntityIDs.extract(availableEntityIDs.begin()).value();

	return nextEntityID++;
}

void Weave::ECS::ArchetypeWorld::DeleteEntity(EntityID entity)
{
	if (!IsEntityRegistered(entity))
		throw std::logic_error("Entity is not registered.");

	for (auto& pair : archetypes)
	{
		pair.second.get()->RemoveEntity(entity);
	}

	availableEntityIDs.insert(entity);
}

bool Weave::ECS::ArchetypeWorld::IsEntityRegistered(Weave::ECS::EntityID entity)
{
	if (entity > nextEntityID) return false;
	if (availableEntityIDs.find(entity) != availableEntityIDs.end()) return false;

	return true;
}