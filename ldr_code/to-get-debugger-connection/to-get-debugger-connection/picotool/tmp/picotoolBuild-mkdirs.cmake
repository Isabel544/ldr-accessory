# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file Copyright.txt or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION ${CMAKE_VERSION}) # this file comes with cmake

# If CMAKE_DISABLE_SOURCE_CHANGES is set to true and the source directory is an
# existing directory in our source tree, calling file(MAKE_DIRECTORY) on it
# would cause a fatal error, even though it would be a no-op.
if(NOT EXISTS "C:/1.2_long_distance_connector_PCB/ldr_code/to-get-debugger-connection/to-get-debugger-connection/_deps/picotool-src")
  file(MAKE_DIRECTORY "C:/1.2_long_distance_connector_PCB/ldr_code/to-get-debugger-connection/to-get-debugger-connection/_deps/picotool-src")
endif()
file(MAKE_DIRECTORY
  "C:/1.2_long_distance_connector_PCB/ldr_code/to-get-debugger-connection/to-get-debugger-connection/_deps/picotool-build"
  "C:/1.2_long_distance_connector_PCB/ldr_code/to-get-debugger-connection/to-get-debugger-connection/_deps"
  "C:/1.2_long_distance_connector_PCB/ldr_code/to-get-debugger-connection/to-get-debugger-connection/picotool/tmp"
  "C:/1.2_long_distance_connector_PCB/ldr_code/to-get-debugger-connection/to-get-debugger-connection/picotool/src/picotoolBuild-stamp"
  "C:/1.2_long_distance_connector_PCB/ldr_code/to-get-debugger-connection/to-get-debugger-connection/picotool/src"
  "C:/1.2_long_distance_connector_PCB/ldr_code/to-get-debugger-connection/to-get-debugger-connection/picotool/src/picotoolBuild-stamp"
)

set(configSubDirs Debug;Release;MinSizeRel;RelWithDebInfo)
foreach(subDir IN LISTS configSubDirs)
    file(MAKE_DIRECTORY "C:/1.2_long_distance_connector_PCB/ldr_code/to-get-debugger-connection/to-get-debugger-connection/picotool/src/picotoolBuild-stamp/${subDir}")
endforeach()
if(cfgdir)
  file(MAKE_DIRECTORY "C:/1.2_long_distance_connector_PCB/ldr_code/to-get-debugger-connection/to-get-debugger-connection/picotool/src/picotoolBuild-stamp${cfgdir}") # cfgdir has leading slash
endif()
