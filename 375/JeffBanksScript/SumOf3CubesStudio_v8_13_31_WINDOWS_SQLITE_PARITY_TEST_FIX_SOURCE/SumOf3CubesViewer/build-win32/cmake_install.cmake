# Install script for directory: C:/Users/Limited/Desktop/AI Projects/Pottus sumof3cubes/SumOf3CubesStudio_v8_13_31_WINDOWS_SQLITE_PARITY_TEST_FIX_SOURCE/SumOf3CubesViewer

# Set the install prefix
if(NOT DEFINED CMAKE_INSTALL_PREFIX)
  set(CMAKE_INSTALL_PREFIX "C:/Program Files/SumOf3CubesViewer")
endif()
string(REGEX REPLACE "/$" "" CMAKE_INSTALL_PREFIX "${CMAKE_INSTALL_PREFIX}")

# Set the install configuration name.
if(NOT DEFINED CMAKE_INSTALL_CONFIG_NAME)
  if(BUILD_TYPE)
    string(REGEX REPLACE "^[^A-Za-z0-9_]+" ""
           CMAKE_INSTALL_CONFIG_NAME "${BUILD_TYPE}")
  else()
    set(CMAKE_INSTALL_CONFIG_NAME "Release")
  endif()
  message(STATUS "Install configuration: \"${CMAKE_INSTALL_CONFIG_NAME}\"")
endif()

# Set the component getting installed.
if(NOT CMAKE_INSTALL_COMPONENT)
  if(COMPONENT)
    message(STATUS "Install component: \"${COMPONENT}\"")
    set(CMAKE_INSTALL_COMPONENT "${COMPONENT}")
  else()
    set(CMAKE_INSTALL_COMPONENT)
  endif()
endif()

# Is this installation the result of a crosscompile?
if(NOT DEFINED CMAKE_CROSSCOMPILING)
  set(CMAKE_CROSSCOMPILING "FALSE")
endif()

if(CMAKE_INSTALL_COMPONENT STREQUAL "Unspecified" OR NOT CMAKE_INSTALL_COMPONENT)
  if(CMAKE_INSTALL_CONFIG_NAME MATCHES "^([Dd][Ee][Bb][Uu][Gg])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/." TYPE EXECUTABLE FILES "C:/Users/Limited/Desktop/AI Projects/Pottus sumof3cubes/SumOf3CubesStudio_v8_13_31_WINDOWS_SQLITE_PARITY_TEST_FIX_SOURCE/SumOf3CubesViewer/build-win32/Debug/sumof3cubes.exe")
  elseif(CMAKE_INSTALL_CONFIG_NAME MATCHES "^([Rr][Ee][Ll][Ee][Aa][Ss][Ee])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/." TYPE EXECUTABLE FILES "C:/Users/Limited/Desktop/AI Projects/Pottus sumof3cubes/SumOf3CubesStudio_v8_13_31_WINDOWS_SQLITE_PARITY_TEST_FIX_SOURCE/SumOf3CubesViewer/build-win32/Release/sumof3cubes.exe")
  elseif(CMAKE_INSTALL_CONFIG_NAME MATCHES "^([Mm][Ii][Nn][Ss][Ii][Zz][Ee][Rr][Ee][Ll])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/." TYPE EXECUTABLE FILES "C:/Users/Limited/Desktop/AI Projects/Pottus sumof3cubes/SumOf3CubesStudio_v8_13_31_WINDOWS_SQLITE_PARITY_TEST_FIX_SOURCE/SumOf3CubesViewer/build-win32/MinSizeRel/sumof3cubes.exe")
  elseif(CMAKE_INSTALL_CONFIG_NAME MATCHES "^([Rr][Ee][Ll][Ww][Ii][Tt][Hh][Dd][Ee][Bb][Ii][Nn][Ff][Oo])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/." TYPE EXECUTABLE FILES "C:/Users/Limited/Desktop/AI Projects/Pottus sumof3cubes/SumOf3CubesStudio_v8_13_31_WINDOWS_SQLITE_PARITY_TEST_FIX_SOURCE/SumOf3CubesViewer/build-win32/RelWithDebInfo/sumof3cubes.exe")
  endif()
endif()

