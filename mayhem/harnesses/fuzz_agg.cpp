// Fuzzes the AGG archive reader fheroes2::AGGFile (agg_file.cpp): open() parses the entry table and the
// trailing 15-byte name table; read() is then asked for a few well-known names and for the name in the
// last name-table slot of the input, so a self-consistent archive gets an entry read back.
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "agg_file.h"
#include "fuzz_common.h"

extern "C" int LLVMFuzzerTestOneInput( const uint8_t * data, size_t size )
{
    fuzz::TempFile file( data, size, ".agg" );
    if ( file.path().empty() ) {
        return 0;
    }

    fheroes2::AGGFile agg;
    if ( !agg.open( file.path() ) ) {
        return 0;
    }

    static const char * const names[] = { "heroes.icn", "kb.pal", "ground32.til", "kb.bmp", "objnmul2.icn" };
    for ( const char * name : names ) {
        (void)agg.read( name );
    }

    if ( size >= 15 ) {
        std::string name( reinterpret_cast<const char *>( data + size - 15 ), 15 );
        name = name.substr( 0, name.find( '\0' ) );
        for ( char & c : name ) {
            if ( c >= 'A' && c <= 'Z' ) {
                c = static_cast<char>( c - 'A' + 'a' );
            }
        }
        (void)agg.read( name );
    }

    return 0;
}
