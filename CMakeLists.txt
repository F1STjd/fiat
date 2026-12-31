cmake_minimum_required(VERSION 4.0)

if(CMAKE_VERSION VERSION_LESS "4.3.0")
  set(CMAKE_EXPERIMENTAL_CXX_IMPORT_STD "d0edc3af-4c50-42ea-a356-e2862fe7a444")
elseif(CMAKE_VERSION VERSION_LESS "4.4.0")
  set(CMAKE_EXPERIMENTAL_CXX_IMPORT_STD "451f2fe2-a8a2-47c3-bc32-94786d8fc91b")
elseif(CMAKE_VERSION VERSION_LESS "4.5.0")
  set(CMAKE_EXPERIMENTAL_CXX_IMPORT_STD "f35a9ac6-8463-4d38-8eec-5d6008153e7d")
endif()

project(fiat LANGUAGES CXX)

set(VKPP_TARGET_ARCHITECTURE "x86-64-v3" CACHE STRING "Target CPU architecture for -march in Release builds (empty for none)")
if(PROJECT_IS_TOP_LEVEL AND VKPP_TARGET_ARCHITECTURE)
  add_compile_options($<$<CONFIG:Release>:-march=${VKPP_TARGET_ARCHITECTURE}>)
endif()

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/ProjectWarnings.cmake")

add_library(fiat STATIC)
add_library(fiat::fiat ALIAS fiat)

target_sources(fiat
  PUBLIC FILE_SET CXX_MODULES
    BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/include
    FILES
      include/fiat/fiat.cppm
      include/fiat/spirv.cppm
      include/fiat/trace.cppm
      include/fiat/emit.cppm
      include/fiat/templates.cppm
      include/fiat/splice.cppm
      include/fiat/stage.cppm
      include/fiat/graph.cppm
      include/fiat/kernel.cppm
      include/fiat/structs.cppm
      include/fiat/operations.cppm)

target_compile_features(fiat PUBLIC cxx_std_26)
set_target_properties(fiat PROPERTIES CXX_MODULE_STD ON)
vkpp_enable_warnings(fiat)

target_compile_options(fiat PUBLIC $<$<CXX_COMPILER_ID:GNU>:-freflection>)

find_program(
  FIAT_SPIRV_AS spirv-as
  REQUIRED
  HINTS "$ENV{VULKAN_SDK}/Bin" "$ENV{VULKAN_SDK}/bin")
find_program(
  FIAT_SPIRV_VAL spirv-val
  REQUIRED
  HINTS "$ENV{VULKAN_SDK}/Bin" "$ENV{VULKAN_SDK}/bin")

# Test-only defaults of the chained-scan adversarial hook (SpecIds 6-8). All 0
# disables the hook. Configure with -DFIAT_TEST_ADVERSARIAL_BLOCK_RATE=50 and
# -DFIAT_TEST_ADVERSARIAL_MODE=1 or 2 and -DFIAT_TEST_ADVERSARIAL_REVERSE_TILES=1
# to build adversarial chained-scan templates for scan-method stress tests; never
# for shipped binaries.
set(FIAT_TEST_ADVERSARIAL_BLOCK_RATE "0" CACHE STRING
  "Test-only: default of chained-scan SpecId 6, blocked percent of tiles or groups")
set(FIAT_TEST_ADVERSARIAL_MODE "0" CACHE STRING
  "Test-only: default of chained-scan SpecId 7, 1 spin before publish, 2 before taking a tile id")
set(FIAT_TEST_ADVERSARIAL_REVERSE_TILES "0" CACHE STRING
  "Test-only: default of chained-scan SpecId 8, 1 reverses the tile id mapping")
set(ADVERSARIAL_BLOCK_RATE "${FIAT_TEST_ADVERSARIAL_BLOCK_RATE}")
set(ADVERSARIAL_MODE "${FIAT_TEST_ADVERSARIAL_MODE}")
set(ADVERSARIAL_REVERSE_TILES "${FIAT_TEST_ADVERSARIAL_REVERSE_TILES}")

set(FIAT_TEMPLATE_DIR "${CMAKE_CURRENT_BINARY_DIR}/templates")
set(FIAT_TEMPLATE_OUTPUTS)
function(fiat_add_template NAME TEMPLATE)
  set(source "${FIAT_TEMPLATE_DIR}/${NAME}.spvasm")
  set(binary "${FIAT_TEMPLATE_DIR}/${NAME}.spv")
  configure_file(templates/${TEMPLATE}.spvasm.in "${source}" @ONLY)
  add_custom_command(
    OUTPUT "${binary}"
    COMMAND "${FIAT_SPIRV_AS}" --target-env spv1.6 -o "${binary}" "${source}"
    COMMAND "${FIAT_SPIRV_VAL}" --target-env spv1.6 "${binary}"
    DEPENDS "${source}"
    VERBATIM)
  list(APPEND FIAT_TEMPLATE_OUTPUTS "${binary}")
  set(FIAT_TEMPLATE_OUTPUTS "${FIAT_TEMPLATE_OUTPUTS}" PARENT_SCOPE)
endfunction()

