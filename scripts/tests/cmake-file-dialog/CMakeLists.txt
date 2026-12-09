cmake_minimum_required(VERSION 3.22)
project(of_file_dialog_regression LANGUAGES C CXX)

if(NOT OF_ROOT)
  message(FATAL_ERROR "Pass -DOF_ROOT=<openFrameworks checkout>")
endif()
include("${OF_ROOT}/libs/openFrameworksCompiled/project/CMake/openFrameworks.cmake")
of_add_app(of_file_dialog_regression)

if(NOT OF_PC_gtk3_FOUND)
  message(FATAL_ERROR "This regression test requires GTK 3")
endif()
