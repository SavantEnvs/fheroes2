// Fuzzes TIL tile sets the way the til2img tool reads them: count / width / height (LE16), the tool's
// size validation, then fheroes2::decodeTILImages (image_tool.cpp).
#include <cstddef>
#include <cstdint>
#include <vector>

#include "image.h"
#include "image_tool.h"
#include "serialize.h"

extern "C" int LLVMFuzzerTestOneInput( const uint8_t * data, size_t size )
{
    const std::vector<uint8_t> in( data, data + size );
    ROStreamBuf stream( in );

    const uint16_t spritesCount = stream.getLE16();
    if ( spritesCount == 0 ) {
        return 0;
    }
    const uint16_t spriteWidth = stream.getLE16();
    const uint16_t spriteHeight = stream.getLE16();
    const size_t spriteSize = static_cast<size_t>( spriteWidth ) * spriteHeight;
    if ( spriteSize == 0 ) {
        return 0;
    }
    // The game's TIL loader decodes the tiles in place inside the data it holds, so the tiles must fit in
    // it (ROStreamBuf::getRaw would allocate the declared size before clamping).
    if ( spriteSize * spritesCount > stream.size() ) {
        return 0;
    }
    const std::vector<uint8_t> buf = stream.getRaw( spriteSize * spritesCount );
    if ( buf.size() != spriteSize * spritesCount ) {
        return 0;
    }

    std::vector<fheroes2::Image> sprites;
    fheroes2::decodeTILImages( buf.data(), spritesCount, spriteWidth, spriteHeight, sprites );
    return 0;
}
