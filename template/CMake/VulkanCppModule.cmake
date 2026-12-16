include_guard(GLOBAL)

set(VULKAN_MODULE_FILE "${Vulkan_INCLUDE_DIR}/vulkan/vulkan.cppm")
if(NOT EXISTS "${VULKAN_MODULE_FILE}")
  message(FATAL_ERROR "Vulkan SDK module not found: ${VULKAN_MODULE_FILE}")
endif()

add_library(VulkanCppModule)
add_library(Vulkan::cppm ALIAS VulkanCppModule)
target_link_libraries(VulkanCppModule PUBLIC Vulkan::Vulkan)
target_compile_definitions(VulkanCppModule PUBLIC
  VULKAN_HPP_DISPATCH_LOADER_DYNAMIC=1
  VULKAN_HPP_NO_STRUCT_CONSTRUCTORS=1
)
target_sources(VulkanCppModule PUBLIC
  FILE_SET cxx_modules TYPE CXX_MODULES
  BASE_DIRS "${Vulkan_INCLUDE_DIR}"
  FILES "${VULKAN_MODULE_FILE}"
)

# Check the installed interface, since SDK packages can backport the rename.
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${VULKAN_MODULE_FILE}")
file(STRINGS "${VULKAN_MODULE_FILE}" _vulkan_declaration
  REGEX "^[ \t]*export[ \t]+module[ \t]+[a-zA-Z_]+[ \t]*;" LIMIT_COUNT 1)

string(REGEX MATCH "export[ \t]+module[ \t]+([a-zA-Z_]+)" _module_name "${_vulkan_declaration}")
if(CMAKE_MATCH_1 STREQUAL "vulkan")
  message(STATUS "Vulkan SDK exports vulkan; generating vulkan_hpp compatibility module")
  set(_compat_dir "${CMAKE_CURRENT_BINARY_DIR}/generated")
  file(MAKE_DIRECTORY "${_compat_dir}")
  file(CONFIGURE OUTPUT "${_compat_dir}/vulkan_hpp.cppm" CONTENT [[
export module vulkan_hpp;
export import vulkan;
]])
  target_sources(VulkanCppModule PUBLIC
    FILE_SET vulkan_compat TYPE CXX_MODULES
    BASE_DIRS "${_compat_dir}"
    FILES "${_compat_dir}/vulkan_hpp.cppm"
  )
elseif(NOT CMAKE_MATCH_1 STREQUAL "vulkan_hpp")
  message(FATAL_ERROR "Expected module vulkan or vulkan_hpp in ${VULKAN_MODULE_FILE}")
endif()
