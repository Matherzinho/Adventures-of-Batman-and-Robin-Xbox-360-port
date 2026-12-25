# Batman360: The Adventures of Batman & Robin (Mega Drive) para Xbox 360, sobre o port nativo de crabsmack/batmanrobin-pc
# (C escrito a mao + maquina nativa + modelo de video/Z80/chips do segagenesisrecomp) e o xsdk.
#   cmake -S platform/xbox360 -B build -G Ninja -DCMAKE_TOOLCHAIN_FILE=~/xsdk/cmake/xsdk.cmake
cmake_minimum_required(VERSION 3.25)
project(Batman360 C CXX ASM)

set(PC_ROOT "$ENV{HOME}/b360/pc" CACHE PATH "batmanrobin-pc (arvore de trabalho com os patches)")
set(ENGINE_ROOT "$ENV{HOME}/b360/engine" CACHE PATH "segagenesisrecomp (so o runner)")
set(RC "${PC_ROOT}/recomp")
set(RUNNER "${ENGINE_ROOT}/runner")
set(NATIVE "${RC}/platform/native")
set(HERE "${CMAKE_CURRENT_LIST_DIR}")

file(GLOB HANDC_SRC "${RC}/bridge-native/handc/*.cpp")
set(GAME_SRC ${HANDC_SRC} "${RC}/bridge-native/bridge.cpp"
	"${RC}/game/runtime/flow.cpp" "${RC}/game/runtime/hint_raster.cpp" "${RC}/game/runtime/arena.cpp"
	"${RC}/game/runtime/export.cpp" "${RC}/platform/platform_native.cpp"
	"${NATIVE}/flow_native.cpp" "${NATIVE}/game_mem.cpp")

set(INC "${RUNNER}" "${RUNNER}/include" "${RUNNER}/external/ymfm/src" "${RUNNER}/external/superzazu"
	"${RUNNER}/external/clowncommon" "${RUNNER}/video" "${ENGINE_ROOT}/recompiler/src" "${RC}/game"
	"${RC}/game/include" "${RC}/platform" "${NATIVE}" "${HERE}/compat" "${HERE}/src")

set(BE_FLAGS -O2 -fwrapv -fno-strict-aliasing -fno-delete-null-pointer-checks -ffp-contract=off)

add_library(bgame OBJECT ${GAME_SRC})
target_compile_definitions(bgame PRIVATE DK_NATIVE=1 INCLUDE_GENERATED_CODE=1 ENABLE_RECOMPILED_CODE=1 OWN_BACKEND=1 GENESIS_GAME_VERSION="0.1.0" BR_XBOX360=1)
target_include_directories(bgame PRIVATE ${INC})
target_compile_options(bgame PRIVATE ${BE_FLAGS} -w "$<$<COMPILE_LANGUAGE:CXX>:-std=gnu++17>")

set(ENGINE_SRC
	"${RUNNER}/video/genesis_vdp.c" "${RUNNER}/external/superzazu/z80.c"
	"${RUNNER}/audio.c" "${RUNNER}/chip_trace.c" "${RUNNER}/audio/event_queue.c" "${RUNNER}/audio/mixer.c"
	"${RUNNER}/audio/sn76489.c" "${RUNNER}/audio/ym2612_ymfm.cpp" "${RUNNER}/audio/fm_shadow.cpp"
	"${RUNNER}/audio/observability.c" "${RUNNER}/audio/audio_shadow.c"
	"${RUNNER}/external/ymfm/src/ymfm_opn.cpp" "${RUNNER}/external/ymfm/src/ymfm_ssg.cpp"
	"${RUNNER}/external/ymfm/src/ymfm_adpcm.cpp" "${RUNNER}/external/ymfm/src/ymfm_pcm.cpp")
set(MACHINE_SRC
	"${NATIVE}/machine.cpp" "${NATIVE}/sound2.cpp" "${NATIVE}/state.cpp" "${NATIVE}/enhance.cpp"
	"${NATIVE}/spr_host.cpp" "${NATIVE}/present.cpp" "${NATIVE}/widescreen.cpp" "${NATIVE}/ws_draw.cpp")
add_library(bengine OBJECT ${ENGINE_SRC} ${MACHINE_SRC} "${HERE}/src/fiber_compat.c" "${HERE}/src/fiber_xsdk.S" "${HERE}/src/sdl_shim.c")
target_compile_definitions(bengine PRIVATE DK_NATIVE=1 GENESIS_GAME_VERSION="0.1.0" BR_XBOX360=1 GENESIS_BATCHED_PLANES=1)
target_include_directories(bengine PRIVATE ${INC})
target_compile_options(bengine PRIVATE ${BE_FLAGS} -w "$<$<COMPILE_LANGUAGE:CXX>:-std=gnu++17>")

add_executable(batman360 $<TARGET_OBJECTS:bgame> $<TARGET_OBJECTS:bengine>
	"${HERE}/src/main.cpp" "${HERE}/src/b360_core.cpp" "${HERE}/src/b360_cfg.cpp" "${HERE}/src/b360_input.cpp"
	"${HERE}/src/b360_video.cpp" "${HERE}/src/b360_menu.cpp" "${HERE}/src/b360_ui.cpp" "${HERE}/src/b360_save.cpp" "${HERE}/src/art.S")
set_source_files_properties("${HERE}/src/art.S" PROPERTIES COMPILE_OPTIONS "-Wa,-I${HERE}/src"
	OBJECT_DEPENDS "${HERE}/src/art_ui.bin;${HERE}/src/art_bg.bin")
xsdk_add_shaders(batman360 "${HERE}/src/scr.vert" "${HERE}/src/scr.frag" "${HERE}/src/ui.vert" "${HERE}/src/ui.frag" "${HERE}/src/uiimg.frag")
target_include_directories(batman360 PRIVATE ${INC})
target_compile_definitions(batman360 PRIVATE DK_NATIVE=1 BR_XBOX360=1)
target_compile_options(batman360 PRIVATE ${BE_FLAGS} "$<$<COMPILE_LANGUAGE:CXX>:-std=gnu++17>")
xsdk_add_xex(batman360 TITLE_ID 42544D4E NAME "Batman & Robin 360")