if(CMAKE_INSTALL_COMPONENT STREQUAL "Unspecified" OR NOT CMAKE_INSTALL_COMPONENT)
  if(CMAKE_INSTALL_CONFIG_NAME MATCHES "^([Dd][Ee][Bb][Uu][Gg])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/." TYPE EXECUTABLE FILES "C:/Users/Limited/Desktop/AI Projects/Pottus sumof3cubes/SumOf3CubesStudio_v8_13_31_WINDOWS_SQLITE_PARITY_TEST_FIX_SOURCE/SumOf3CubesViewer/build-win32/Debug/sum3_scan_batch.exe")
  elseif(CMAKE_INSTALL_CONFIG_NAME MATCHES "^([Rr][Ee][Ll][Ee][Aa][Ss][Ee])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/." TYPE EXECUTABLE FILES "C:/Users/Limited/Desktop/AI Projects/Pottus sumof3cubes/SumOf3CubesStudio_v8_13_31_WINDOWS_SQLITE_PARITY_TEST_FIX_SOURCE/SumOf3CubesViewer/build-win32/Release/sum3_scan_batch.exe")
  elseif(CMAKE_INSTALL_CONFIG_NAME MATCHES "^([Mm][Ii][Nn][Ss][Ii][Zz][Ee][Rr][Ee][Ll])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/." TYPE EXECUTABLE FILES "C:/Users/Limited/Desktop/AI Projects/Pottus sumof3cubes/SumOf3CubesStudio_v8_13_31_WINDOWS_SQLITE_PARITY_TEST_FIX_SOURCE/SumOf3CubesViewer/build-win32/MinSizeRel/sum3_scan_batch.exe")
  elseif(CMAKE_INSTALL_CONFIG_NAME MATCHES "^([Rr][Ee][Ll][Ww][Ii][Tt][Hh][Dd][Ee][Bb][Ii][Nn][Ff][Oo])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/." TYPE EXECUTABLE FILES "C:/Users/Limited/Desktop/AI Projects/Pottus sumof3cubes/SumOf3CubesStudio_v8_13_31_WINDOWS_SQLITE_PARITY_TEST_FIX_SOURCE/SumOf3CubesViewer/build-win32/RelWithDebInfo/sum3_scan_batch.exe")
  endif()
endif()

if(CMAKE_INSTALL_COMPONENT STREQUAL "Unspecified" OR NOT CMAKE_INSTALL_COMPONENT)
  if(CMAKE_INSTALL_CONFIG_NAME MATCHES "^([Dd][Ee][Bb][Uu][Gg])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/." TYPE EXECUTABLE FILES "C:/Users/Limited/Desktop/AI Projects/Pottus sumof3cubes/SumOf3CubesStudio_v8_13_31_WINDOWS_SQLITE_PARITY_TEST_FIX_SOURCE/SumOf3CubesViewer/build-win32/Debug/sum3_audit.exe")
  elseif(CMAKE_INSTALL_CONFIG_NAME MATCHES "^([Rr][Ee][Ll][Ee][Aa][Ss][Ee])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/." TYPE EXECUTABLE FILES "C:/Users/Limited/Desktop/AI Projects/Pottus sumof3cubes/SumOf3CubesStudio_v8_13_31_WINDOWS_SQLITE_PARITY_TEST_FIX_SOURCE/SumOf3CubesViewer/build-win32/Release/sum3_audit.exe")
  elseif(CMAKE_INSTALL_CONFIG_NAME MATCHES "^([Mm][Ii][Nn][Ss][Ii][Zz][Ee][Rr][Ee][Ll])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/." TYPE EXECUTABLE FILES "C:/Users/Limited/Desktop/AI Projects/Pottus sumof3cubes/SumOf3CubesStudio_v8_13_31_WINDOWS_SQLITE_PARITY_TEST_FIX_SOURCE/SumOf3CubesViewer/build-win32/MinSizeRel/sum3_audit.exe")
  elseif(CMAKE_INSTALL_CONFIG_NAME MATCHES "^([Rr][Ee][Ll][Ww][Ii][Tt][Hh][Dd][Ee][Bb][Ii][Nn][Ff][Oo])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/." TYPE EXECUTABLE FILES "C:/Users/Limited/Desktop/AI Projects/Pottus sumof3cubes/SumOf3CubesStudio_v8_13_31_WINDOWS_SQLITE_PARITY_TEST_FIX_SOURCE/SumOf3CubesViewer/build-win32/RelWithDebInfo/sum3_audit.exe")
  endif()
endif()

