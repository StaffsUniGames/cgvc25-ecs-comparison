#include <tuple>
#include <unordered_map>
#include <any>
#include <memory>
#include <stdexcept>
#include <typeindex>
#include <iostream>
#include "Hashing.h"

namespace Weave
{
    namespace Resources
    {
        template<typename ResourceType, typename... Args>
        class ResourceFactory
        {
            /*
                This abstract class is used to create and manage resources. It can be inherited from to create concrete classes that deal with each resource type that may 
                need to be created. Resources are stored and shared when the same thing is requested from different places, and when no references a given resource outside
                of this class are kept, they are automatically removed from memory.
            */

        private:
            std::unordered_map<std::tuple<Args...>, std::weak_ptr<ResourceType>, Utilites::Hash<std::tuple<Args...>>> resources;

            virtual ResourceType CreateResource(Args... args) = 0;

        public:
            const std::shared_ptr<ResourceType> RequestResource(Args... args)
            {
                // This function uses the arguments entered to check if the factory has already made a resource the same, returning the already created resource if possible, 
                // and creating a new resource if not.

                std::tuple<Args...> inputs = std::make_tuple(args...);

                decltype(resources.begin()) foundResource = resources.find(inputs); // I have no idea why I can't use the type explicitly here, the compiler just hates it.

                if (foundResource != resources.end())
                {
                    if (std::shared_ptr<ResourceType> returnPointer = foundResource->second.lock())
                        return returnPointer;
                }

                std::shared_ptr<ResourceType> createdResource(new ResourceType(CreateResource(args...)), [this, inputs](ResourceType* resourcePointer)
                    {
                        delete resourcePointer;
                        resources.erase(inputs);
                    }); // This works, but storing all of the inputs in the lamda could be expensive depending on the arguments. Might be worth giving resources UUIDs as well?

                resources[inputs] = createdResource;

                return createdResource;
            }
        };

        class ResourceManager
        {
            /*
                This static class is used to manage ResourceFactories. Factories can be registered at runtime, and when a resource is requested, the manager is responsible
                for finding the appropriate factory to create that resource based on the type requested and the arguments inputted.
            */

        private:
            using FactoryKey = std::tuple<std::type_index, std::vector<std::type_index>>;

            static std::unordered_map<FactoryKey, std::any, Utilites::Hash<FactoryKey>> factories;

        public:
            template<typename ReturnResource, typename... Args>
            static void RegisterFactory(std::shared_ptr<ResourceFactory<ReturnResource, Args...>> factory)
            {
                // This function is used to register new factories in a map that allows us to find them by the resource they return, and the types of arguments they take.

                FactoryKey key
                {
                    std::type_index(typeid(ReturnResource)),
                    { std::type_index(typeid(Args))... }
                };

                factories[key] = std::make_any<std::shared_ptr<ResourceFactory<ReturnResource, Args...>>>(factory);
            }

            template<typename ReturnResource, typename... Args>
            static std::shared_ptr<ReturnResource> GetResource(Args... args)
            {
                // This function uses the type of resource requested and the argument types inputted to make it in order to find a compatible factory. That factory is then
                // used to generate the resource, and return a shared pointer to it if possible.

                FactoryKey factoryKey
                {
                    std::type_index(typeid(ReturnResource)),
                    { std::type_index(typeid(Args))... }
                };

                std::unordered_map<FactoryKey, std::any, Utilites::Hash<FactoryKey>>::iterator foundFactory = factories.find(factoryKey);
                if (foundFactory == factories.end())
                {
                    throw std::runtime_error("Error: Failed to find factory matching arguments.\n");
                }

                std::shared_ptr<ResourceFactory<ReturnResource, Args...>> factory = std::any_cast<std::shared_ptr<ResourceFactory<ReturnResource, Args...>>>(foundFactory->second);
                std::shared_ptr<ReturnResource> resource = factory->RequestResource(args...);
                if (!resource)
                {
                    throw std::runtime_error("Error: Failed to create resource.\n");
                }

                return resource;
            }
        };
    }
}