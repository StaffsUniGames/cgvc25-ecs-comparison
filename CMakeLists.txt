cmake_minimum_required (VERSION 3.8)

# Enable Hot Reload for MSVC compilers if supported.
if (POLICY CMP0141)
  cmake_policy(SET CMP0141 NEW)
  set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<IF:$<AND:$<C_COMPILER_ID:MSVC>,$<CXX_COMPILER_ID:MSVC>>,$<$<CONFIG:Debug,RelWithDebInfo>:EditAndContinue>,$<$<CONFIG:Debug,RelWithDebInfo>:ProgramDatabase>>")
endif()

project ("WeaveApp")

find_package(Vulkan REQUIRED)

add_executable(WeaveApp "App/App.cpp"  "App/AppWindow.h")

file(GLOB_RECURSE MY_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/App/*.cpp")

target_sources(WeaveApp PRIVATE ${MY_SOURCES})
target_include_directories(WeaveApp PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/App")

add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/Project")
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/Engine")
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/GLFW")

target_link_libraries(WeaveApp PRIVATE WeaveEngine)
target_link_libraries(WeaveApp PRIVATE Vulkan::Vulkan)
target_link_libraries(WeaveApp PRIVATE glfw)

include(Cmake/CompileGLSL.cmake)
file(GLOB_RECURSE GLSL_SOURCE_FILES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Shaders/*.vert" "${CMAKE_CURRENT_SOURCE_DIR}/Shaders/*.frag")
APPEND_GLSL_TO_TARGET(WeaveApp "${GLSL_SOURCE_FILES}")

if (CMAKE_VERSION VERSION_GREATER 3.12)
  set_property(TARGET WeaveApp PROPERTY CXX_STANDARD 20)
endif()