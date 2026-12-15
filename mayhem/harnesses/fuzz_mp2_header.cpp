// Fuzzes the original-game map header parser Maps::FileInfo::readMP2Map (maps_fileinfo.cpp), which the
// game runs on every .mp2/.mx2 file in its maps directory to build the scenario list (players, win/loss
// conditions, name and description).
#include <cstddef>
#include <cstdint>

#include "fuzz_common.h"
#include "maps_fileinfo.h"

extern "C" int LLVMFuzzerTestOneInput( const uint8_t * data, size_t size )
{
    fuzz::TempFile file( data, size, ".mp2" );
    if ( file.path().empty() ) {
        return 0;
    }

    Maps::FileInfo forGame;
    (void)forGame.readMP2Map( file.path(), false );
    Maps::FileInfo forEditor;
    (void)forEditor.readMP2Map( file.path(), true );

    return 0;
}
