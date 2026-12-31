cmake_minimum_required(VERSION 3.20)
set(NAME "EngineFixes" CACHE STRING "")
set(VERSION 7.23.0 CACHE STRING "")

# ---- Options ----
option(COPY_BUILD "Copy the build output to the Skyrim directory." TRUE)

# ---- Cache build vars ----
macro(set_from_environment VARIABLE)
    if(NOT DEFINED ${VARIABLE} AND DEFINED ENV{${VARIABLE}})
        set(${VARIABLE} $ENV{${VARIABLE}})
    endif()
endmacro()

macro(find_commonlib_path)
    if(CommonLibName AND NOT ${CommonLibName} STREQUAL "")
        # Check extern
        find_path(CommonLibPath
            include/REL/Relocation.h
            PATHS external/${CommonLibName}
            extern/${CommonLibName})

        if(${CommonLibPath} STREQUAL "CommonLibPath-NOTFOUND")
            # Check path
            set_from_environment(${CommonLibName}Path)
            set(CommonLibPath ${${CommonLibName}Path})
        endif()
    endif()
endmacro()

set_from_environment(VCPKG_ROOT)

set(CommonLibName "CommonLibSSE")
# Use CommonLibVR for all builds — it supports unified SE/AE/VR detection.
# Setting this before find_commonlib_path() prevents it from picking up external/CommonLibSSE.
set(CommonLibPath "${CMAKE_CURRENT_SOURCE_DIR}/extern/CommonLibSSE" CACHE PATH "")
set(COMMONLIB_TOML ON CACHE BOOL "")


# Support multiple plugin targets via environment variable
set_from_environment(Skyrim64Path)
set_from_environment(SkyrimVRPath)
set_from_environment(SkyrimPluginTargets)

# Backward compatibility: if SkyrimPluginTargets is not set, use SkyrimPath as before
if(DEFINED SkyrimPluginTargets)
    string(REPLACE ";" ";" SkyrimPluginTargets "${SkyrimPluginTargets}")
else()
    if(DEFINED Skyrim64Path)
        set(SkyrimPluginTargets "${Skyrim64Path}/SKSE/Plugins")
    endif()
    if(DEFINED SkyrimVRPath)
        set(SkyrimPluginTargets "${SkyrimPluginTargets};${SkyrimVRPath}/SKSE/Plugins")
    endif()
endif()

set(SkyrimPath ${Skyrim64Path}) # For legacy compatibility

set(VERSION ${VERSION})

find_commonlib_path()
message(
    STATUS
    "Building ${NAME} ${VERSION} for Skyrim SE/AE/VR at ${SkyrimPath} with ${CommonLibName} at ${CommonLibPath}."
)

if(DEFINED VCPKG_ROOT)
    set(CMAKE_TOOLCHAIN_FILE "${VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake" CACHE STRING "")
    set(VCPKG_TARGET_TRIPLET "x64-windows-static" CACHE STRING "")
else()
    message(
        WARNING
        "Variable VCPKG_ROOT is not set. Continuing without vcpkg."
    )
endif()

set(Boost_USE_STATIC_RUNTIME OFF CACHE BOOL "")
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>" CACHE STRING "")

# ---- Project ----
project(
    ${NAME}
    VERSION ${VERSION}
    LANGUAGES CXX
)

configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/Version.h.in
    ${CMAKE_CURRENT_BINARY_DIR}/include/Version.h
    @ONLY
)

configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/version.rc.in
    ${CMAKE_CURRENT_BINARY_DIR}/version.rc
    @ONLY
)

# ---- Include guards ----
if(PROJECT_SOURCE_DIR STREQUAL PROJECT_BINARY_DIR)
    message(
        FATAL_ERROR
        "In-source builds not allowed. Please make a new directory (called a build directory) and run CMake from there."
    )
endif()

# ---- Globals ----
add_compile_definitions(
    SKSE_SUPPORT_XBYAK
    REX_OPTION_INI
    REX_OPTION_TOML
)

if(MSVC)
    if(NOT ${CMAKE_GENERATOR} STREQUAL "Ninja")
        add_compile_options(
            /MP # Build with Multiple Processes
        )
    endif()
endif()

set(CMAKE_INTERPROCEDURAL_OPTIMIZATION ON)
set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_DEBUG OFF)

set(Boost_USE_STATIC_LIBS ON)

