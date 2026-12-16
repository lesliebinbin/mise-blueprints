add_executable (glslang::validator IMPORTED)
find_program (GLSLANG_VALIDATOR "glslangValidator" HINTS $ENV{VULKAN_SDK}/bin REQUIRED)
set_property (TARGET glslang::validator PROPERTY IMPORTED_LOCATION "${GLSLANG_VALIDATOR}")
find_program(SLANGC_EXECUTABLE slangc HINTS $ENV{VULKAN_SDK}/bin REQUIRED)

function(add_application_shaders application base)
  set(dir "${CMAKE_BINARY_DIR}/${application}")
  if(CMAKE_CONFIGURATION_TYPES)
    string(APPEND dir "/$<CONFIG>")
  endif()
  string(APPEND dir "/shaders")
  set(stages vert frag)
  set(entries -entry vertMain -entry fragMain)
  if(EXISTS "${base}.comp")
    list(APPEND stages comp)
    list(APPEND entries -entry compMain)
  endif()
  set(outputs)
  foreach(stage IN LISTS stages)
    add_custom_command(OUTPUT "${dir}/${stage}.spv"
      COMMAND ${CMAKE_COMMAND} -E make_directory "${dir}"
      COMMAND glslang::validator --target-env vulkan1.0 "${base}.${stage}" --quiet -o "${dir}/${stage}.spv"
      DEPENDS "${base}.${stage}" VERBATIM)
    list(APPEND outputs "${dir}/${stage}.spv")
  endforeach()
  add_custom_target(${application}_shader DEPENDS ${outputs})
  add_dependencies(${application} ${application}_shader)

  if(EXISTS "${base}.slang")
    add_custom_command(OUTPUT "${dir}/slang.spv"
      COMMAND ${CMAKE_COMMAND} -E make_directory "${dir}"
      COMMAND "${SLANGC_EXECUTABLE}" "${base}.slang" -target spirv -profile spirv_1_4+spvRayQueryKHR
        -emit-spirv-directly -fvk-use-entrypoint-name ${entries} -o "${dir}/slang.spv"
      DEPENDS "${base}.slang" VERBATIM)
    add_custom_target(${application}_slang_shader DEPENDS "${dir}/slang.spv")
    add_dependencies(${application} ${application}_slang_shader)
  endif()
endfunction()
