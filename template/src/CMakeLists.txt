add_executable(${PROJECT_NAME} main.cpp)
target_sources(${PROJECT_NAME} PRIVATE FILE_SET CXX_MODULES FILES
  resources.cppm capabilities.cppm context.cppm triangle.cppm renderer.cppm)
target_link_libraries(${PROJECT_NAME} PRIVATE Vulkan::cppm glfw)
target_compile_definitions(${PROJECT_NAME} PRIVATE
  APP_ENABLE_DIAGNOSTICS=$<BOOL:${APP_ENABLE_DIAGNOSTICS}>
  VULKAN_HPP_HANDLE_ERROR_OUT_OF_DATE_AS_SUCCESS)
set_target_properties(${PROJECT_NAME} PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/${PROJECT_NAME}")
add_application_shaders(${PROJECT_NAME} "${PROJECT_SOURCE_DIR}/resource/shaders/triangle")