if(CMAKE_INSTALL_COMPONENT STREQUAL "Unspecified" OR NOT CMAKE_INSTALL_COMPONENT)
  if(CMAKE_INSTALL_CONFIG_NAME MATCHES "^([Dd][Ee][Bb][Uu][Gg])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/." TYPE EXECUTABLE FILES "C:/Users/Limited/Desktop/AI Projects/Pottus sumof3cubes/SumOf3CubesStudio_v8_13_31_WINDOWS_SQLITE_PARITY_TEST_FIX_SOURCE/SumOf3CubesViewer/build-win32/Debug/sum3_report.exe")
  elseif(CMAKE_INSTALL_CONFIG_NAME MATCHES "^([Rr][Ee][Ll][Ee][Aa][Ss][Ee])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/." TYPE EXECUTABLE FILES "C:/Users/Limited/Desktop/AI Projects/Pottus sumof3cubes/SumOf3CubesStudio_v8_13_31_WINDOWS_SQLITE_PARITY_TEST_FIX_SOURCE/SumOf3CubesViewer/build-win32/Release/sum3_report.exe")
  elseif(CMAKE_INSTALL_CONFIG_NAME MATCHES "^([Mm][Ii][Nn][Ss][Ii][Zz][Ee][Rr][Ee][Ll])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/." TYPE EXECUTABLE FILES "C:/Users/Limited/Desktop/AI Projects/Pottus sumof3cubes/SumOf3CubesStudio_v8_13_31_WINDOWS_SQLITE_PARITY_TEST_FIX_SOURCE/SumOf3CubesViewer/build-win32/MinSizeRel/sum3_report.exe")
  elseif(CMAKE_INSTALL_CONFIG_NAME MATCHES "^([Rr][Ee][Ll][Ww][Ii][Tt][Hh][Dd][Ee][Bb][Ii][Nn][Ff][Oo])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/." TYPE EXECUTABLE FILES "C:/Users/Limited/Desktop/AI Projects/Pottus sumof3cubes/SumOf3CubesStudio_v8_13_31_WINDOWS_SQLITE_PARITY_TEST_FIX_SOURCE/SumOf3CubesViewer/build-win32/RelWithDebInfo/sum3_report.exe")
  endif()
endif()

if(CMAKE_INSTALL_COMPONENT STREQUAL "Unspecified" OR NOT CMAKE_INSTALL_COMPONENT)
  if(CMAKE_INSTALL_CONFIG_NAME MATCHES "^([Dd][Ee][Bb][Uu][Gg])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/." TYPE EXECUTABLE FILES "C:/Users/Limited/Desktop/AI Projects/Pottus sumof3cubes/SumOf3CubesStudio_v8_13_31_WINDOWS_SQLITE_PARITY_TEST_FIX_SOURCE/SumOf3CubesViewer/build-win32/Debug/sum3_slice_stats.exe")
  elseif(CMAKE_INSTALL_CONFIG_NAME MATCHES "^([Rr][Ee][Ll][Ee][Aa][Ss][Ee])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/." TYPE EXECUTABLE FILES "C:/Users/Limited/Desktop/AI Projects/Pottus sumof3cubes/SumOf3CubesStudio_v8_13_31_WINDOWS_SQLITE_PARITY_TEST_FIX_SOURCE/SumOf3CubesViewer/build-win32/Release/sum3_slice_stats.exe")
  elseif(CMAKE_INSTALL_CONFIG_NAME MATCHES "^([Mm][Ii][Nn][Ss][Ii][Zz][Ee][Rr][Ee][Ll])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/." TYPE EXECUTABLE FILES "C:/Users/Limited/Desktop/AI Projects/Pottus sumof3cubes/SumOf3CubesStudio_v8_13_31_WINDOWS_SQLITE_PARITY_TEST_FIX_SOURCE/SumOf3CubesViewer/build-win32/MinSizeRel/sum3_slice_stats.exe")
  elseif(CMAKE_INSTALL_CONFIG_NAME MATCHES "^([Rr][Ee][Ll][Ww][Ii][Tt][Hh][Dd][Ee][Bb][Ii][Nn][Ff][Oo])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/." TYPE EXECUTABLE FILES "C:/Users/Limited/Desktop/AI Projects/Pottus sumof3cubes/SumOf3CubesStudio_v8_13_31_WINDOWS_SQLITE_PARITY_TEST_FIX_SOURCE/SumOf3CubesViewer/build-win32/RelWithDebInfo/sum3_slice_stats.exe")
  endif()
endif()

