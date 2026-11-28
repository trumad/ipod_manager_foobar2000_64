cmake_minimum_required(VERSION 3.25)

# CMake build of iPod manager (foo_dop).
#
# This build is intended for cross-compiling with clang-cl and an xwin splat of
# the MSVC CRT and Windows SDK (see build-support/clang-cl-xwin.cmake and
# README.md). Source lists and preprocessor definitions mirror the Visual
# Studio project files of each project.

project(ipod_manager LANGUAGES C CXX RC)

if(NOT CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
  message(FATAL_ERROR "This build requires an MSVC-compatible compiler (e.g. clang-cl)")
endif()

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

if(CMAKE_SIZEOF_VOID_P EQUAL 8)
  set(IPOD_MANAGER_ARCH x64)
  set(IPOD_MANAGER_SHARED_LIB "${CMAKE_CURRENT_SOURCE_DIR}/foobar2000/shared/shared-x64.lib")
else()
  set(IPOD_MANAGER_ARCH x86)
  set(IPOD_MANAGER_SHARED_LIB "${CMAKE_CURRENT_SOURCE_DIR}/foobar2000/shared/shared-Win32.lib")
endif()
message(STATUS "Target architecture: ${IPOD_MANAGER_ARCH}")

set(GSL_INCLUDE_DIR "" CACHE PATH "Directory containing gsl/gsl (Microsoft GSL)")
set(WIL_INCLUDE_DIR "" CACHE PATH "Directory containing wil/resource.h (Microsoft WIL)")
set(RANGE_V3_INCLUDE_DIR "" CACHE PATH "Directory containing range/v3/all.hpp (range-v3)")
option(IPOD_MANAGER_TRUNCATION_WARNINGS
  "Enable 64-bit truncation and pointer/integer cast warnings for foo_dop and dop-sdk" OFF)

foreach(_dep_check IN ITEMS "GSL_INCLUDE_DIR;gsl/gsl" "WIL_INCLUDE_DIR;wil/resource.h" "RANGE_V3_INCLUDE_DIR;range/v3/all.hpp")
  list(GET _dep_check 0 _dep_var)
  list(GET _dep_check 1 _dep_file)
  if(NOT EXISTS "${${_dep_var}}/${_dep_file}")
    message(FATAL_ERROR "${_dep_var} must be set to a directory containing ${_dep_file}")
  endif()
endforeach()

# Use only the preprocessor definitions from the Visual Studio projects (CMake
# adds /DWIN32 /D_WINDOWS by default).
foreach(_lang C CXX)
  string(REPLACE "/DWIN32 /D_WINDOWS" "" CMAKE_${_lang}_FLAGS "${CMAKE_${_lang}_FLAGS}")
endforeach()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_MSVC_RUNTIME_LIBRARY MultiThreaded)
set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT Embedded)

set(ROOT "${CMAKE_CURRENT_SOURCE_DIR}")

# Keep build machine paths out of the binaries (__FILE__ strings in asserts and
# debug info) so release builds don't leak the source or toolchain locations.
add_compile_options("/clang:-ffile-prefix-map=${ROOT}=.")
if(XWIN_DIR)
  add_compile_options("/clang:-ffile-prefix-map=${XWIN_DIR}=/xwin")
endif()

function(ipod_manager_add_static_library name source_dir)
  cmake_parse_arguments(ARG "" "" "SOURCES;DEFINITIONS;INCLUDE_DIRECTORIES;OPTIONS" ${ARGN})
  list(TRANSFORM ARG_SOURCES PREPEND "${source_dir}/")
  add_library(${name} STATIC ${ARG_SOURCES})
  target_compile_definitions(${name} PRIVATE ${ARG_DEFINITIONS})
  target_include_directories(${name} PRIVATE ${ARG_INCLUDE_DIRECTORIES})
  target_compile_options(${name} PRIVATE ${ARG_OPTIONS})
endfunction()

set(EXTERNAL_INCLUDE_DIRECTORIES "${GSL_INCLUDE_DIR}" "${WIL_INCLUDE_DIR}" "${RANGE_V3_INCLUDE_DIR}")
# The foobar2000 SDK headers include e.g. <pfc/map.h>, so anything including
# them needs the same include directories as the SDK projects (..;..\..).
set(SDK_INCLUDE_DIRECTORIES "${ROOT}/foobar2000" "${ROOT}")

