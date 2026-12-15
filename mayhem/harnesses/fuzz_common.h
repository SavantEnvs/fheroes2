// Shared helpers for the fheroes2 fuzz harnesses.
#pragma once

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <unistd.h>

namespace fuzz
{
    // Writes the input into a fresh scratch file under $TMPDIR (fallback /tmp); the loaders under test
    // take a file path (StreamFile). The file is removed when the object goes out of scope.
    class TempFile
    {
    public:
        TempFile( const uint8_t * data, size_t size, const char * suffix )
        {
            const char * dir = getenv( "TMPDIR" );
            if ( dir == nullptr || *dir == '\0' ) {
                dir = "/tmp";
            }
            const std::string sfx( suffix );
            std::string tmpl = std::string( dir ) + "/fheroes2-fuzz-XXXXXX" + sfx;
            const int fd = mkstemps( &tmpl[0], static_cast<int>( sfx.size() ) );
            if ( fd < 0 ) {
                return;
            }
            size_t written = 0;
            while ( written < size ) {
                const ssize_t r = write( fd, data + written, size - written );
                if ( r <= 0 ) {
                    break;
                }
                written += static_cast<size_t>( r );
            }
            close( fd );
            _path = tmpl;
            if ( written != size ) {
                unlink( _path.c_str() );
                _path.clear();
            }
        }

        ~TempFile()
        {
            if ( !_path.empty() ) {
                unlink( _path.c_str() );
            }
        }

        TempFile( const TempFile & ) = delete;
        TempFile & operator=( const TempFile & ) = delete;

        const std::string & path() const
        {
            return _path;
        }

    private:
        std::string _path;
    };
}