if(CMAKE_INSTALL_COMPONENT STREQUAL "Unspecified" OR NOT CMAKE_INSTALL_COMPONENT)
  if(CMAKE_INSTALL_CONFIG_NAME MATCHES "^([Dd][Ee][Bb][Uu][Gg])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/." TYPE EXECUTABLE FILES "C:/Users/Limited/Desktop/AI Projects/Pottus sumof3cubes/SumOf3CubesStudio_v8_13_31_WINDOWS_SQLITE_PARITY_TEST_FIX_SOURCE/SumOf3CubesViewer/build-win32/Debug/sum3_scanner_ui.exe")
  elseif(CMAKE_INSTALL_CONFIG_NAME MATCHES "^([Rr][Ee][Ll][Ee][Aa][Ss][Ee])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/." TYPE EXECUTABLE FILES "C:/Users/Limited/Desktop/AI Projects/Pottus sumof3cubes/SumOf3CubesStudio_v8_13_31_WINDOWS_SQLITE_PARITY_TEST_FIX_SOURCE/SumOf3CubesViewer/build-win32/Release/sum3_scanner_ui.exe")
  elseif(CMAKE_INSTALL_CONFIG_NAME MATCHES "^([Mm][Ii][Nn][Ss][Ii][Zz][Ee][Rr][Ee][Ll])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/." TYPE EXECUTABLE FILES "C:/Users/Limited/Desktop/AI Projects/Pottus sumof3cubes/SumOf3CubesStudio_v8_13_31_WINDOWS_SQLITE_PARITY_TEST_FIX_SOURCE/SumOf3CubesViewer/build-win32/MinSizeRel/sum3_scanner_ui.exe")
  elseif(CMAKE_INSTALL_CONFIG_NAME MATCHES "^([Rr][Ee][Ll][Ww][Ii][Tt][Hh][Dd][Ee][Bb][Ii][Nn][Ff][Oo])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/." TYPE EXECUTABLE FILES "C:/Users/Limited/Desktop/AI Projects/Pottus sumof3cubes/SumOf3CubesStudio_v8_13_31_WINDOWS_SQLITE_PARITY_TEST_FIX_SOURCE/SumOf3CubesViewer/build-win32/RelWithDebInfo/sum3_scanner_ui.exe")
  endif()
endif()

if(CMAKE_INSTALL_COMPONENT STREQUAL "Unspecified" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/." TYPE FILE FILES
    "C:/Users/Limited/Desktop/AI Projects/Pottus sumof3cubes/SumOf3CubesStudio_v8_13_31_WINDOWS_SQLITE_PARITY_TEST_FIX_SOURCE/SumOf3CubesViewer/RUN_PORTABLE_WINDOWS.cmd"
    "C:/Users/Limited/Desktop/AI Projects/Pottus sumof3cubes/SumOf3CubesStudio_v8_13_31_WINDOWS_SQLITE_PARITY_TEST_FIX_SOURCE/SumOf3CubesViewer/RUN_LEGACY_ORIGINAL_PYTHON.cmd"
    )
endif()

