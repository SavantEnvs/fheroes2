// Fuzzes the in-engine BMP decoder fheroes2::decodeBMPFile (image_tool.cpp), used on the BMP entries of
// AGG archives.
#include <cstddef>
#include <cstdint>
#include <vector>

#include "image.h"
#include "image_tool.h"

extern "C" int LLVMFuzzerTestOneInput( const uint8_t * data, size_t size )
{
    const std::vector<uint8_t> buf( data, data + size );
    const fheroes2::Sprite sprite = fheroes2::decodeBMPFile( buf );
    (void)sprite;
    return 0;
}
