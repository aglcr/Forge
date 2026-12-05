# CMakeList.txt : CMake project for Forge, include source and define
# project specific logic here.
#
cmake_minimum_required (VERSION 3.10)

# Enable Hot Reload for MSVC compilers if supported.
if (POLICY CMP0141)
  cmake_policy(SET CMP0141 NEW)
  set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<IF:$<AND:$<C_COMPILER_ID:MSVC>,$<CXX_COMPILER_ID:MSVC>>,$<$<CONFIG:Debug,RelWithDebInfo>:EditAndContinue>,$<$<CONFIG:Debug,RelWithDebInfo>:ProgramDatabase>>")
endif()

project ("Forge")

# Add source to this project's executable.
add_executable (ForgeTestArray1D "Test/TestArray1D.cpp" )
add_executable (ForgeTestArray2D  "Test/TestArray2D.cpp" )
add_executable (ForgeTestStaticArray2D "Test/TestStaticArray2D.cpp" )
add_executable (ForgeTestStaticArray1D "Test/TestStaticArray1D.cpp" )
add_executable (ForgeTestRingAllocator "Test/TestRingAllocator.cpp" )
add_executable (ForgeTestFlatMap "Test/TestFlatMap.cpp" )
add_executable (ForgeTestThreadPool "Test/TestThreadPool.cpp" )

if (CMAKE_VERSION VERSION_GREATER 3.12)
  set_property(TARGET ForgeTestArray1D PROPERTY CXX_STANDARD 20)
  set_property(TARGET ForgeTestArray2D PROPERTY CXX_STANDARD 20)
  set_property(TARGET ForgeTestStaticArray2D PROPERTY CXX_STANDARD 20)
  set_property(TARGET ForgeTestStaticArray1D PROPERTY CXX_STANDARD 20)
  set_property(TARGET ForgeTestRingAllocator PROPERTY CXX_STANDARD 20)
  set_property(TARGET ForgeTestFlatMap PROPERTY CXX_STANDARD 20)
  set_property(TARGET ForgeTestThreadPool PROPERTY CXX_STANDARD 20)
endif()

# TODO: Add tests and install targets if needed.
