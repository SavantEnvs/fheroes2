// Fuzzes the configuration-file parser TinyConfig (tinyconfig.cpp), which reads fheroes2.cfg and the
// hotkey file, plus the typed getters Settings::Read uses.
#include <cstddef>
#include <cstdint>
#include <string>

#include "fuzz_common.h"
#include "math_base.h"
#include "tinyconfig.h"

extern "C" int LLVMFuzzerTestOneInput( const uint8_t * data, size_t size )
{
    fuzz::TempFile file( data, size, ".cfg" );
    if ( file.path().empty() ) {
        return 0;
    }

    TinyConfig config( '=', '#' );
    if ( !config.Load( file.path() ) ) {
        return 0;
    }

    static const char * const keys[] = { "lang", "videomode", "sound volume", "music volume", "speed", "game type", "heroes speed", "cursor soft rendering",
                                         "window position", "battle speed", "auto save at the beginning of the turn" };
    for ( const char * key : keys ) {
        (void)config.Exists( key );
        (void)config.IntParams( key );
        (void)config.StrParams( key );
        (void)config.PointParams( key, fheroes2::Point( -1, -1 ) );
        (void)config.ResolutionParams( key, {} );
    }

    return 0;
}
