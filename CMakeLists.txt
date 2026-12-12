cmake_minimum_required(VERSION 3.16)

project(Hawthorn
  VERSION 1.0.0
  DESCRIPTION "X11 mail client, modernized from PostOffice 0.7.3"
  LANGUAGES C CXX)

# Pre-release label ("-rc1", ...), empty for a final release. The full
# version (PO_VERSION, e.g. 1.0.0-rc1) is what the program, the man page and
# the release tag (v1.0.0-rc1) show; CMake's own version stays numeric.
set(PO_VERSION_SUFFIX "-rc10")
set(PO_VERSION "${PROJECT_VERSION}${PO_VERSION_SUFFIX}")

include(GNUInstallDirs)
# Documentation goes in share/doc/hawthorn.
set(PO_DOCDIR "${CMAKE_INSTALL_DATAROOTDIR}/doc/hawthorn" CACHE PATH "Where README.md and docs/ are installed")
# A build directory configured before the rename (1.0) still has the old
# default cached; move it to the new one (a path chosen by hand is kept).
if(PO_DOCDIR STREQUAL "${CMAKE_INSTALL_DATAROOTDIR}/doc/neo-postoffice")
  set(PO_DOCDIR "${CMAKE_INSTALL_DATAROOTDIR}/doc/hawthorn" CACHE PATH "Where README.md and docs/ are installed" FORCE)
endif()
if(IS_ABSOLUTE "${PO_DOCDIR}")
  set(PO_FULL_DOCDIR "${PO_DOCDIR}")
else()
  set(PO_FULL_DOCDIR "${CMAKE_INSTALL_PREFIX}/${PO_DOCDIR}")
endif()

set(WITH_POSTGRESQL AUTO CACHE STRING
    "PostgreSQL mail storage: AUTO (if libpq is found), ON or OFF")
set_property(CACHE WITH_POSTGRESQL PROPERTY STRINGS AUTO ON OFF)
option(PO_WARNINGS "Compile with -Wall -Wextra" ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

# ---------------------------------------------------------------------------
# Dependencies
# ---------------------------------------------------------------------------

set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)
find_package(X11 REQUIRED)

# FLTK 1.4: prefer fltk-config, fall back to FLTK's CMake package.
# (Debian 13's FLTKConfig.cmake is broken: it defines fltk::fluid twice and
# references a /usr/bin/fluid-shared that the package does not install, which
# is a fatal error even for find_package(... QUIET). fltk-config works.)
find_program(FLTK_CONFIG fltk-config)
if(NOT FLTK_CONFIG)
  find_package(FLTK 1.4 CONFIG REQUIRED)
  message(STATUS "Using FLTK ${FLTK_VERSION} (CMake package)")
  set(PO_FLTK_LIBS fltk::images fltk::fltk)