if(CMAKE_INSTALL_COMPONENT STREQUAL "Unspecified" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/legacy" TYPE DIRECTORY FILES "C:/Users/Limited/Desktop/AI Projects/Pottus sumof3cubes/SumOf3CubesStudio_v8_13_31_WINDOWS_SQLITE_PARITY_TEST_FIX_SOURCE/SumOf3CubesViewer/legacy/")
endif()

if(CMAKE_INSTALL_COMPONENT STREQUAL "Unspecified" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/." TYPE FILE FILES
    "C:/Users/Limited/Desktop/AI Projects/Pottus sumof3cubes/SumOf3CubesStudio_v8_13_31_WINDOWS_SQLITE_PARITY_TEST_FIX_SOURCE/SumOf3CubesViewer/USER_MANUAL.pdf"
    "C:/Users/Limited/Desktop/AI Projects/Pottus sumof3cubes/SumOf3CubesStudio_v8_13_31_WINDOWS_SQLITE_PARITY_TEST_FIX_SOURCE/SumOf3CubesViewer/START_HERE.md"
    "C:/Users/Limited/Desktop/AI Projects/Pottus sumof3cubes/SumOf3CubesStudio_v8_13_31_WINDOWS_SQLITE_PARITY_TEST_FIX_SOURCE/SumOf3CubesViewer/README.md"
    "C:/Users/Limited/Desktop/AI Projects/Pottus sumof3cubes/SumOf3CubesStudio_v8_13_31_WINDOWS_SQLITE_PARITY_TEST_FIX_SOURCE/SumOf3CubesViewer/PYTHON_VS_SCIENTIFIC_EXPLAINED.md"
    "C:/Users/Limited/Desktop/AI Projects/Pottus sumof3cubes/SumOf3CubesStudio_v8_13_31_WINDOWS_SQLITE_PARITY_TEST_FIX_SOURCE/SumOf3CubesViewer/LEGACY_ORIGINAL.md"
    "C:/Users/Limited/Desktop/AI Projects/Pottus sumof3cubes/SumOf3CubesStudio_v8_13_31_WINDOWS_SQLITE_PARITY_TEST_FIX_SOURCE/SumOf3CubesViewer/SCIENCE_METHODS.md"
    "C:/Users/Limited/Desktop/AI Projects/Pottus sumof3cubes/SumOf3CubesStudio_v8_13_31_WINDOWS_SQLITE_PARITY_TEST_FIX_SOURCE/SumOf3CubesViewer/CANCELLATION_VIEW.md"
    "C:/Users/Limited/Desktop/AI Projects/Pottus sumof3cubes/SumOf3CubesStudio_v8_13_31_WINDOWS_SQLITE_PARITY_TEST_FIX_SOURCE/SumOf3CubesViewer/MATHEMATICS_V812.md"
    "C:/Users/Limited/Desktop/AI Projects/Pottus sumof3cubes/SumOf3CubesStudio_v8_13_31_WINDOWS_SQLITE_PARITY_TEST_FIX_SOURCE/SumOf3CubesViewer/KNOWN_Z_REGRESSION.md"
    "C:/Users/Limited/Desktop/AI Projects/Pottus sumof3cubes/SumOf3CubesStudio_v8_13_31_WINDOWS_SQLITE_PARITY_TEST_FIX_SOURCE/SumOf3CubesViewer/PROVENANCE.md"
    )
endif()

if(CMAKE_INSTALL_COMPONENT STREQUAL "Unspecified" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/data" TYPE FILE FILES "C:/Users/Limited/Desktop/AI Projects/Pottus sumof3cubes/SumOf3CubesStudio_v8_13_31_WINDOWS_SQLITE_PARITY_TEST_FIX_SOURCE/SumOf3CubesViewer/data/examine.db")
endif()

if(CMAKE_INSTALL_COMPONENT STREQUAL "Unspecified" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/examples" TYPE DIRECTORY FILES "C:/Users/Limited/Desktop/AI Projects/Pottus sumof3cubes/SumOf3CubesStudio_v8_13_31_WINDOWS_SQLITE_PARITY_TEST_FIX_SOURCE/SumOf3CubesViewer/examples/")
endif()

string(REPLACE ";" "\n" CMAKE_INSTALL_MANIFEST_CONTENT
       "${CMAKE_INSTALL_MANIFEST_FILES}")
if(CMAKE_INSTALL_LOCAL_ONLY)
  file(WRITE "C:/Users/Limited/Desktop/AI Projects/Pottus sumof3cubes/SumOf3CubesStudio_v8_13_31_WINDOWS_SQLITE_PARITY_TEST_FIX_SOURCE/SumOf3CubesViewer/build-win32/install_local_manifest.txt"
     "${CMAKE_INSTALL_MANIFEST_CONTENT}")
endif()
if(CMAKE_INSTALL_COMPONENT)
  if(CMAKE_INSTALL_COMPONENT MATCHES "^[a-zA-Z0-9_.+-]+$")
    set(CMAKE_INSTALL_MANIFEST "install_manifest_${CMAKE_INSTALL_COMPONENT}.txt")
  else()
    string(MD5 CMAKE_INST_COMP_HASH "${CMAKE_INSTALL_COMPONENT}")
    set(CMAKE_INSTALL_MANIFEST "install_manifest_${CMAKE_INST_COMP_HASH}.txt")
    unset(CMAKE_INST_COMP_HASH)
  endif()
else()
  set(CMAKE_INSTALL_MANIFEST "install_manifest.txt")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  file(WRITE "C:/Users/Limited/Desktop/AI Projects/Pottus sumof3cubes/SumOf3CubesStudio_v8_13_31_WINDOWS_SQLITE_PARITY_TEST_FIX_SOURCE/SumOf3CubesViewer/build-win32/${CMAKE_INSTALL_MANIFEST}"
     "${CMAKE_INSTALL_MANIFEST_CONTENT}")
endif()
