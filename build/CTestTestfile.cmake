# CMake generated Testfile for 
# Source directory: /home/msohail22/Github/unwritten
# Build directory: /home/msohail22/Github/unwritten/build
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
add_test("vim_parser" "/home/msohail22/Github/unwritten/build/vim_parser_tests")
set_tests_properties("vim_parser" PROPERTIES  _CMAKE_TEST_BUILD_DEPENDS "/home/msohail22/Github/unwritten/build/vim_parser_tests" _BACKTRACE_TRIPLES "/home/msohail22/Github/unwritten/CMakeLists.txt;135;add_test;/home/msohail22/Github/unwritten/CMakeLists.txt;0;")
add_test("floor" "/home/msohail22/Github/unwritten/build/floor_tests")
set_tests_properties("floor" PROPERTIES  _CMAKE_TEST_BUILD_DEPENDS "/home/msohail22/Github/unwritten/build/floor_tests" _BACKTRACE_TRIPLES "/home/msohail22/Github/unwritten/CMakeLists.txt;136;add_test;/home/msohail22/Github/unwritten/CMakeLists.txt;0;")
add_test("controls" "/home/msohail22/Github/unwritten/build/controls_tests")
set_tests_properties("controls" PROPERTIES  _CMAKE_TEST_BUILD_DEPENDS "/home/msohail22/Github/unwritten/build/controls_tests" _BACKTRACE_TRIPLES "/home/msohail22/Github/unwritten/CMakeLists.txt;137;add_test;/home/msohail22/Github/unwritten/CMakeLists.txt;0;")
add_test("hero" "/home/msohail22/Github/unwritten/build/hero_tests")
set_tests_properties("hero" PROPERTIES  _CMAKE_TEST_BUILD_DEPENDS "/home/msohail22/Github/unwritten/build/hero_tests" _BACKTRACE_TRIPLES "/home/msohail22/Github/unwritten/CMakeLists.txt;138;add_test;/home/msohail22/Github/unwritten/CMakeLists.txt;0;")
add_test("hero_death" "/home/msohail22/Github/unwritten/build/hero_death_tests")
set_tests_properties("hero_death" PROPERTIES  _CMAKE_TEST_BUILD_DEPENDS "/home/msohail22/Github/unwritten/build/hero_death_tests" _BACKTRACE_TRIPLES "/home/msohail22/Github/unwritten/CMakeLists.txt;139;add_test;/home/msohail22/Github/unwritten/CMakeLists.txt;0;")
add_test("skull_crucible" "/home/msohail22/Github/unwritten/build/skull_crucible_tests")
set_tests_properties("skull_crucible" PROPERTIES  _CMAKE_TEST_BUILD_DEPENDS "/home/msohail22/Github/unwritten/build/skull_crucible_tests" _BACKTRACE_TRIPLES "/home/msohail22/Github/unwritten/CMakeLists.txt;140;add_test;/home/msohail22/Github/unwritten/CMakeLists.txt;0;")
subdirs("_deps/sdl3-build")
subdirs("_deps/box2d-build")
subdirs("_deps/tracy-build")
