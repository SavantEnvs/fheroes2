// Fuzzes the fheroes2 "resurrection" map format (.fh2m, user-shared maps): the full loader
// Maps::Map_Format::loadMap, the header-only Maps::Map_Format::loadBaseMap, and the scenario-list scan
// Maps::FileInfo::readResurrectionMap that the game runs on every file in maps/ (map_format_info.cpp,
// maps_fileinfo.cpp; the map body goes through Compression::unzipStream in zzlib.cpp).
#include <cstddef>
#include <cstdint>

#include "fuzz_common.h"
#include "game_language.h"
#include "map_format_info.h"
#include "maps_fileinfo.h"

extern "C" int LLVMFuzzerTestOneInput( const uint8_t * data, size_t size )
{
    fuzz::TempFile file( data, size, ".fh2m" );
    if ( file.path().empty() ) {
        return 0;
    }

    {
        Maps::Map_Format::MapFormat map;
        (void)Maps::Map_Format::loadMap( file.path(), map );
    }
    {
        Maps::Map_Format::BaseMapFormat base;
        (void)Maps::Map_Format::loadBaseMap( file.path(), base );
    }
    {
        Maps::FileInfo info;
        (void)info.readResurrectionMap( file.path(), false, fheroes2::SupportedLanguage::English );
    }

    return 0;
}
