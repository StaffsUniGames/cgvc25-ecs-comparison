#include "ResourceManager.h"

std::unordered_map<Weave::Resources::ResourceManager::FactoryKey, std::any, Weave::Utilites::Hash<Weave::Resources::ResourceManager::FactoryKey>> Weave::Resources::ResourceManager::factories;