else()
  execute_process(COMMAND ${FLTK_CONFIG} --version
                  OUTPUT_VARIABLE PO_FLTK_VERSION OUTPUT_STRIP_TRAILING_WHITESPACE)
  if(PO_FLTK_VERSION VERSION_LESS 1.4)
    message(FATAL_ERROR "Hawthorn needs FLTK 1.4 or newer, but ${FLTK_CONFIG} is FLTK "
      "${PO_FLTK_VERSION}. Build FLTK 1.4 (see README.md) and point FLTK_CONFIG at its "
      "fltk-config, for example -DFLTK_CONFIG=/usr/local/fltk14/bin/fltk-config.")
  endif()
  execute_process(COMMAND ${FLTK_CONFIG} --use-images --cxxflags
                  OUTPUT_VARIABLE PO_FLTK_CXXFLAGS OUTPUT_STRIP_TRAILING_WHITESPACE)
  execute_process(COMMAND ${FLTK_CONFIG} --use-images --ldflags
                  OUTPUT_VARIABLE PO_FLTK_LDFLAGS OUTPUT_STRIP_TRAILING_WHITESPACE)
  separate_arguments(PO_FLTK_CXXFLAGS UNIX_COMMAND "${PO_FLTK_CXXFLAGS}")
  separate_arguments(PO_FLTK_LDFLAGS UNIX_COMMAND "${PO_FLTK_LDFLAGS}")
  add_library(po_fltk INTERFACE)
  target_compile_options(po_fltk INTERFACE ${PO_FLTK_CXXFLAGS})
  target_link_libraries(po_fltk INTERFACE ${PO_FLTK_LDFLAGS})

  # fltk-config names the libraries FLTK needs (-lX11, -lXft, -lpng, ...)
  # without saying where they are. On Linux they are in the default places;
  # on the BSDs they are in /usr/local/lib, /usr/pkg/lib or /usr/X11R7/lib,
  # which the linker and the run-time loader must be told (0.9.5).
  #
  # The X11 folder comes first: on NetBSD, pkgsrc's FLTK uses the base
  # system's Xft (/usr/X11R7/lib/libXft.so.3), not pkgsrc's libXft.so.2.
  # (Its packages also mix the base and pkgsrc fontconfig and FreeType, so
  # the linker warns that they "may conflict" whatever the order; that
  # comes from pkgsrc, not from Hawthorn.)
  get_filename_component(_po_x11_libdir "${X11_X11_LIB}" DIRECTORY)
  get_filename_component(_po_fltk_libdir "${FLTK_CONFIG}" DIRECTORY)
  get_filename_component(_po_fltk_libdir "${_po_fltk_libdir}/../lib" ABSOLUTE)
  set(PO_EXTRA_LIBDIRS "${_po_x11_libdir}" "${_po_fltk_libdir}")
  foreach(_po_prefix IN LISTS CMAKE_PREFIX_PATH)
    list(APPEND PO_EXTRA_LIBDIRS "${_po_prefix}/lib")
  endforeach()
  if(CMAKE_SYSTEM_NAME MATCHES "BSD|DragonFly")
    list(APPEND PO_EXTRA_LIBDIRS /usr/local/lib)
  endif()
  list(REMOVE_DUPLICATES PO_EXTRA_LIBDIRS)
  set(_po_libdirs)
  foreach(_po_dir IN LISTS PO_EXTRA_LIBDIRS)
    if(IS_DIRECTORY "${_po_dir}" AND NOT _po_dir IN_LIST CMAKE_CXX_IMPLICIT_LINK_DIRECTORIES
       AND NOT _po_dir MATCHES "^/(usr/)?lib(64|32)?(/.*-linux-gnu)?$")
      list(APPEND _po_libdirs "${_po_dir}")
    endif()
  endforeach()
  # Some fltk-config scripts name a library that is not installed (pkgsrc's
  # lists -lpng beside -lpng16, and only libpng16 exists): such flags are
  # left out.
  set(_po_hints ${_po_libdirs})
  foreach(_po_flag IN LISTS PO_FLTK_LDFLAGS)
    if(_po_flag MATCHES "^-L(.+)$")
      list(APPEND _po_hints "${CMAKE_MATCH_1}")
    endif()
  endforeach()
  set(_po_ldflags)
  foreach(_po_flag IN LISTS PO_FLTK_LDFLAGS)
    if(_po_flag MATCHES "^-l(.+)$")
      set(_po_name "${CMAKE_MATCH_1}")
      unset(_po_found CACHE)
      find_library(_po_found NAMES "${_po_name}" HINTS ${_po_hints})
      if(NOT _po_found)
        message(STATUS "fltk-config names ${_po_flag}, which is not installed: left out")
        continue()
      endif()
    endif()
    list(APPEND _po_ldflags "${_po_flag}")
  endforeach()
  unset(_po_found CACHE)
  set_property(TARGET po_fltk PROPERTY INTERFACE_LINK_LIBRARIES ${_po_ldflags})

  if(_po_libdirs)
    target_link_directories(po_fltk INTERFACE ${_po_libdirs})
    list(APPEND CMAKE_BUILD_RPATH ${_po_libdirs})
    list(APPEND CMAKE_INSTALL_RPATH ${_po_libdirs})
    message(STATUS "Library directories for FLTK's libraries: ${_po_libdirs}")
  endif()

  message(STATUS "Using FLTK ${PO_FLTK_VERSION} (${FLTK_CONFIG})")
  set(PO_FLTK_LIBS po_fltk)
endif()

# FLTK's header folders go before every other include folder. Other
# libraries' folders (gdbm, libetpan, iconv) are often /usr/local/include,
# where FreeBSD's fltk package puts FLTK 1.3's headers; CMake passes include
# folders before compile options, so those older headers were found first.
set(PO_FLTK_INCLUDE_DIRS "")
if(FLTK_CONFIG)
  foreach(_po_flag IN LISTS PO_FLTK_CXXFLAGS)
    if(_po_flag MATCHES "^-I(.+)$")
      list(APPEND PO_FLTK_INCLUDE_DIRS "${CMAKE_MATCH_1}")
    endif()
  endforeach()