# Compiler options shared by the foobar2000 SDK and helper library projects
# (RuntimeTypeInfo=false, BufferSecurityCheck=false).
set(SDK_OPTIONS /GR- /GS-)

# pfc (pfc/pfc.vcxproj)
ipod_manager_add_static_library(pfc "${ROOT}/pfc"
  SOURCES
    audio_math.cpp audio_sample.cpp base64.cpp bigmem.cpp bit_array.cpp
    bsearch.cpp charDownConvert.cpp cpuid.cpp crashWithMessage.cpp
    filehandle.cpp filetimetools.cpp guid.cpp other.cpp pathUtils.cpp
    printf.cpp selftest.cpp SmartStrStr.cpp sort.cpp splitString2.cpp
    stdafx.cpp string-compare.cpp string-conv-lite.cpp string-lite.cpp
    string_base.cpp string_conv.cpp threads.cpp timers.cpp
    unicode-normalize.cpp utf8.cpp wildcard.cpp win-objects.cpp
  DEFINITIONS NDEBUG _UNICODE UNICODE
  OPTIONS ${SDK_OPTIONS})

# foobar2000 SDK (foobar2000/SDK/foobar2000_SDK.vcxproj)
ipod_manager_add_static_library(foobar2000_SDK "${ROOT}/foobar2000/SDK"
  SOURCES
    abort_callback.cpp advconfig.cpp album_art.cpp app_close_blocker.cpp
    audio_chunk.cpp audio_chunk_channel_config.cpp cfg_var.cpp
    cfg_var_legacy.cpp chapterizer.cpp commandline.cpp commonObjects.cpp
    completion_notify.cpp componentversion.cpp configStore.cpp
    config_io_callback.cpp config_object.cpp console.cpp dsp.cpp
    dsp_manager.cpp file_cached_impl.cpp file_info.cpp
    file_info_const_impl.cpp file_info_impl.cpp file_info_merge.cpp
    file_operation_callback.cpp filesystem.cpp filesystem_helper.cpp
    foosort.cpp fsItem.cpp guids.cpp hasher_md5.cpp image.cpp input.cpp
    input_file_type.cpp link_resolver.cpp mainmenu.cpp
    main_thread_callback.cpp mem_block_container.cpp menu_helpers.cpp
    menu_item.cpp menu_manager.cpp metadb.cpp metadb_handle.cpp
    metadb_handle_list.cpp output.cpp packet_decoder.cpp
    playable_location.cpp playback_control.cpp playlist.cpp
    playlist_loader.cpp popup_message.cpp preferences_page.cpp
    replaygain.cpp replaygain_info.cpp service.cpp stdafx.cpp
    tag_processor.cpp tag_processor_id3v2.cpp threaded_process.cpp
    titleformat.cpp track_property.cpp ui.cpp ui_element.cpp utility.cpp
  DEFINITIONS NDEBUG _UNICODE UNICODE
  INCLUDE_DIRECTORIES ${SDK_INCLUDE_DIRECTORIES}
  OPTIONS ${SDK_OPTIONS})

# foobar2000 component client
# (foobar2000/foobar2000_component_client/foobar2000_component_client.vcxproj)
ipod_manager_add_static_library(foobar2000_component_client "${ROOT}/foobar2000/foobar2000_component_client"
  SOURCES component_client.cpp
  DEFINITIONS NDEBUG _UNICODE UNICODE
  INCLUDE_DIRECTORIES ${SDK_INCLUDE_DIRECTORIES}
  OPTIONS ${SDK_OPTIONS})

# ui_helpers (ui_helpers/ui_helpers.vcxproj)
ipod_manager_add_static_library(ui_helpers "${ROOT}/ui_helpers"
  SOURCES
    container_window.cpp dialog.cpp dpi.cpp drag_image.cpp gdi.cpp
    list_view/list_view_columns.cpp list_view/list_view_drag_image.cpp
    list_view/list_view_header.cpp list_view/list_view_hittest.cpp
    list_view/list_view_inline_edit.cpp list_view/list_view_item_state.cpp
    list_view/list_view_items.cpp list_view/list_view_keyboard.cpp
    list_view/list_view_misc.cpp list_view/list_view_msgproc.cpp
    list_view/list_view_renderer.cpp list_view/list_view_scroll.cpp
    list_view/list_view_search.cpp list_view/list_view_tooltip.cpp
    literals.cpp ole.cpp ole/data_object.cpp ole/enum_format_etc.cpp
    message_hook.cpp solid_fill.cpp stdafx.cpp text_drawing.cpp
    trackbar.cpp trackbar_base.cpp win32_helpers.cpp
  DEFINITIONS WIN32 NOMINMAX NDEBUG _LIB WIN32_WINNT=0x0600 _UNICODE UNICODE
  INCLUDE_DIRECTORIES ${EXTERNAL_INCLUDE_DIRECTORIES}
  OPTIONS ${SDK_OPTIONS})

