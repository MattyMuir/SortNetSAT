# SortNetSAT/deps/cadical/CMakeLists.txt
# Provides the `cadical` target, which defines HAS_CADICAL as 0 or 1.

if(WIN32)
  set(cadical_default OFF)
else()
  set(cadical_default ON)
endif()
option(USE_CADICAL "Build with CaDiCaL support" ${cadical_default})

add_library(cadical INTERFACE)

if(NOT USE_CADICAL)
  target_compile_definitions(cadical INTERFACE HAS_CADICAL=0)
  return()
endif()

include(ExternalProject)

set(cadical_source ${CMAKE_CURRENT_BINARY_DIR}/source)
set(cadical_archive ${cadical_source}/build/libcadical.a)

ExternalProject_Add(cadical_external
  PREFIX              ${CMAKE_CURRENT_BINARY_DIR}/prefix
  SOURCE_DIR          ${cadical_source}
  BUILD_IN_SOURCE     TRUE
  GIT_REPOSITORY      https://github.com/arminbiere/cadical.git
  GIT_TAG             rel-3.1.1
  GIT_SHALLOW         TRUE
  UPDATE_DISCONNECTED TRUE
  CONFIGURE_COMMAND   ${CMAKE_COMMAND} -E env CXX=${CMAKE_CXX_COMPILER}
                      <SOURCE_DIR>/configure -O3
  BUILD_COMMAND       make -C build -j4 libcadical.a
  INSTALL_COMMAND     ""
  BUILD_BYPRODUCTS    ${cadical_archive}
)

# The include directory must exist at configure time
file(MAKE_DIRECTORY ${cadical_source}/src)

add_library(cadical_lib STATIC IMPORTED GLOBAL)
set_target_properties(cadical_lib PROPERTIES
  IMPORTED_LOCATION             ${cadical_archive}
  INTERFACE_INCLUDE_DIRECTORIES ${cadical_source}/src
)
add_dependencies(cadical_lib cadical_external)

target_link_libraries(cadical INTERFACE cadical_lib)
target_compile_definitions(cadical INTERFACE HAS_CADICAL=1)