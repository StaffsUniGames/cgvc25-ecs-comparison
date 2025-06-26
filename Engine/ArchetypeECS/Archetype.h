#pragma once
#include <unordered_map>
#include <vector>
#include <memory>
#include <typeindex>
#include <cassert>
#include <stdexcept>
#include <set>
#include <iostream>

namespace Weave
{
	namespace ECS
	{
		using EntityID = std::size_t;

		template <typename T, typename... Ts>
		concept IsContainedIn = (std::same_as<T, Ts> || ...);

		template <typename... QueryComponents, typename... Components>
		concept ValidQuery = (IsContainedIn<QueryComponents, Components...> && ...);

		template <typename... Components>
		class ArchetypeView
		{
		private:
			std::vector<EntityID>* entities; 
			std::tuple<std::vector<Components>*...> componentVectors;

		public:
			ArchetypeView(std::vector<EntityID>& entities, std::vector<Components>&... components)
				: entities(&entities), componentVectors(&components...) {}

			class Iterator
			{
			private:
				size_t index;
				std::vector<EntityID>* entities;
				std::tuple<std::vector<Components>*...> componentVectors;

			public:
				Iterator(size_t idx, std::vector<EntityID>* entities, std::tuple<std::vector<Components>*...> components)
					: index(idx), entities(entities), componentVectors(components) {}

				Iterator(const Iterator&) = default;
				Iterator& operator=(const Iterator&) = default;

				Iterator(Iterator&&) = default;
				Iterator& operator=(Iterator&&) = default;

				bool operator==(const Iterator& other) const
				{
					return index == other.index && entities == other.entities;
				}

				Iterator& operator++()
				{
					++index;
					return *this;
				}

				bool operator!=(const Iterator& other) const
				{
					return index != other.index;
				}

				auto operator*()
				{
					return std::tuple<EntityID, Components&...>(
						(*entities)[index],
						(*std::get<std::vector<Components>*>(componentVectors))[index]...);
				}
			};

			Iterator begin() { return Iterator(0, entities, componentVectors); }
			Iterator end() { return Iterator(entities->size(), entities, componentVectors); }
		};

        struct ComponentStore
        {
            void* data;
            std::size_t componentSize;
        };

        struct ComponentData
        {
            std::type_index index;
            std::size_t size;

            bool operator<(const ComponentData& other) const 
            {
                if (index != other.index) 
                {
                    return index < other.index;
                }

                return size < other.size;
            }
        };

        class Archetype {
        private:
            std::vector<EntityID> entities;
            std::unordered_map<std::type_index, ComponentStore> components;
            std::set<std::type_index> validTypes;

        public:
            explicit Archetype(const std::set<ComponentData> types)
            {
                for (const auto& type : types)
                {
                    components[type.index] = { new std::vector<std::byte>(type.size), type.size };
                    validTypes.insert(type.index);
                }
            }

            ~Archetype() {
                for (auto& [type, store] : components) 
                {
                    delete static_cast<std::vector<std::byte>*>(store.data);
                }
            }

            std::set<std::type_index> GetComponentTypes() 
            {
                return validTypes;
            }

            std::set<ComponentData> GetComponentData()
            {
                std::set<ComponentData> data;

                for (std::type_index type : validTypes)
                {
                    data.insert({ type, components[type].componentSize });
                }

                return data;
            }

            template <typename... Components>
            void AddEntity(EntityID entity, Components... componentData) 
            {
                entities.push_back(entity);

                for (std::pair<const std::type_index, ComponentStore> componentPair : components)
                {
                    std::vector<std::byte>* componentVector = static_cast<std::vector<std::byte>*>(componentPair.second.data);
                    componentVector->resize(entities.size() * componentPair.second.componentSize);
                }

                (GetComponentVector<Components>().push_back(std::move(componentData)), ...);
            }

            void RemoveEntity(EntityID entity)
            {
                auto it = std::find(entities.begin(), entities.end(), entity);
                if (it != entities.end()) {
                    size_t index = std::distance(entities.begin(), it);
                    RemoveEntityAt(index);
                }
            }

            template <typename... Components>
            std::tuple<Components&...> GetComponents(EntityID entity) 
            {
                size_t index = GetEntityIndex(entity);
                return std::tie(GetComponentVector<Components>()[index]...);
            }

            std::vector<void*> GetComponents(EntityID entity) 
            {
                size_t index = GetEntityIndex(entity) + 1;

                std::vector<void*> componentPtrs;

                for (const auto& type : validTypes) 
                {
                    ComponentStore componentStore = components[type];
                    componentPtrs.push_back(static_cast<std::vector<std::byte>*>(componentStore.data)->data() + componentStore.componentSize * index);
                }

                return componentPtrs;
            }

            std::vector<EntityID>& GetEntityVector()
            {
                return entities;
            }

            template <typename Component>
            std::vector<Component>& GetComponentVector() 
            {
                std::type_index type = typeid(Component);
                if (validTypes.find(type) == validTypes.end()) 
                {
                    throw std::runtime_error("Invalid component type for this archetype");
                }

                if (components[type].data == nullptr)
                {
                    components[type].data = new std::vector<Component>();
                    components[type].componentSize = sizeof(Component);
                }

                return *static_cast<std::vector<Component>*>(components[type].data);
            }

            ComponentStore& GetComponentStore(std::type_index type, size_t size) 
            {
                if (validTypes.find(type) == validTypes.end()) 
                {
                    throw std::runtime_error("Invalid component type for this archetype");
                }

                if (components[type].data == nullptr) 
                {
                    components[type].data = new std::vector<std::byte>();
                    components[type].componentSize = size;
                    static_cast<std::vector<std::byte>*>(components[type].data)->resize(size * entities.capacity());
                }

                return components[type];
            }

        private:

            size_t GetEntityIndex(EntityID entity) {
                auto it = std::find(entities.begin(), entities.end(), entity);

                if (it == entities.end()) 
                {
                    throw std::runtime_error("Entity not found in archetype");
                }

                return std::distance(entities.begin(), it);
            }

            void RemoveEntityAt(size_t index) {
                size_t last = entities.size() - 1;
                if (index != last) 
                {
                    entities[index] = entities[last];

                    for (auto& [type, store] : components) 
                    {
                        auto& componentVec = *static_cast<std::vector<std::byte>*>(store.data);
                        std::memcpy(&componentVec[index], &componentVec[last], store.componentSize);
                    }
                }

                entities.pop_back();
                for (auto& [type, store] : components) {
                    static_cast<std::vector<std::byte>*>(store.data)->pop_back();
                }
            }
        };

	}
}