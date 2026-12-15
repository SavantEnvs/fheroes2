// Fuzzes the save-game header reader Game::LoadSAV2FileInfo (game_io.cpp), which the game runs on every
// .sav file in its save directory to list them in the load dialog (magic number, version string, save
// format version, then the zlib-compressed header body via Compression::unzipStream).
#include <cstddef>
#include <cstdint>

#include "fuzz_common.h"
#include "game_io.h"
#include "maps_fileinfo.h"

extern "C" int LLVMFuzzerTestOneInput( const uint8_t * data, size_t size )
{
    fuzz::TempFile file( data, size, ".sav" );
    if ( file.path().empty() ) {
        return 0;
    }

    Maps::FileInfo info;
    (void)Game::LoadSAV2FileInfo( file.path(), info );
    return 0;
}