# mmh (mmh/mmh.vcxproj)
ipod_manager_add_static_library(mmh "${ROOT}/mmh"
  SOURCES sha1.cpp osversion.cpp string.cpp stdafx.cpp
  DEFINITIONS WIN32 NOMINMAX NDEBUG _LIB _WIN32_WINNT=0x5000 _UNICODE UNICODE
  INCLUDE_DIRECTORIES ${EXTERNAL_INCLUDE_DIRECTORIES}
  OPTIONS ${SDK_OPTIONS})

# fbh (fbh/fbh.vcxproj)
ipod_manager_add_static_library(fbh "${ROOT}/fbh"
  SOURCES fcl.cpp info_box.cpp initquit.cpp library.cpp low_level_hook.cpp stdafx.cpp
  DEFINITIONS WIN32 NOMINMAX NDEBUG _LIB _WIN32_WINNT=0x5000 _UNICODE UNICODE
  INCLUDE_DIRECTORIES ${SDK_INCLUDE_DIRECTORIES} ${EXTERNAL_INCLUDE_DIRECTORIES}
  OPTIONS ${SDK_OPTIONS})

# Columns UI SDK (columns_ui-sdk/columns_ui-sdk.vcxproj)
ipod_manager_add_static_library(columns_ui-sdk "${ROOT}/columns_ui-sdk"
  SOURCES win32_helpers.cpp window_helper.cpp columns_ui.cpp ui_extension.cpp container_window_v3.cpp
  DEFINITIONS WIN32 NOMINMAX NDEBUG _WINDOWS _UNICODE UNICODE
  INCLUDE_DIRECTORIES "${ROOT}" ${EXTERNAL_INCLUDE_DIRECTORIES}
  OPTIONS ${SDK_OPTIONS})

# SQLite (sqlite/sqlite.vcxproj, Release configuration)
ipod_manager_add_static_library(sqlite "${ROOT}/sqlite"
  SOURCES sqlite3.c
  DEFINITIONS SQLITE_TEMP_STORE=2 _UNICODE UNICODE)

# zlib (zlib-1.2.5/contrib/vstudio/vc15/zlibstat.vcxproj, ReleaseWithoutAsm
# configuration, i.e. C sources only)
ipod_manager_add_static_library(zlibstat "${ROOT}/zlib-1.2.5"
  SOURCES
    adler32.c compress.c crc32.c deflate.c gzclose.c gzlib.c gzread.c
    gzwrite.c infback.c inffast.c inflate.c inftrees.c trees.c uncompr.c
    zutil.c contrib/minizip/ioapi.c contrib/minizip/unzip.c
    contrib/minizip/zip.c
  DEFINITIONS WIN32 _CRT_NONSTDC_NO_DEPRECATE _CRT_SECURE_NO_DEPRECATE _CRT_NONSTDC_NO_WARNINGS
  INCLUDE_DIRECTORIES "${ROOT}/zlib-1.2.5"
  OPTIONS /GS-)

if(IPOD_MANAGER_TRUNCATION_WARNINGS)
  set(TRUNCATION_WARNING_OPTIONS
    -Wshorten-64-to-32 -Wpointer-to-int-cast -Wint-to-pointer-cast -Wvoid-pointer-to-int-cast)
else()
  set(TRUNCATION_WARNING_OPTIONS)
endif()

# iPod manager SDK (dop-sdk/dop-sdk.vcxproj)
ipod_manager_add_static_library(dop-sdk "${ROOT}/dop-sdk"
  SOURCES device_identifiers.cpp ipod_manager.cpp playback_data.cpp stdafx.cpp
  DEFINITIONS WIN32 NDEBUG _WINDOWS _UNICODE UNICODE
  INCLUDE_DIRECTORIES ${SDK_INCLUDE_DIRECTORIES} ${EXTERNAL_INCLUDE_DIRECTORIES}
  OPTIONS /GR- ${TRUNCATION_WARNING_OPTIONS})

