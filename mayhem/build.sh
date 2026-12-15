#!/usr/bin/env bash
#
# mayhem/build.sh — build the fheroes2 fuzz harnesses and the functional-test tools.
#
# Runs inside the commit image as `mayhem` in /mayhem; CC/CXX/SANITIZER_FLAGS/LIB_FUZZING_ENGINE/
# STANDALONE_FUZZ_MAIN come from the base image. Re-runnable and offline: every dependency (SDL2,
# SDL2_mixer, zlib) is an apt package in the image; nothing is fetched.
#
#  1) upstream's CMake `engine` + `smacker` static libraries, built with $SANITIZER_FLAGS $DEBUG_FLAGS
#     into build/fuzz (asserts stay on: no NDEBUG, no WITH_DEBUG logging);
#  2) each mayhem/harnesses/fuzz_*.cpp linked twice: libFuzzer -> /mayhem/<name>, run-once driver ->
#     /mayhem/<name>-standalone;
#  3) upstream's own tools (h2dmgr, til2img, icn2img, xmi2midi) with NORMAL release flags into
#     build/tests for mayhem/test.sh.
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${SRC:=/mayhem}"
export CC CXX

cd "$SRC"

HARNESSES="fuzz_zzlib fuzz_h2d fuzz_smk fuzz_xmi fuzz_icn fuzz_til fuzz_bmp fuzz_agg fuzz_tinyconfig"
# Harnesses over game-level loaders (src/fheroes2), linked against the game's objects as well.
GAME_HARNESSES="fuzz_fh2m fuzz_mp2_header fuzz_sav_header fuzz_highscores fuzz_bin"
TOOLS="h2dmgr til2img icn2img xmi2midi"

# SanCov for the project code too (not only the harness), so libFuzzer/Mayhem see engine coverage.
# Empty when LIB_FUZZING_ENGINE is unset/empty (no libFuzzer runtime to link against).
COV_FLAGS=""
[ -n "$LIB_FUZZING_ENGINE" ] && COV_FLAGS="-fsanitize=fuzzer-no-link"

# 1) Sanitized engine + smacker. `build/` is in upstream's .gitignore, so `git clean -ffdX` removes it.
cmake -S . -B build/fuzz \
    -DCMAKE_BUILD_TYPE=None \
    -DCMAKE_C_FLAGS="$SANITIZER_FLAGS $COV_FLAGS $DEBUG_FLAGS -O1" \
    -DCMAKE_CXX_FLAGS="$SANITIZER_FLAGS $COV_FLAGS $DEBUG_FLAGS -O1"
cmake --build build/fuzz -j"$MAYHEM_JOBS" --target engine smacker fheroes2

# The game sources are GLOBbed straight into the `fheroes2` executable (there is no game library), so
# archive its objects, minus game/fheroes2.cpp (main), for the game-level harnesses.
GAME_LIB=build/fuzz/libfheroes2_game.a
rm -f "$GAME_LIB"
find build/fuzz/src/fheroes2/CMakeFiles/fheroes2.dir -name '*.o' ! -name 'fheroes2.cpp.o' | LC_ALL=C sort | xargs ar qc "$GAME_LIB"

ENGINE_LIB=build/fuzz/src/engine/libengine.a
# The bundled libsmacker is rebuilt with -DNDEBUG, as upstream's Release builds compile it: its
# smk_free() macro asserts its pointer is non-NULL, and smk_open_generic's error path frees the
# still-NULL hufftree_chunk, so with asserts on EVERY rejected (non-SMK) file aborts and the fuzzer
# never gets past the signature check. ASan/UBSan and SanCov stay on; the engine keeps its asserts.
SMACKER_LIB=build/fuzz/libsmacker_ndebug.a
# shellcheck disable=SC2086
$CC $SANITIZER_FLAGS $COV_FLAGS $DEBUG_FLAGS -O1 -DNDEBUG -c src/thirdparty/libsmacker/smacker.c \
    -o build/fuzz/smacker_ndebug.o
rm -f "$SMACKER_LIB"
ar qc "$SMACKER_LIB" build/fuzz/smacker_ndebug.o
SYS_LIBS="$(pkg-config --libs sdl2 SDL2_mixer zlib) -lpthread"
INCS="-Isrc/engine -Isrc/thirdparty/libsmacker -Imayhem/harnesses $(pkg-config --cflags sdl2)"
GAME_INCS="$(find src/fheroes2 -mindepth 1 -maxdepth 1 -type d | LC_ALL=C sort | sed 's/^/-I/' | tr '\n' ' ')"

# 2) Harnesses.
# shellcheck disable=SC2086
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c mayhem/lsan_off.cc -o build/fuzz/lsan_off.o
# shellcheck disable=SC2086
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o build/fuzz/standalone_main.o
for h in $HARNESSES; do
    # shellcheck disable=SC2086
    $CXX -std=c++17 $SANITIZER_FLAGS $DEBUG_FLAGS -O1 $INCS -c "mayhem/harnesses/$h.cpp" -o "build/fuzz/$h.o"
    # shellcheck disable=SC2086
    $CXX $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE "build/fuzz/$h.o" build/fuzz/lsan_off.o \
        "$ENGINE_LIB" "$SMACKER_LIB" $SYS_LIBS -o "/mayhem/$h"
    # shellcheck disable=SC2086
    $CXX $SANITIZER_FLAGS $DEBUG_FLAGS "build/fuzz/$h.o" build/fuzz/standalone_main.o build/fuzz/lsan_off.o \
        "$ENGINE_LIB" "$SMACKER_LIB" $SYS_LIBS -o "/mayhem/$h-standalone"
done

# 3) Upstream tools with normal release flags, for the functional oracle (mayhem/test.sh).
# shellcheck disable=SC2086
env -u CFLAGS -u CXXFLAGS -u LDFLAGS cmake -S . -B build/tests \
    -DCMAKE_BUILD_TYPE=Release -DENABLE_TOOLS=ON \
    -DCMAKE_C_FLAGS="$COVERAGE_FLAGS" -DCMAKE_CXX_FLAGS="$COVERAGE_FLAGS" \
    -DCMAKE_EXE_LINKER_FLAGS="$COVERAGE_FLAGS"
# shellcheck disable=SC2086
cmake --build build/tests -j"$MAYHEM_JOBS" --target $TOOLS

for h in $GAME_HARNESSES; do
    # shellcheck disable=SC2086
    $CXX -std=c++17 $SANITIZER_FLAGS $DEBUG_FLAGS -O1 $INCS $GAME_INCS -c "mayhem/harnesses/$h.cpp" -o "build/fuzz/$h.o"
    # shellcheck disable=SC2086
    $CXX $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE "build/fuzz/$h.o" build/fuzz/lsan_off.o \
        "$GAME_LIB" "$ENGINE_LIB" "$SMACKER_LIB" $SYS_LIBS -o "/mayhem/$h"
    # shellcheck disable=SC2086
    $CXX $SANITIZER_FLAGS $DEBUG_FLAGS "build/fuzz/$h.o" build/fuzz/standalone_main.o build/fuzz/lsan_off.o \
        "$GAME_LIB" "$ENGINE_LIB" "$SMACKER_LIB" $SYS_LIBS -o "/mayhem/$h-standalone"
done

for h in $HARNESSES $GAME_HARNESSES; do
    test -x "/mayhem/$h" && test -x "/mayhem/$h-standalone"
done
for t in $TOOLS; do
    test -x "build/tests/$t"
done
echo "build.sh: all harnesses and tools built"
