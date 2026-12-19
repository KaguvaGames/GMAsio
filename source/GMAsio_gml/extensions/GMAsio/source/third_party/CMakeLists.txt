cmake_minimum_required(VERSION 3.18)

# =============================================================================
# third_party: Boost (header-only parts: Asio, Beast, System). Nothing is linked or shipped besides our library.
#
#  - Download a Boost release (https://www.boost.org/users/download/, tested with 1.88.0), unzip it, and set
#    BOOST_ROOT (CMake cache or environment variable) to the folder that contains "boost/version.hpp",
#    or put that folder at third_party/boost (git-ignored).
#  - Only headers are used: no b2 build is needed.
# =============================================================================

add_library(ext_third_party INTERFACE)

if(NOT BOOST_ROOT AND DEFINED ENV{BOOST_ROOT})
  set(BOOST_ROOT "$ENV{BOOST_ROOT}")
endif()
if(NOT BOOST_ROOT)
  set(BOOST_ROOT "${CMAKE_CURRENT_LIST_DIR}/boost")
endif()
set(BOOST_ROOT "${BOOST_ROOT}" CACHE PATH "Boost source folder (the one that contains boost/version.hpp)")
message(STATUS "[third_party] BOOST_ROOT = ${BOOST_ROOT}")

if(NOT EXISTS "${BOOST_ROOT}/boost/version.hpp")
  message(FATAL_ERROR
    "[third_party] Boost headers not found: ${BOOST_ROOT}/boost/version.hpp\n"
    "Download Boost from https://www.boost.org/users/download/ (1.88.0 or newer), unzip it and set BOOST_ROOT to the "
    "unzipped folder, or copy it to ${CMAKE_CURRENT_LIST_DIR}/boost.")
endif()

target_include_directories(ext_third_party SYSTEM INTERFACE "${BOOST_ROOT}")

# __FILE__ must not put the folders of the computer that builds into the library
if(NOT MSVC)
  target_compile_options(ext_third_party INTERFACE "-ffile-prefix-map=${BOOST_ROOT}=boost" "-ffile-prefix-map=${CMAKE_SOURCE_DIR}=.")
endif()
target_compile_definitions(ext_third_party INTERFACE
  BOOST_ASIO_NO_DEPRECATED
  BOOST_ALL_NO_LIB            # header-only: no MSVC auto-link of boost_system / boost_date_time
  BOOST_ASIO_DISABLE_BOOST_DATE_TIME)

if(WIN32)
  target_compile_definitions(ext_third_party INTERFACE _WIN32_WINNT=0x0A00 WIN32_LEAN_AND_MEAN NOMINMAX)
  target_link_libraries(ext_third_party INTERFACE ws2_32 mswsock setupapi cfgmgr32 advapi32)
  if(MSVC)
    target_compile_options(ext_third_party INTERFACE /bigobj)
  endif()
elseif(APPLE)
  target_link_libraries(ext_third_party INTERFACE "-framework IOKit" "-framework CoreFoundation")
elseif(UNIX)
  find_package(Threads REQUIRED)
  target_link_libraries(ext_third_party INTERFACE Threads::Threads)
endif()

set(EXT_TP_RUNTIME_DLLS "" PARENT_SCOPE)
