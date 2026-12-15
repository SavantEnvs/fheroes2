// Fuzzes the zlib wrappers in src/engine/zzlib.cpp: Compression::unzipData with a caller-supplied
// expected size (the code upstream 87bac017e6 changed), Compression::unzipStream (the chunk format used
// by .fh2m maps, save games and high scores) and Compression::CreateImageFromZlib (H2D/ICN images).
#include <cstddef>
#include <cstdint>
#include <vector>

#include "image.h"
#include "serialize.h"
#include "zzlib.h"

extern "C" int LLVMFuzzerTestOneInput( const uint8_t * data, size_t size )
{
    if ( size < 6 ) {
        return -1;
    }

    // Bytes 0..3: the planned decompressed size the caller passes as a hint (zzlib.h: "only used to speed
    // up the decompression process"); kept below 1 MiB so a huge hint is not a trivial out-of-memory.
    // Bytes 4..5: width / height for CreateImageFromZlib (bit 7 of byte 4 selects the double layer).
    const size_t realSize = ( static_cast<size_t>( data[0] ) | ( static_cast<size_t>( data[1] ) << 8 ) | ( static_cast<size_t>( data[2] ) << 16 )
                              | ( static_cast<size_t>( data[3] ) << 24 ) )
                            % ( 1u << 20 );
    const int32_t width = data[4] % 128;
    const int32_t height = data[5] % 128;
    const uint8_t * payload = data + 6;
    const size_t payloadSize = size - 6;

    const std::vector<uint8_t> out = Compression::unzipData( payload, payloadSize, realSize );
    (void)out;

    {
        const std::vector<uint8_t> in( data, data + size );
        ROStreamBuf input( in );
        RWStreamBuf output;
        (void)Compression::unzipStream( input, output );
    }

    if ( width > 0 && height > 0 ) {
        const fheroes2::Image image = Compression::CreateImageFromZlib( width, height, payload, payloadSize, ( data[4] & 0x80 ) != 0 );
        (void)image;
    }

    return 0;
}