# iPod manager (foo_dop/foo_dop.vcxproj)
set(FOO_DOP_SOURCES
  api.cpp browse.cpp cfobject.cpp config.cpp config_behaviour.cpp
  config_conversion.cpp config_database.cpp config_features.cpp
  config_ios.cpp context_menu.cpp device_info.cpp file_adder.cpp
  file_adder_conversion.cpp file_adder_conversion_manager.cpp
  file_adder_helpers.cpp file_remover.cpp gapless.cpp gapless_scanner.cpp
  helpers.cpp ipod_manager.cpp ipod_scanner.cpp item_properties.cpp
  itunesdb.cpp itunesdb_helpers.cpp itunesdb_mappings.cpp
  itunesdb_playlist.cpp itunesdb_track.cpp load_to_playlist.cpp lock.cpp
  main_menu.cpp mobile_device_cfobject.cpp mobile_device_filesystem.cpp
  mobile_device_syslog_relay.cpp mobile_device_v2.cpp mp3.cpp mp4.cpp
  panel.cpp photodb.cpp photo_browser.cpp plist.cpp prepare.cpp reader.cpp
  reader_albumlist.cpp reader_artistlist.cpp reader_cache.cpp
  reader_dopdb.cpp reader_playcounts.cpp reader_playlists.cpp
  reader_purchases.cpp remove_files.cpp results.cpp send_files.cpp
  shell.cpp smart_playlist_editor.cpp smart_playlist_processor.cpp
  speech.cpp sqlite.cpp stdafx.cpp sync.cpp vendored/container_window_v2.cpp
  vendored/file_move_helper.cpp vendored/mp3_utils.cpp video_tagger.cpp
  video_thumbnailer.cpp wine_support.cpp writer.cpp writer_dopdb.cpp writer_itunesdb.cpp
  writer_itunessd.cpp writer_sqlite.cpp zlib.cpp foo_dop.rc)
list(TRANSFORM FOO_DOP_SOURCES PREPEND "${ROOT}/foo_dop/")

add_library(foo_dop SHARED ${FOO_DOP_SOURCES})
set_target_properties(foo_dop PROPERTIES DEFINE_SYMBOL "")
# _WINDLL is defined by Visual Studio for DLL projects.
target_compile_definitions(foo_dop PRIVATE WIN32 NDEBUG _WINDOWS _USRDLL _WINDLL _UNICODE UNICODE)
target_include_directories(foo_dop PRIVATE ${SDK_INCLUDE_DIRECTORIES} ${EXTERNAL_INCLUDE_DIRECTORIES})
# These include "stdafx.h", which MSVC resolves via the precompiled header.
set_source_files_properties(
  "${ROOT}/foo_dop/vendored/container_window_v2.cpp"
  "${ROOT}/foo_dop/vendored/file_move_helper.cpp"
  "${ROOT}/foo_dop/vendored/mp3_utils.cpp"
  PROPERTIES INCLUDE_DIRECTORIES "${ROOT}/foo_dop")
target_compile_options(foo_dop PRIVATE
  # MSVC only warns about narrowing conversions in aggregate initialisation
  "$<$<COMPILE_LANGUAGE:CXX>:/GR-;-Wno-error=c++11-narrowing;${TRUNCATION_WARNING_OPTIONS}>"
  # EnableEnhancedInstructionSet=NoExtensions (x86 only)
  "$<$<AND:$<COMPILE_LANGUAGE:CXX>,$<STREQUAL:${IPOD_MANAGER_ARCH},x86>>:/arch:IA32>")

target_link_libraries(foo_dop PRIVATE
  dop-sdk columns_ui-sdk fbh ui_helpers mmh foobar2000_component_client
  foobar2000_SDK pfc sqlite zlibstat
  "${IPOD_MANAGER_SHARED_LIB}"
  comctl32 setupapi gdiplus uxtheme ws2_32 shell32 shlwapi strmiids quartz
  usp10 mfuuid windowscodecs)

if(IPOD_MANAGER_ARCH STREQUAL "x86")
  # Import library for the closed-source 32-bit iTunesCrypt.dll (database
  # signing). There is no 64-bit version, see foo_dop/writer_itunesdb.cpp.
  target_link_libraries(foo_dop PRIVATE "${ROOT}/MobileDeviceSign/iTunesCrypt.lib")
endif()

# /PDBALTPATH stops the DLL recording the absolute path of the build's PDB.
target_link_options(foo_dop PRIVATE /DEBUG /OPT:REF /OPT:ICF /SUBSYSTEM:WINDOWS /PDBALTPATH:foo_dop.pdb)
