add_library(dinput8_d3d12 SHARED
    dinput.cpp
    dinput.def
)

target_include_directories(dinput8_d3d12 PRIVATE
    ${PROJECT_SOURCE_DIR}/include
    ${PROJECT_SOURCE_DIR}/src/d3d12
    ${PROJECT_SOURCE_DIR}/src/shared
    ${PROJECT_SOURCE_DIR}/external/imgui
    ${PROJECT_SOURCE_DIR}/external/imgui/backends
    ${PROJECT_SOURCE_DIR}/external/REFramework/shared
    ${PROJECT_SOURCE_DIR}/external/REFramework/include
    ${PROJECT_SOURCE_DIR}/external/safetyhook/include
)

target_compile_definitions(dinput8_d3d12 PRIVATE 
    RE4 REENGINE_PACKED REENGINE_AT
)

# Standard Windows libraries + Framework
target_link_libraries(dinput8_d3d12 PRIVATE
    shlwapi
    framework_d3d12
    minhook
    d3d12
    dxgi
    d3dcompiler
    delayimp.lib
)

if(MSVC)
    target_compile_options(dinput8_d3d12 PRIVATE /utf-8 /FS)
    set_target_properties(dinput8_d3d12 PROPERTIES 
        PREFIX ""
        SUFFIX ".dll"
        OUTPUT_NAME "dinput8"
        LINK_FLAGS "/DELAYLOAD:d3d9.dll /DELAYLOAD:d3d11.dll /DELAYLOAD:d3d12.dll /DELAYLOAD:dxgi.dll /DELAYLOAD:d3dcompiler_47.dll"
    )
else()
    set_target_properties(dinput8_d3d12 PROPERTIES
        PREFIX ""
        SUFFIX ".dll"
        OUTPUT_NAME "dinput8"
    )
endif()

# Post-build copy to root bin folder
add_custom_command(TARGET dinput8_d3d12 POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "${PROJECT_SOURCE_DIR}/bin/${BIN_ARCH}/d3d12"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_FILE:dinput8_d3d12>"
            "${PROJECT_SOURCE_DIR}/bin/${BIN_ARCH}/d3d12/$<TARGET_FILE_NAME:dinput8_d3d12>"
    COMMENT "Copying dinput8.dll proxy to bin/d3d12 folder"
)

# Version DLL target
add_library(version_d3d12 SHARED
    version.cpp
    version.def
)

target_include_directories(version_d3d12 PRIVATE
    ${PROJECT_SOURCE_DIR}/include
    ${PROJECT_SOURCE_DIR}/src/d3d12
    ${PROJECT_SOURCE_DIR}/src/shared
    ${PROJECT_SOURCE_DIR}/external/imgui
    ${PROJECT_SOURCE_DIR}/external/imgui/backends
    ${PROJECT_SOURCE_DIR}/external/REFramework/shared
    ${PROJECT_SOURCE_DIR}/external/REFramework/include
    ${PROJECT_SOURCE_DIR}/external/safetyhook/include
)

target_compile_definitions(version_d3d12 PRIVATE 
    RE4 REENGINE_PACKED REENGINE_AT
)

target_link_libraries(version_d3d12 PRIVATE
    shlwapi
    framework_d3d12
    minhook
    d3d12
    dxgi
    d3dcompiler
    delayimp.lib
)

if(MSVC)
    target_compile_options(version_d3d12 PRIVATE /utf-8 /FS)
    set_target_properties(version_d3d12 PROPERTIES 
        PREFIX ""
        SUFFIX ".dll"
        OUTPUT_NAME "version"
        LINK_FLAGS "/DELAYLOAD:d3d12.dll /DELAYLOAD:dxgi.dll /DELAYLOAD:d3dcompiler_47.dll"
    )
else()
    set_target_properties(version_d3d12 PROPERTIES
        PREFIX ""
        SUFFIX ".dll"
        OUTPUT_NAME "version"
    )
endif()

# Post-build copy to root bin folder
add_custom_command(TARGET version_d3d12 POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "${PROJECT_SOURCE_DIR}/bin/${BIN_ARCH}/d3d12"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_FILE:version_d3d12>"
            "${PROJECT_SOURCE_DIR}/bin/${BIN_ARCH}/d3d12/$<TARGET_FILE_NAME:version_d3d12>"
    COMMENT "Copying version.dll proxy to bin/d3d12 folder"
)

