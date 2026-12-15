// Fuzzes the XMI -> MIDI converter Music::Xmi2Mid (src/engine/audio_xmi2mid.cpp), the parser the game runs
// on the XMI music tracks and the xmi2midi tool runs on files.
#include <cstddef>
#include <cstdint>
#include <vector>

#include "audio.h"

extern "C" int LLVMFuzzerTestOneInput( const uint8_t * data, size_t size )
{
    const std::vector<uint8_t> buf( data, data + size );
    const std::vector<uint8_t> midi = Music::Xmi2Mid( buf );
    (void)midi;
    return 0;
}
