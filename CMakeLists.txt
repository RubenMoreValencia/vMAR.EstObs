cmake_minimum_required(VERSION 3.21)
project(vmar_estobs VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(ESTOBS_BUILD_TESTS "Build EstObs contract tests" ON)
option(ESTOBS_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
if(ESTOBS_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "AppleClang|Clang|GNU")
  add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
  add_link_options(-fsanitize=address,undefined)
endif()

find_package(vmar_numalg CONFIG REQUIRED)
if(NOT TARGET vmar::vmar_numalg)
  message(FATAL_ERROR "The pinned NumAlg package must export vmar::vmar_numalg")
endif()

include(CTest)
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

add_library(vmar_estobs SHARED src/estobs.c)
add_library(vmar::estobs ALIAS vmar_estobs)
target_include_directories(vmar_estobs PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_link_libraries(vmar_estobs PUBLIC vmar::vmar_numalg m)
target_compile_options(vmar_estobs PRIVATE -Wall -Wextra -Werror -pedantic -fno-fast-math -ffp-contract=off)
set_target_properties(vmar_estobs PROPERTIES VERSION ${PROJECT_VERSION} SOVERSION 0 EXPORT_NAME estobs)

if(ESTOBS_BUILD_TESTS AND BUILD_TESTING)
  add_executable(estobs_contract tests/test_estobs.c)
  target_link_libraries(estobs_contract PRIVATE vmar::estobs m)
  target_compile_options(estobs_contract PRIVATE -Wall -Wextra -Werror -pedantic -fno-fast-math -ffp-contract=off)
  add_test(NAME estobs_contract COMMAND estobs_contract)
endif()

install(TARGETS vmar_estobs EXPORT vMAR_EstObsTargets
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(EXPORT vMAR_EstObsTargets NAMESPACE vmar:: DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/vMAREstObs)
configure_package_config_file(cmake/vMAREstObsConfig.cmake.in
  ${CMAKE_CURRENT_BINARY_DIR}/vMAREstObsConfig.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/vMAREstObs)
write_basic_package_version_file(${CMAKE_CURRENT_BINARY_DIR}/vMAREstObsConfigVersion.cmake
  VERSION ${PROJECT_VERSION} COMPATIBILITY SameMajorVersion)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/vMAREstObsConfig.cmake
  ${CMAKE_CURRENT_BINARY_DIR}/vMAREstObsConfigVersion.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/vMAREstObs)
