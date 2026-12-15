// Fuzzes the Smacker video decoder: SMKVideoSequence (src/engine/smk_decoder.cpp) on top of the bundled
// libsmacker (src/thirdparty/libsmacker/smacker.c), decoding every frame and palette as the game's video
// player does.
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "exception.h"
#include "fuzz_common.h"
#include "image.h"
#include "smk_decoder.h"

namespace
{
    void decode( const std::string & path )
    {
        SMKVideoSequence video( path );
        const int32_t w = video.width();
        const int32_t h = video.height();
        const unsigned long frames = video.frameCount();
        if ( w <= 0 || h <= 0 || frames == 0 ) {
            return;
        }

        fheroes2::Image image( w, h );
        std::vector<uint8_t> palette;
        for ( unsigned long i = 0; i < frames; ++i ) {
            int32_t fw = 0;
            int32_t fh = 0;
            video.getNextFrame( image, 0, 0, fw, fh, palette );
        }
        (void)video.getAudioChannels();
    }
}

extern "C" int LLVMFuzzerTestOneInput( const uint8_t * data, size_t size )
{
    fuzz::TempFile file( data, size, ".smk" );
    if ( file.path().empty() ) {
        return 0;
    }

    // SMKVideoSequence throws fheroes2::InvalidDataResources for a file it rejects as corrupted
    // (smk_decoder.cpp verifyVideoFile); the game lets that propagate to its top-level handler.
    try {
        decode( file.path() );
    }
    catch ( const fheroes2::InvalidDataResources & ) {
    }

    return 0;
}
