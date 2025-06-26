cmake_minimum_required (VERSION 3.8)

# Enable Hot Reload for MSVC compilers if supported.
if (POLICY CMP0141)
  cmake_policy(SET CMP0141 NEW)
  set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<IF:$<AND:$<C_COMPILER_ID:MSVC>,$<CXX_COMPILER_ID:MSVC>>,$<$<CONFIG:Debug,RelWithDebInfo>:EditAndContinue>,$<$<CONFIG:Debug,RelWithDebInfo>:ProgramDatabase>>")
endif()

project ("WeaveEngine")

find_package(Vulkan REQUIRED)

file(GLOB_RECURSE MY_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")

add_library(WeaveEngine STATIC)

target_sources(WeaveEngine PRIVATE ${MY_SOURCES})
target_include_directories(WeaveEngine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(WeaveEngine PRIVATE Vulkan::Vulkan)

option(ENABLE_VULKAN_VALIDATION_LAYER "Enable Vulkan's validation layer." ON)
if (ENABLE_VULKAN_VALIDATION_LAYER)
	add_compile_definitions(ENABLE_VULKAN_VALIDATION_LAYER)
endif(ENABLE_VULKAN_VALIDATION_LAYER)

if (CMAKE_VERSION VERSION_GREATER 3.12)
  set_property(TARGET WeaveEngine PROPERTY CXX_STANDARD 20)
endif()