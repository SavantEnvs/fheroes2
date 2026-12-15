// Fuzzes the monster animation (FRM BIN) parser Bin_Info::MonsterAnimInfo (src/fheroes2/agg/bin_info.cpp).
// The game builds one from the "<MONSTER>FRM.BIN" entry of the AGG archive (AGG::getDataFromAggFile) for
// the monster being shown in battle, then checks isValid() and uses the animation, frame-offset and
// projectile tables. The first input byte selects which real monster the data is loaded for (the
// constructor applies per-monster fix-ups and upgrade speed adjustments); the rest is the BIN entry.
#include <cstddef>
#include <cstdint>
#include <vector>

#include "bin_info.h"
#include "monster.h"

extern "C" int LLVMFuzzerTestOneInput( const uint8_t * data, size_t size )
{
    if ( size < 1 ) {
        return -1;
    }

    // MonsterAnimInfo is only ever built for a real monster: PEASANT (UNKNOWN + 1) .. WATER_ELEMENT.
    const int monsterID = Monster::UNKNOWN + 1 + ( data[0] % Monster::WATER_ELEMENT );
    const std::vector<uint8_t> bytes( data + 1, data + size );

    const Bin_Info::MonsterAnimInfo info( monsterID, bytes );
    if ( !info.isValid() ) {
        return 0;
    }

    for ( size_t anim = Bin_Info::MonsterAnimInfo::MOVE_START; anim <= Bin_Info::MonsterAnimInfo::SHOOT3_END; ++anim ) {
        (void)info.hasAnim( anim );
    }
    // The battle code picks the projectile sprite from the shooting angle (degrees).
    for ( const double angle : { -90.0, -45.0, 0.0, 30.0, 45.0, 90.0 } ) {
        (void)info.getProjectileID( angle );
    }

    return 0;
}
