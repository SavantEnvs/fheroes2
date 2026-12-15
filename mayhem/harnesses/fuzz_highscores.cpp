// Fuzzes the high-score file loader fheroes2::HighScoreDataContainer::load (highscores.cpp), which reads
// fheroes2.hgs (zlib-compressed, versioned) at startup.
#include <cstddef>
#include <cstdint>

#include "fuzz_common.h"
#include "highscores.h"

extern "C" int LLVMFuzzerTestOneInput( const uint8_t * data, size_t size )
{
    fuzz::TempFile file( data, size, ".hgs" );
    if ( file.path().empty() ) {
        return 0;
    }

    fheroes2::HighScoreDataContainer container;
    (void)container.load( file.path() );
    return 0;
}