# ---- Dependencies ----
if(DEFINED CommonLibPath AND NOT ${CommonLibPath} STREQUAL "" AND IS_DIRECTORY ${CommonLibPath})
    set(BUILD_TESTS OFF CACHE BOOL "" FORCE)
    add_subdirectory(${CommonLibPath} ${CommonLibName})
else()
    message(
        FATAL_ERROR
        "Variable ${CommonLibName}Path is not set."
    )
endif()


find_package(TBB CONFIG REQUIRED)
find_package(safetyhook CONFIG REQUIRED)

if(POLICY CMP0167)
    cmake_policy(SET CMP0167 NEW)
endif()

find_package(Boost CONFIG REQUIRED COMPONENTS regex)

# ---- Add source files ----
include(cmake/headerlist.cmake)
include(cmake/sourcelist.cmake)

source_group(
    TREE
    ${CMAKE_CURRENT_SOURCE_DIR}
    FILES
    ${headers}
    ${sources}
)

source_group(
    TREE
    ${CMAKE_CURRENT_BINARY_DIR}
    FILES
    ${CMAKE_CURRENT_BINARY_DIR}/include/Version.h
)

include(FetchContent)
FetchContent_Declare(EmbedLicenses GIT_REPOSITORY https://github.com/alandtse/embed-licenses.git GIT_TAG v0.2.0)
FetchContent_MakeAvailable(EmbedLicenses)

# ---- Create DLL ----
add_library(
    ${PROJECT_NAME}
    SHARED
    ${headers}
    ${sources}
    ${CMAKE_CURRENT_BINARY_DIR}/include/Version.h
    ${CMAKE_CURRENT_BINARY_DIR}/version.rc
    .clang-format
    .editorconfig
)

# licenses/commonlib-shared is for CommonLib's pinned fetch; prebuilt bundles carry no copy of it.
target_embed_licenses(
    ${PROJECT_NAME}
    BUNDLED
    "${CommonLibPath}"
    "${CommonLibPath}/extern/*"
    licenses
    licenses/EngineFixesVR
    licenses/commonlib-shared
    EXCLUDE
    boost-cmake
    boost-uninstall
)

target_compile_features(
    ${PROJECT_NAME}
    PRIVATE
    cxx_std_23
)

target_compile_definitions(
    ${PROJECT_NAME}
    PRIVATE
    _UNICODE
)

target_include_directories(
    ${PROJECT_NAME}
    PRIVATE
    ${CMAKE_CURRENT_BINARY_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(
    ${PROJECT_NAME}
    PRIVATE
    ${CommonLibName}::${CommonLibName}
    safetyhook::safetyhook
    TBB::tbb
    TBB::tbbmalloc
    Boost::regex
)

target_precompile_headers(
    ${PROJECT_NAME}
    PRIVATE
    src/PCH.h
)

if(MSVC)
    target_compile_options(
        ${PROJECT_NAME}
        PRIVATE
        /sdl # Enable Additional Security Checks
        /utf-8 # Set Source and Executable character sets to UTF-8
        /Zi # Debug Information Format

        /permissive- # Standards conformance
        /Zc:preprocessor # Enable preprocessor conformance mode

        /wd4200 # nonstandard extension used : zero-sized array in struct/union

        "$<$<CONFIG:DEBUG>:>"
        "$<$<CONFIG:RELEASE>:/Zc:inline;/JMC-;/Ob3>"
    )

    target_link_options(
        ${PROJECT_NAME}
        PRIVATE
        "$<$<CONFIG:DEBUG>:/INCREMENTAL;/OPT:NOREF;/OPT:NOICF>"
        "$<$<CONFIG:RELEASE>:/INCREMENTAL:NO;/OPT:REF;/OPT:ICF;/DEBUG:FULL>"
    )
endif()

include(CTest)
if(BUILD_TESTING)
    find_package(xbyak CONFIG REQUIRED)
    add_executable(alpha_distance_sort_test tests/alpha_distance_sort.cpp)
    target_compile_features(alpha_distance_sort_test PRIVATE cxx_std_23)
    target_compile_definitions(alpha_distance_sort_test PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    target_link_libraries(alpha_distance_sort_test PRIVATE xbyak::xbyak)
    add_test(NAME AlphaDistanceSort COMMAND alpha_distance_sort_test)
    set_tests_properties(AlphaDistanceSort PROPERTIES TIMEOUT 30)

    add_executable(shader_technique_guard_test tests/shader_technique_guard.cpp)
    target_compile_features(shader_technique_guard_test PRIVATE cxx_std_23)
    target_include_directories(shader_technique_guard_test PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src" "${CMAKE_CURRENT_BINARY_DIR}/include")
    target_include_directories(shader_technique_guard_test SYSTEM PRIVATE
        $<TARGET_PROPERTY:${CommonLibName},INTERFACE_INCLUDE_DIRECTORIES>)
    target_compile_definitions(shader_technique_guard_test PRIVATE _UNICODE)
    target_compile_options(shader_technique_guard_test PRIVATE
        $<TARGET_PROPERTY:${PROJECT_NAME},COMPILE_OPTIONS>)
    target_link_libraries(shader_technique_guard_test PRIVATE
        $<TARGET_PROPERTY:${PROJECT_NAME},LINK_LIBRARIES>)
    add_test(NAME ShaderTechniqueGuard COMMAND shader_technique_guard_test)
    set_tests_properties(ShaderTechniqueGuard PROPERTIES TIMEOUT 10)
    add_executable(vr_shadow_cascade_frustum_test tests/vr_shadow_cascade_frustum.cpp)
    target_compile_features(vr_shadow_cascade_frustum_test PRIVATE cxx_std_23)
    target_compile_definitions(vr_shadow_cascade_frustum_test PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    add_test(NAME VRShadowCascadeFrustum COMMAND vr_shadow_cascade_frustum_test)
    set_tests_properties(VRShadowCascadeFrustum PROPERTIES TIMEOUT 10)
    add_executable(foot_ik_cache_lifetime_test tests/foot_ik_cache_guard.cpp)
    target_compile_features(foot_ik_cache_lifetime_test PRIVATE cxx_std_23)
    target_include_directories(foot_ik_cache_lifetime_test PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src" "${CMAKE_CURRENT_BINARY_DIR}/include")
    target_include_directories(foot_ik_cache_lifetime_test SYSTEM PRIVATE
        $<TARGET_PROPERTY:${CommonLibName},INTERFACE_INCLUDE_DIRECTORIES>)
    target_compile_definitions(foot_ik_cache_lifetime_test PRIVATE _UNICODE)
    target_compile_options(foot_ik_cache_lifetime_test PRIVATE
        $<TARGET_PROPERTY:${PROJECT_NAME},COMPILE_OPTIONS>)
    target_link_libraries(foot_ik_cache_lifetime_test PRIVATE
        $<TARGET_PROPERTY:${PROJECT_NAME},LINK_LIBRARIES>)
    add_test(NAME FootIkCacheLifetime COMMAND foot_ik_cache_lifetime_test)
    set_tests_properties(FootIkCacheLifetime PROPERTIES TIMEOUT 10)
    add_executable(loader_extra_data_deadlock_test tests/loader_extra_data_deadlock.cpp)
    target_compile_features(loader_extra_data_deadlock_test PRIVATE cxx_std_23)
    target_include_directories(loader_extra_data_deadlock_test PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src" "${CMAKE_CURRENT_BINARY_DIR}/include")
    target_include_directories(loader_extra_data_deadlock_test SYSTEM PRIVATE
        $<TARGET_PROPERTY:${CommonLibName},INTERFACE_INCLUDE_DIRECTORIES>)
    target_compile_definitions(loader_extra_data_deadlock_test PRIVATE _UNICODE)
    target_compile_options(loader_extra_data_deadlock_test PRIVATE
        $<TARGET_PROPERTY:${PROJECT_NAME},COMPILE_OPTIONS>)
    target_link_libraries(loader_extra_data_deadlock_test PRIVATE
        $<TARGET_PROPERTY:${PROJECT_NAME},LINK_LIBRARIES>)
    add_test(NAME LoaderExtraDataDeadlock COMMAND loader_extra_data_deadlock_test)
    set_tests_properties(LoaderExtraDataDeadlock PROPERTIES TIMEOUT 10)
    add_executable(occlusion_null_portal_graph_guard_test tests/occlusion_null_graph_guard.cpp)
    target_compile_features(occlusion_null_portal_graph_guard_test PRIVATE cxx_std_23)
    target_include_directories(occlusion_null_portal_graph_guard_test PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src" "${CMAKE_CURRENT_BINARY_DIR}/include")
    target_include_directories(occlusion_null_portal_graph_guard_test SYSTEM PRIVATE
        $<TARGET_PROPERTY:${CommonLibName},INTERFACE_INCLUDE_DIRECTORIES>)
    target_compile_definitions(occlusion_null_portal_graph_guard_test PRIVATE _UNICODE)
    target_compile_options(occlusion_null_portal_graph_guard_test PRIVATE
        $<TARGET_PROPERTY:${PROJECT_NAME},COMPILE_OPTIONS>)
    target_link_libraries(occlusion_null_portal_graph_guard_test PRIVATE xbyak::xbyak
        $<TARGET_PROPERTY:${PROJECT_NAME},LINK_LIBRARIES>)
    add_test(NAME OcclusionNullPortalGraphGuard COMMAND occlusion_null_portal_graph_guard_test)
    set_tests_properties(OcclusionNullPortalGraphGuard PROPERTIES TIMEOUT 10)
    add_executable(scaleform_display_object_null_guard_test tests/scaleform_display_object_null_guard.cpp)
    target_compile_features(scaleform_display_object_null_guard_test PRIVATE cxx_std_23)
    target_include_directories(scaleform_display_object_null_guard_test PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src" "${CMAKE_CURRENT_BINARY_DIR}/include")
    target_include_directories(scaleform_display_object_null_guard_test SYSTEM PRIVATE
        $<TARGET_PROPERTY:${CommonLibName},INTERFACE_INCLUDE_DIRECTORIES>)
    target_compile_definitions(scaleform_display_object_null_guard_test PRIVATE _UNICODE)
    target_compile_options(scaleform_display_object_null_guard_test PRIVATE
        $<TARGET_PROPERTY:${PROJECT_NAME},COMPILE_OPTIONS>)
    target_link_libraries(scaleform_display_object_null_guard_test PRIVATE xbyak::xbyak
        $<TARGET_PROPERTY:${PROJECT_NAME},LINK_LIBRARIES>)
    add_test(NAME ScaleformDisplayObjectNullGuard COMMAND scaleform_display_object_null_guard_test)
    set_tests_properties(ScaleformDisplayObjectNullGuard PROPERTIES TIMEOUT 10)
    add_executable(loaded_slot_guard_test tests/loaded_slot_guard.cpp)
    target_compile_features(loaded_slot_guard_test PRIVATE cxx_std_23)
    target_include_directories(loaded_slot_guard_test PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src" "${CMAKE_CURRENT_BINARY_DIR}/include")
    target_include_directories(loaded_slot_guard_test SYSTEM PRIVATE
        $<TARGET_PROPERTY:${CommonLibName},INTERFACE_INCLUDE_DIRECTORIES>)
    target_compile_definitions(loaded_slot_guard_test PRIVATE _UNICODE)
    target_compile_options(loaded_slot_guard_test PRIVATE
        $<TARGET_PROPERTY:${PROJECT_NAME},COMPILE_OPTIONS>)
    target_link_libraries(loaded_slot_guard_test PRIVATE xbyak::xbyak
        $<TARGET_PROPERTY:${PROJECT_NAME},LINK_LIBRARIES>)
    add_test(NAME LoadedSlotGuard COMMAND loaded_slot_guard_test)
    set_tests_properties(LoadedSlotGuard PROPERTIES TIMEOUT 10)
    add_executable(removed_light_erase_test tests/removed_light_erase.cpp)
    target_compile_features(removed_light_erase_test PRIVATE cxx_std_23)
    target_include_directories(removed_light_erase_test PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src" "${CMAKE_CURRENT_BINARY_DIR}/include")
    target_include_directories(removed_light_erase_test SYSTEM PRIVATE
        $<TARGET_PROPERTY:${CommonLibName},INTERFACE_INCLUDE_DIRECTORIES>)
    target_compile_definitions(removed_light_erase_test PRIVATE _UNICODE)
    target_compile_options(removed_light_erase_test PRIVATE
        $<TARGET_PROPERTY:${PROJECT_NAME},COMPILE_OPTIONS>)
    target_link_libraries(removed_light_erase_test PRIVATE
        $<TARGET_PROPERTY:${PROJECT_NAME},LINK_LIBRARIES>)
    add_test(NAME RemovedLightErase COMMAND removed_light_erase_test)
    set_tests_properties(RemovedLightErase PROPERTIES TIMEOUT 10)
    add_executable(forgotten_shadow_light_test tests/forgotten_shadow_light.cpp)
    target_compile_features(forgotten_shadow_light_test PRIVATE cxx_std_23)
    target_include_directories(forgotten_shadow_light_test PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src" "${CMAKE_CURRENT_BINARY_DIR}/include")
    target_include_directories(forgotten_shadow_light_test SYSTEM PRIVATE
        $<TARGET_PROPERTY:${CommonLibName},INTERFACE_INCLUDE_DIRECTORIES>)
    target_compile_definitions(forgotten_shadow_light_test PRIVATE _UNICODE)
    target_compile_options(forgotten_shadow_light_test PRIVATE
        $<TARGET_PROPERTY:${PROJECT_NAME},COMPILE_OPTIONS>)
    target_link_libraries(forgotten_shadow_light_test PRIVATE
        $<TARGET_PROPERTY:${PROJECT_NAME},LINK_LIBRARIES>)
    add_test(NAME ForgottenShadowLight COMMAND forgotten_shadow_light_test)
    set_tests_properties(ForgottenShadowLight PROPERTIES TIMEOUT 10)
    add_executable(light_added_twice_test tests/light_added_twice.cpp)
    target_compile_features(light_added_twice_test PRIVATE cxx_std_23)
    target_include_directories(light_added_twice_test PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src" "${CMAKE_CURRENT_BINARY_DIR}/include")
    target_include_directories(light_added_twice_test SYSTEM PRIVATE
        $<TARGET_PROPERTY:${CommonLibName},INTERFACE_INCLUDE_DIRECTORIES>)
    target_compile_definitions(light_added_twice_test PRIVATE _UNICODE)
    target_compile_options(light_added_twice_test PRIVATE
        $<TARGET_PROPERTY:${PROJECT_NAME},COMPILE_OPTIONS>)
    target_link_libraries(light_added_twice_test PRIVATE
        $<TARGET_PROPERTY:${PROJECT_NAME},LINK_LIBRARIES>)
    add_test(NAME LightAddedTwice COMMAND light_added_twice_test)
    set_tests_properties(LightAddedTwice PROPERTIES TIMEOUT 10)
    add_executable(render_target_resize_leak_test tests/render_target_resize_leak.cpp)
    target_compile_features(render_target_resize_leak_test PRIVATE cxx_std_23)
    target_include_directories(render_target_resize_leak_test PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src" "${CMAKE_CURRENT_BINARY_DIR}/include")
    target_include_directories(render_target_resize_leak_test SYSTEM PRIVATE
        $<TARGET_PROPERTY:${CommonLibName},INTERFACE_INCLUDE_DIRECTORIES>)
    target_compile_definitions(render_target_resize_leak_test PRIVATE _UNICODE)
    target_compile_options(render_target_resize_leak_test PRIVATE
        $<TARGET_PROPERTY:${PROJECT_NAME},COMPILE_OPTIONS>)
    target_link_libraries(render_target_resize_leak_test PRIVATE
        $<TARGET_PROPERTY:${PROJECT_NAME},LINK_LIBRARIES>)
    add_test(NAME RenderTargetResizeLeak COMMAND render_target_resize_leak_test)
    set_tests_properties(RenderTargetResizeLeak PROPERTIES TIMEOUT 10)
    add_executable(form_caching_race_test tests/form_caching_race.cpp)
    target_compile_features(form_caching_race_test PRIVATE cxx_std_23)
    target_include_directories(form_caching_race_test PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src" "${CMAKE_CURRENT_BINARY_DIR}/include")
    target_include_directories(form_caching_race_test SYSTEM PRIVATE
        $<TARGET_PROPERTY:${CommonLibName},INTERFACE_INCLUDE_DIRECTORIES>)
    target_compile_definitions(form_caching_race_test PRIVATE _UNICODE)
    target_compile_options(form_caching_race_test PRIVATE
        $<TARGET_PROPERTY:${PROJECT_NAME},COMPILE_OPTIONS>)
    target_link_libraries(form_caching_race_test PRIVATE
        $<TARGET_PROPERTY:${PROJECT_NAME},LINK_LIBRARIES>)
    add_test(NAME FormCachingRace COMMAND form_caching_race_test)
    set_tests_properties(FormCachingRace PROPERTIES TIMEOUT 30)
endif()

# ---- Post build ----

if(COPY_BUILD)
    if(DEFINED SkyrimPluginTargets)
        foreach(target_dir IN LISTS SkyrimPluginTargets)
            if(NOT target_dir STREQUAL "")
                add_custom_command(
                    TARGET ${PROJECT_NAME}
                    POST_BUILD
                        COMMAND ${CMAKE_COMMAND} -E make_directory "${target_dir}"
                        COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:${PROJECT_NAME}> "${target_dir}"
                        COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_PDB_FILE:${PROJECT_NAME}> "${target_dir}"
                )
            endif()
        endforeach()
    else()
        message(
            WARNING
            "No SkyrimPluginTargets defined. Skipping post-build copy command."
        )
    endif()
endif()