function(fiat_configure_element_tokens ELEMENT)
  set(IF_FLOAT64 "; " PARENT_SCOPE)
  set(IF_INT64 "; " PARENT_SCOPE)
  set(IF_INTEGER64 "; " PARENT_SCOPE)
  set(IF_UINT64 "; " PARENT_SCOPE)
  set(IF_64BIT "; " PARENT_SCOPE)
  set(IF_32BIT "" PARENT_SCOPE)
  set(ELEMENT_BYTES "4" PARENT_SCOPE)
  set(SCRATCH_RESULT_OFFSET "4" PARENT_SCOPE)
  set(SCRATCH_PARTIALS_OFFSET "8" PARENT_SCOPE)
  if(
    ELEMENT STREQUAL "double"
    OR ELEMENT STREQUAL "int64"
    OR ELEMENT STREQUAL "uint64")
    set(IF_64BIT "" PARENT_SCOPE)
    set(IF_32BIT "; " PARENT_SCOPE)
    set(ELEMENT_BYTES "8" PARENT_SCOPE)
    set(SCRATCH_RESULT_OFFSET "8" PARENT_SCOPE)
    set(SCRATCH_PARTIALS_OFFSET "16" PARENT_SCOPE)
  endif()
  if(ELEMENT STREQUAL "double")
    set(IF_FLOAT64 "" PARENT_SCOPE)
  elseif(ELEMENT STREQUAL "int64")
    set(IF_INT64 "" PARENT_SCOPE)
  endif()
  if(ELEMENT STREQUAL "int64" OR ELEMENT STREQUAL "uint64")
    set(IF_INTEGER64 "" PARENT_SCOPE)
  endif()
  if(ELEMENT STREQUAL "uint64")
    set(IF_UINT64 "" PARENT_SCOPE)
  endif()
endfunction()

foreach(ELEMENT IN ITEMS float int uint double int64 uint64)
  fiat_configure_element_tokens(${ELEMENT})
  foreach(
    TEMPLATE IN ITEMS
    transform transform_with zip_transform_two_inputs reduce reduce_two_inputs
    scatter predicate compact)
    fiat_add_template(${TEMPLATE}_${ELEMENT} ${TEMPLATE})
  endforeach()
  foreach(MODE IN ITEMS inclusive exclusive)
    if(MODE STREQUAL "exclusive")
      set(SCAN_EXCLUSIVE OpConstantTrue)
    else()
      set(SCAN_EXCLUSIVE OpConstantFalse)
    endif()
    fiat_add_template(scan_${MODE}_${ELEMENT} scan)
    if(ELEMENT_BYTES STREQUAL "4")
      fiat_add_template(chained_scan_${MODE}_${ELEMENT} chained_scan)
    endif()
  endforeach()
endforeach()

set(ELEMENT float)
fiat_configure_element_tokens(float)
fiat_add_template(stencil_float stencil)
fiat_add_template(contract_float contract)
fiat_add_template(contract_cooperative contract_cooperative)
fiat_add_template(contract_epilogue contract_epilogue)
fiat_add_template(contract_cooperative_epilogue contract_cooperative_epilogue)
fiat_add_template(
  contract_cooperative_per_element_epilogue
  contract_cooperative_per_element_epilogue)

foreach(ELEMENT IN ITEMS uint uint64)
  fiat_configure_element_tokens(${ELEMENT})
  set(KEY "${ELEMENT}")
  set(KEY_BYTES "${ELEMENT_BYTES}")
  foreach(
    TEMPLATE IN ITEMS
    histogram
    histogram_grid_stride
    tile_histogram
    stable_scatter)
    fiat_add_template(${TEMPLATE}_${ELEMENT} ${TEMPLATE})
  endforeach()
endforeach()

set(RECONVERGENCE_EXTENSION SPV_KHR_subgroup_uniform_control_flow)
set(RECONVERGENCE_MODE SubgroupUniformControlFlowKHR)
foreach(ELEMENT IN ITEMS float int uint double int64 uint64)
  fiat_configure_element_tokens(${ELEMENT})
  fiat_add_template(reduce_subgroup_${ELEMENT} reduce_subgroup)
  fiat_add_template(
    reduce_two_inputs_subgroup_${ELEMENT}
    reduce_two_inputs_subgroup)
  fiat_add_template(compact_subgroup_${ELEMENT} compact_subgroup)
  foreach(MODE IN ITEMS inclusive exclusive)
    if(MODE STREQUAL "exclusive")
      set(SCAN_EXCLUSIVE OpConstantTrue)
    else()
      set(SCAN_EXCLUSIVE OpConstantFalse)
    endif()
    fiat_add_template(scan_subgroup_${MODE}_${ELEMENT} scan_subgroup)
    if(ELEMENT_BYTES STREQUAL "4")
      fiat_add_template(
        chained_scan_subgroup_${MODE}_${ELEMENT}
        chained_scan_subgroup)
    endif()
  endforeach()
endforeach()
foreach(ELEMENT IN ITEMS uint uint64)
  fiat_configure_element_tokens(${ELEMENT})
  set(KEY "${ELEMENT}")
  set(KEY_BYTES "${ELEMENT_BYTES}")
  foreach(
    TEMPLATE IN ITEMS
    histogram_subgroup
    histogram_subgroup_grid_stride
    tile_histogram_subgroup
    stable_scatter_subgroup)
    fiat_add_template(${TEMPLATE}_${ELEMENT} ${TEMPLATE})
  endforeach()
endforeach()

add_custom_target(fiat_templates DEPENDS ${FIAT_TEMPLATE_OUTPUTS})
add_dependencies(fiat fiat_templates)

target_compile_options(fiat PRIVATE "--embed-dir=${FIAT_TEMPLATE_DIR}")
set_source_files_properties(
  include/fiat/templates.cppm PROPERTIES
  OBJECT_DEPENDS
  "${FIAT_TEMPLATE_OUTPUTS}")

option(FIAT_BUILD_EXAMPLES "Build fiat examples" ${PROJECT_IS_TOP_LEVEL})
if(FIAT_BUILD_EXAMPLES)
  add_subdirectory(examples)
endif()