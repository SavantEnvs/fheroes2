// Fuzzes ICN sprite archives the way the icn2img tool reads them: sprite count / total size, the ICNHeader
// table (operator>> in agg_file.cpp), then the RLE sprite decoder fheroes2::decodeICNSprite
// (image_tool.cpp) on every sprite.
#include <cstddef>
#include <cstdint>
#include <vector>

#include "agg_file.h"
#include "image.h"
#include "image_tool.h"
#include "serialize.h"

extern "C" int LLVMFuzzerTestOneInput( const uint8_t * data, size_t size )
{
    const std::vector<uint8_t> in( data, data + size );
    ROStreamBuf stream( in );

    const uint16_t spritesCount = stream.getLE16();
    const uint32_t totalSize = stream.getLE32();
    const size_t beginPos = stream.tell();

    std::vector<fheroes2::ICNHeader> headers( spritesCount );
    for ( fheroes2::ICNHeader & header : headers ) {
        stream >> header;
    }

    for ( uint16_t i = 0; i < spritesCount; ++i ) {
        const fheroes2::ICNHeader & header = headers[i];
        stream.seek( beginPos + header.offsetData );

        // Same size computation as src/tools/icn2img.cpp.
        const uint32_t dataSize = ( i + 1 < spritesCount ? headers[i + 1].offsetData - header.offsetData : totalSize - header.offsetData );
        // The game decodes sprites in place inside the ICN body it holds in memory, so a sprite can never
        // extend past the data (ROStreamBuf::getRaw would allocate the declared size before clamping).
        if ( dataSize == 0 || dataSize > stream.size() ) {
            continue;
        }
        const std::vector<uint8_t> buf = stream.getRaw( dataSize );
        if ( buf.size() != dataSize ) {
            continue;
        }
        const fheroes2::Sprite sprite = fheroes2::decodeICNSprite( buf.data(), buf.data() + dataSize, header );
        (void)sprite;
    }

    return 0;
}