else()
  get_target_property(_po_fltk_inc fltk::fltk INTERFACE_INCLUDE_DIRECTORIES)
  foreach(_po_dir IN LISTS _po_fltk_inc)
    if(_po_dir AND NOT _po_dir MATCHES "\\$<")
      list(APPEND PO_FLTK_INCLUDE_DIRS "${_po_dir}")
    endif()
  endforeach()
endif()
if(PO_FLTK_INCLUDE_DIRS)
  include_directories(BEFORE ${PO_FLTK_INCLUDE_DIRS})
endif()

# iconv is in the C library on Linux and the BSDs, but where GNU libiconv is
# also installed (FreeBSD ports often pull it in) its iconv.h, found in
# /usr/local/include, renames the functions to libiconv_*: then its library
# must be linked too. glibc systems have no separate libiconv.
find_library(PO_ICONV_LIBRARY NAMES iconv)
if(PO_ICONV_LIBRARY)
  message(STATUS "Linking ${PO_ICONV_LIBRARY} for iconv")
endif()

# OpenSSL (or LibreSSL on OpenBSD) for TLS to mail servers (Debian: libssl-dev)
find_package(OpenSSL 1.1 REQUIRED)

find_path(GDBM_INCLUDE_DIR gdbm.h REQUIRED)
find_library(GDBM_LIBRARY gdbm REQUIRED)

# PostgreSQL client library (Debian: libpq-dev)
set(PO_POSTGRESQL OFF)
if(NOT WITH_POSTGRESQL STREQUAL "OFF")
  find_path(PQ_INCLUDE_DIR libpq-fe.h PATH_SUFFIXES postgresql pgsql)
  find_library(PQ_LIBRARY pq)
  if(PQ_INCLUDE_DIR AND PQ_LIBRARY)
    set(PO_POSTGRESQL ON)
    message(STATUS "PostgreSQL support: enabled (${PQ_LIBRARY})")
  elseif(WITH_POSTGRESQL STREQUAL "ON")
    message(FATAL_ERROR "WITH_POSTGRESQL=ON but libpq was not found (install libpq-dev)")
  else()
    message(STATUS "PostgreSQL support: disabled (libpq not found; install libpq-dev)")
  endif()
endif()

# libetpan for IMAP (Debian: libetpan-dev; BSD ports: mail/libetpan).
# Without it IMAP mailboxes are shown as unavailable.
set(WITH_LIBETPAN "AUTO" CACHE STRING "IMAP support with libetpan: AUTO, ON or OFF")
set(PO_LIBETPAN OFF)
if(NOT WITH_LIBETPAN STREQUAL "OFF")
  find_package(PkgConfig QUIET)
  if(PkgConfig_FOUND)
    pkg_check_modules(LIBETPAN QUIET IMPORTED_TARGET libetpan>=1.9)
  endif()
  if(LIBETPAN_FOUND)
    set(PO_LIBETPAN ON)
    message(STATUS "IMAP support: enabled (libetpan ${LIBETPAN_VERSION})")
  elseif(WITH_LIBETPAN STREQUAL "ON")
    message(FATAL_ERROR "WITH_LIBETPAN=ON but libetpan was not found (install libetpan-dev)")
  else()
    message(WARNING "IMAP support: disabled, libetpan was not found. Install libetpan-dev "
                    "(Debian; mail/libetpan in the BSD ports) and pkg-config, then run cmake again.")
  endif()
else()
  message(STATUS "IMAP support: disabled (WITH_LIBETPAN=OFF)")
endif()

# ---------------------------------------------------------------------------
# Common compile settings
# ---------------------------------------------------------------------------

add_library(po_settings INTERFACE)
target_compile_definitions(po_settings INTERFACE _REENTRANT USE_GDBM)
if(PO_POSTGRESQL)
  target_compile_definitions(po_settings INTERFACE PO_HAVE_POSTGRESQL)
endif()
if(PO_LIBETPAN)
  target_compile_definitions(po_settings INTERFACE PO_HAVE_LIBETPAN)
endif()
if(PO_WARNINGS)
  target_compile_options(po_settings INTERFACE -Wall -Wextra)
endif()
# FLTK's headers include <X11/Xlib.h>; on the BSDs that is not in
# /usr/include, so every target gets X11's include directory.
target_link_libraries(po_settings INTERFACE ${PO_FLTK_LIBS} X11::X11)