# WinMM DLL proxy
add_library(winmm_d3d12 SHARED winmm.cpp)
target_include_directories(winmm_d3d12 PRIVATE
    ${PROJECT_SOURCE_DIR}/include
    ${PROJECT_SOURCE_DIR}/src/d3d12
    ${PROJECT_SOURCE_DIR}/src/shared
)
target_compile_definitions(winmm_d3d12 PRIVATE RE4 REENGINE_PACKED REENGINE_AT)
target_link_libraries(winmm_d3d12 PRIVATE framework_d3d12 minhook d3d12 dxgi d3dcompiler delayimp.lib)
if(MSVC)
    target_compile_options(winmm_d3d12 PRIVATE /utf-8 /FS)
    set_target_properties(winmm_d3d12 PROPERTIES PREFIX "" SUFFIX ".dll" OUTPUT_NAME "winmm"
        LINK_FLAGS "/DELAYLOAD:d3d12.dll /DELAYLOAD:dxgi.dll /DELAYLOAD:d3dcompiler_47.dll")
else()
    set_target_properties(winmm_d3d12 PROPERTIES PREFIX "" SUFFIX ".dll" OUTPUT_NAME "winmm")
endif()
add_custom_command(TARGET winmm_d3d12 POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "${PROJECT_SOURCE_DIR}/bin/${BIN_ARCH}/d3d12"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_FILE:winmm_d3d12>"
            "${PROJECT_SOURCE_DIR}/bin/${BIN_ARCH}/d3d12/$<TARGET_FILE_NAME:winmm_d3d12>"
    COMMENT "Copying winmm.dll proxy to bin/d3d12 folder"
)

# --- Fallout 4 variant: same version.dll proxy built from framework_d3d12_fallout4 (FALLOUT4 defined, x64 only) ---
if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    add_library(version_d3d12_fallout4 SHARED
        version.cpp
        version_fallout4.def
    )

    target_compile_definitions(version_d3d12_fallout4 PRIVATE FALLOUT4)

    target_include_directories(version_d3d12_fallout4 PRIVATE
        ${PROJECT_SOURCE_DIR}/include
        ${PROJECT_SOURCE_DIR}/src/d3d12
        ${PROJECT_SOURCE_DIR}/src/shared
        ${PROJECT_SOURCE_DIR}/external/imgui
        ${PROJECT_SOURCE_DIR}/external/imgui/backends
    )

    target_link_libraries(version_d3d12_fallout4 PRIVATE
        shlwapi
        framework_d3d12_fallout4
        minhook
        d3d12
        dxgi
        d3dcompiler
        delayimp.lib
    )

    if(MSVC)
        target_compile_options(version_d3d12_fallout4 PRIVATE /utf-8 /FS)
        set_target_properties(version_d3d12_fallout4 PROPERTIES
            PREFIX ""
            SUFFIX ".dll"
            OUTPUT_NAME "version"
            LINK_FLAGS "/DEF:\"${CMAKE_CURRENT_SOURCE_DIR}/version_fallout4.def\" /DELAYLOAD:d3d12.dll /DELAYLOAD:dxgi.dll /DELAYLOAD:d3dcompiler_47.dll"
        )
    else()
        set_target_properties(version_d3d12_fallout4 PROPERTIES
            PREFIX ""
            SUFFIX ".dll"
            OUTPUT_NAME "version"
        )
    endif()

    add_custom_command(TARGET version_d3d12_fallout4 POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "${PROJECT_SOURCE_DIR}/bin/${BIN_ARCH}/d3d12_fallout4"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "$<TARGET_FILE:version_d3d12_fallout4>"
                "${PROJECT_SOURCE_DIR}/bin/${BIN_ARCH}/d3d12_fallout4/$<TARGET_FILE_NAME:version_d3d12_fallout4>"
        COMMENT "Copying version.dll (Fallout 4 D3D12) proxy to bin/d3d12_fallout4 folder"
    )
endif()

