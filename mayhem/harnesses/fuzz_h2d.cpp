// Fuzzes the H2D archive reader (src/engine/h2d_file.cpp) along the path h2dmgr's "extract" takes:
// H2DReader::open, getFile for every entry (zlib-compressed entries go through Compression::unzipData)
// and readImageFromH2D for the .image entries.
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "fuzz_common.h"
#include "h2d_file.h"
#include "image.h"

extern "C" int LLVMFuzzerTestOneInput( const uint8_t * data, size_t size )
{
    fuzz::TempFile file( data, size, ".h2d" );
    if ( file.path().empty() ) {
        return 0;
    }

    fheroes2::H2DReader reader;
    if ( !reader.open( file.path() ) ) {
        return 0;
    }

    for ( const std::string & name : reader.getAllFileNames() ) {
        const std::vector<uint8_t> buf = reader.getFile( name );
        (void)buf;
        if ( name.size() > 6 && name.compare( name.size() - 6, 6, ".image" ) == 0 ) {
            fheroes2::Sprite sprite;
            (void)fheroes2::readImageFromH2D( reader, name, sprite );
        }
    }

    return 0;
}