# ---------------------------------------------------------------------------
# Bundled widget libraries
# ---------------------------------------------------------------------------

# Fl_Toggle_Tree (Maarten de Boer / James Dean Palmer)
add_library(toggletree STATIC
  src/toggletree/Fl_Toggle_Node.cxx
  src/toggletree/Fl_Toggle_Node_Base.cxx
  src/toggletree/Fl_Toggle_Tree.cxx
  src/toggletree/Fl_Toggle_Tree_Base.cxx)
target_include_directories(toggletree PUBLIC src/toggletree)
target_link_libraries(toggletree PRIVATE po_settings)

# Fl_Editor (Robert Kesterson): librcl text engine + librcledit widgets
file(GLOB RCL_SOURCES CONFIGURE_DEPENDS
  src/fl_editor/librcl/src/editor/*.cpp
  src/fl_editor/librcl/src/misc/*.cpp
  src/fl_editor/librcl/src/string/*.cpp)
add_library(rcl STATIC ${RCL_SOURCES})
target_include_directories(rcl PUBLIC src/fl_editor/include)
target_link_libraries(rcl PRIVATE po_settings)

add_library(rcledit STATIC
  src/fl_editor/librcledit/src/Fl_Editor.cxx
  src/fl_editor/librcledit/src/Fl_FancyEditor.cxx
  src/fl_editor/librcledit/src/Fl_FancyMultiEditor.cxx
  src/fl_editor/librcledit/src/Fl_MultiEditor.cxx
  src/fl_editor/librcledit/src/Fl_ProgressBox.cxx
  src/fl_editor/librcledit/src/Fl_StatusPanel.cxx)
target_link_libraries(rcledit PUBLIC rcl PRIVATE po_settings)

# ---------------------------------------------------------------------------
# Hawthorn (the sources keep their original folder, src/postoffice)
# ---------------------------------------------------------------------------

string(TIMESTAMP PO_BUILD_DATE "%Y%m%d")
string(TIMESTAMP PO_BUILD_TIMESTAMP "%Y/%m/%d")
set(PO_ARCH "${CMAKE_SYSTEM_NAME}-${CMAKE_SYSTEM_PROCESSOR}-${CMAKE_CXX_COMPILER_ID}${CMAKE_CXX_COMPILER_VERSION}")
string(TOUPPER "${CMAKE_BUILD_TYPE}" _bt)
set(PO_CXXFLAGS "${CMAKE_CXX_FLAGS} ${CMAKE_CXX_FLAGS_${_bt}}")
string(STRIP "${PO_CXXFLAGS}" PO_CXXFLAGS)
configure_file(src/postoffice/version.h.in ${CMAKE_CURRENT_BINARY_DIR}/generated/version.h @ONLY)

set(PO_GUI_SOURCES
  composer.cpp filereq.cpp filereq-main.cpp helpdesk.cpp helpdesk-main.cpp
  ht.cpp iconbrowser.cpp initexitthread.cpp listviewtree.cpp maccheck.cpp
  mailboxtree.cpp attachments.cpp flowed.cpp redirect.cpp print.cpp search.cpp addrbook.cpp addrwin.cpp prefsave.cpp migrate.cpp mdi.cpp prefpanel.cpp style.cpp)

set(PO_BACKEND_SOURCES
  base64.cpp btree.cpp buffer.cpp ccache.cpp checksum.cpp chop.cpp
  debug.cpp eaddr.cpp encode.cpp envelope.cpp folderxpm.cpp
  formatter.cpp gdbmstorage.cpp gdbmtools.cpp itc.cpp
  mailbox.cpp mailerthread.cpp mailmessage.cpp mailstorage.cpp mailview.cpp
  localmailhandler.cpp mailhandler.cpp maildirhandler.cpp netstream.cpp certstore.cpp sendpipe.cpp mhhandler.cpp mailheaders.cpp mboxhandler.cpp mboxstorage.cpp
  podb.cpp podb_pgsql.cpp pgstorage.cpp
  imap4handler.cpp outboxhandler.cpp pop3handler.cpp posixthread.cpp prefjournal.cpp prefs.cpp
  reg.cpp scheduler.cpp semaphore.cpp smtpclient.cpp status.cpp storagelist.cpp
  strdupp.cpp stringtoken.cpp substr.cpp tolower.cpp usleep.cpp var.cpp
  var2.cpp version.cpp wizard.cpp wordlist.cpp searchcore.cpp htmltext.cpp)

list(TRANSFORM PO_GUI_SOURCES PREPEND src/postoffice/)
list(TRANSFORM PO_BACKEND_SOURCES PREPEND src/postoffice/)

add_executable(hawthorn ${PO_GUI_SOURCES} ${PO_BACKEND_SOURCES})
target_include_directories(hawthorn PRIVATE
  include
  src/postoffice
  ${CMAKE_CURRENT_BINARY_DIR}/generated
  ${GDBM_INCLUDE_DIR})
target_link_libraries(hawthorn PRIVATE
  po_settings toggletree rcledit
  ${GDBM_LIBRARY} OpenSSL::SSL OpenSSL::Crypto X11::X11 X11::Xext Threads::Threads ${CMAKE_DL_LIBS} m)
if(PO_ICONV_LIBRARY)
  target_link_libraries(hawthorn PRIVATE ${PO_ICONV_LIBRARY})
endif()
if(PO_POSTGRESQL)
  target_include_directories(hawthorn PRIVATE ${PQ_INCLUDE_DIR})
  target_link_libraries(hawthorn PRIVATE ${PQ_LIBRARY})
endif()
if(PO_LIBETPAN)
  target_link_libraries(hawthorn PRIVATE PkgConfig::LIBETPAN)
endif()

# Check that the FLTK headers the compiler will really use, searched in the
# same order as in the build, are FLTK 1.4 or newer. If an older FLTK is
# installed too (FreeBSD's fltk package is 1.3), its headers can be found
# first, and every FLTK source file then fails with errors that do not say
# why.
set(_po_check_dirs ${PO_FLTK_INCLUDE_DIRS} ${GDBM_INCLUDE_DIR})
if(PO_POSTGRESQL)
  list(APPEND _po_check_dirs ${PQ_INCLUDE_DIR})
endif()
if(PO_LIBETPAN)
  list(APPEND _po_check_dirs ${LIBETPAN_INCLUDE_DIRS})
endif()
include(CheckCXXSourceCompiles)
set(CMAKE_REQUIRED_INCLUDES ${_po_check_dirs})
set(CMAKE_REQUIRED_QUIET ON)
check_cxx_source_compiles("
#include <FL/Enumerations.H>
#if !defined(FL_MAJOR_VERSION) || (FL_MAJOR_VERSION * 100 + FL_MINOR_VERSION) < 104
#error FLTK older than 1.4
#endif
int main () { return 0; }" PO_FLTK_HEADERS_OK)
unset(CMAKE_REQUIRED_INCLUDES)
unset(CMAKE_REQUIRED_QUIET)
if(NOT PO_FLTK_HEADERS_OK)
  # Name the folder whose headers are found first, and their version.
  set(_po_found "")
  foreach(_po_dir IN LISTS _po_check_dirs CMAKE_CXX_IMPLICIT_INCLUDE_DIRECTORIES)
    if(NOT _po_found AND EXISTS "${_po_dir}/FL/Enumerations.H")
      file(STRINGS "${_po_dir}/FL/Enumerations.H" _po_ver
           REGEX "^#define FL_(MAJOR|MINOR|PATCH)_VERSION[ \t]+[0-9]+")
      string(REGEX REPLACE "#define FL_[A-Z]+_VERSION[ \t]+" "" _po_ver "${_po_ver}")
      string(REPLACE ";" "." _po_ver "${_po_ver}")
      set(_po_found "FLTK ${_po_ver} headers in ${_po_dir}")
    endif()
  endforeach()
  if(NOT _po_found)
    set(_po_found "no FLTK headers the compiler can use")
  endif()
  unset(PO_FLTK_HEADERS_OK CACHE)
  message(FATAL_ERROR
    "Hawthorn needs FLTK 1.4 or newer, but the compiler finds ${_po_found}.\n"
    "An older FLTK is probably installed besides FLTK 1.4 (FreeBSD's fltk "
    "package is FLTK 1.3). Remove it (FreeBSD: pkg delete fltk; check first "
    "with pkg info -r fltk that nothing needs it), or point FLTK_CONFIG at "
    "FLTK 1.4's fltk-config. See \"Building and installing\" in README.md.")
endif()

# ---------------------------------------------------------------------------
# Installing (0.9.5): the program, its man page, the desktop menu entry and
# icon, and the documentation. DESTDIR works for packages:
#   DESTDIR=/tmp/pkg cmake --install build
# ---------------------------------------------------------------------------

install(TARGETS hawthorn RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

# The program was called postoffice before 1.0: that name stays as a link to
# hawthorn (and its man page to hawthorn's) for a while, for scripts, menus
# and habits. The links are in the install manifest, so uninstall removes
# them too.
install(CODE "set(po_bindir \"${CMAKE_INSTALL_BINDIR}\")
set(po_man1dir \"${CMAKE_INSTALL_MANDIR}/man1\")")
install(CODE [[
  foreach(link "${po_bindir}/postoffice|hawthorn"
               "${po_man1dir}/postoffice.1|hawthorn.1")
    string(REPLACE "|" ";" parts "${link}")
    list(GET parts 0 path)
    list(GET parts 1 target)
    if(NOT IS_ABSOLUTE "${path}")
      set(path "${CMAKE_INSTALL_PREFIX}/${path}")
    endif()
    set(dest "$ENV{DESTDIR}${path}")
    message(STATUS "Installing: ${dest} -> ${target}")
    get_filename_component(dir "${dest}" DIRECTORY)
    file(MAKE_DIRECTORY "${dir}")
    file(REMOVE "${dest}")
    file(CREATE_LINK "${target}" "${dest}" SYMBOLIC)
    list(APPEND CMAKE_INSTALL_MANIFEST_FILES "${path}")
  endforeach()
]])

# The date in the man page is the build date (SOURCE_DATE_EPOCH is honoured
# for reproducible builds).
string(TIMESTAMP PO_MAN_DATE "%Y-%m-%d")
configure_file(data/hawthorn.1 ${CMAKE_CURRENT_BINARY_DIR}/hawthorn.1 @ONLY)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/hawthorn.1 DESTINATION ${CMAKE_INSTALL_MANDIR}/man1)

install(FILES data/hawthorn.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES data/hawthorn.svg
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
foreach(size 16 22 24 32 48 64 128 256)
  install(FILES data/icons/hawthorn-${size}.png
          DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/${size}x${size}/apps
          RENAME hawthorn.png)
endforeach()

# Files a 0.9.5 install (Neo-PostOffice) put in the same prefix under the old
# names: removed, so the menu does not show the program twice. (The old
# bin/postoffice and postoffice.1 are replaced by the links above.)
install(CODE "set(po_datadir \"${CMAKE_INSTALL_DATADIR}\")")
install(CODE [[
  if(IS_ABSOLUTE "${po_datadir}")
    set(share "$ENV{DESTDIR}${po_datadir}")
  else()
    set(share "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/${po_datadir}")
  endif()
  set(old "${share}/applications/neo-postoffice.desktop"
          "${share}/icons/hicolor/scalable/apps/neo-postoffice.svg")
  foreach(size 16 22 24 32 48 64 128 256)
    list(APPEND old "${share}/icons/hicolor/${size}x${size}/apps/neo-postoffice.png")
  endforeach()
  foreach(f README.md LICENSE imap.md maildir.md mh.md smtp.md postgresql-storage.sql)
    list(APPEND old "${share}/doc/neo-postoffice/${f}")
  endforeach()
  foreach(f IN LISTS old)
    if(EXISTS "${f}" OR IS_SYMLINK "${f}")
      message(STATUS "Removing the 0.9.5 file ${f}")
      file(REMOVE "${f}")
    endif()
  endforeach()
  if(IS_DIRECTORY "${share}/doc/neo-postoffice")
    file(GLOB left "${share}/doc/neo-postoffice/*")
    if(NOT left)
      file(REMOVE_RECURSE "${share}/doc/neo-postoffice")
    endif()
  endif()
]])

install(FILES README.md LICENSE DESTINATION ${PO_DOCDIR})
install(DIRECTORY docs/ DESTINATION ${PO_DOCDIR})

# Uninstalling (1.0): removes every file listed in install_manifest.txt,
# which cmake --install writes in the build directory, and the empty
# documentation folder:
#   sudo cmake --build build --target uninstall
configure_file(cmake/uninstall.cmake.in ${CMAKE_CURRENT_BINARY_DIR}/cmake_uninstall.cmake @ONLY)
if(NOT TARGET uninstall)
  add_custom_target(uninstall
    COMMAND ${CMAKE_COMMAND} -P ${CMAKE_CURRENT_BINARY_DIR}/cmake_uninstall.cmake
    COMMENT "Uninstalling Hawthorn"
    VERBATIM)
endif()

