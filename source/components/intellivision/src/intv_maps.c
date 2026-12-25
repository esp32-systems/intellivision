// *******************************************************************************************
//
//      intv_maps.c : raw cartridge layouts by CRC-32, made by source/scripts/makemaps.py : do not edit.
//      Items : AAAA+NNNN (ROM, NNNN words at AAAA), with pN (page N), rAAAA+NNNN (8 bit RAM),
//      noecs (no ECS hardware : it needs the ECS ROM, which is not used).
//
// *******************************************************************************************

#include <stdint.h>
#include <stddef.h>

const struct { uint32_t crc;const char *layout; } cartMaps[] = {
    { 0x07FB9435,"5000+2000 D000+1000" },                     // TRON - Solar Sailer (Mattel)
    { 0x095638C0,"5000+2000 9000+2000 rD000+0800" },          // Triple Challenge (Intv Corp)
    { 0x0B50A367,"5000+2000 D000+1000 noecs" },               // Mr. Basic Meets Bits 'N Bytes (Mattel)
    { 0x0BF464C6,"5000+2000 9000+2000" },                     // Chip Shot - Super Pro Golf (Intv Corp)
    { 0x10D721CA,"5000+2000" },                               // Song Player - Take on Me 6 (PD)
    { 0x13EE56F1,"5000+2000 9000+2000" },                     // Diner (Intv Corp)
    { 0x13FF363C,"4800+2000" },                               // Atlantis (Imagic) [!]
    { 0x159AF7F7,"5000+3000 9000+1000" },                     // Dig Dug (Intv Corp)
    { 0x16BFB8EB,"5000+2000 9000+2000" },                     // Super Pro Decathlon (Intv Corp)
    { 0x32076E9D,"5000+2000 9000+2000" },                     // Super Pro Football (Intv Corp)
    { 0x32697B72,"5000+2000 D000+1000" },                     // Bomb Squad (Mattel) [!]
    { 0x3289C8BA,"5000+2000 9000+2000" },                     // Commando (Mattel)
    { 0x3784DC52,"5000+2000" },                               // Space Spartans (Mattel) [!]
    { 0x3825C25B,"5000+2000 rD000+0800" },                    // Land Battle (Mattel)
    { 0x437C0E2D,"5000+2000 9000+2000" },                     // Song Player - Secret Agent Man (PD)
    { 0x4422868E,"5000+2000 D000+2000" },                     // King of the Mountain (Mattel)
    { 0x4B23A757,"5000+3000" },                               // Congo Bongo (Sega)
    { 0x4CC46A04,"5000+2000 D000+2000" },                     // Championship Tennis (Mattel)
    { 0x515E1D7E,"5000+2000 9000+2000" },                     // Body Slam - Super Pro Wrestling (Intv Corp)
    { 0x5914220A,"5000+2000" },                               // Song Player - Nut Trep (PD)
    { 0x5E3130E1,"5000+2000 9000+1000" },                     // Song Player - Copacabana (PD)
    { 0x5E6A8CD8,"4800+2000" },                               // Demon Attack (Imagic) [!]
    { 0x6802B191,"5000+2000 9000+2000" },                     // Deep Pockets - Super Pro Pool and Billiards (Realtime) [!]
    { 0x6A02C7E8,"5000+2000 D000+1000" },                     // Intellivision - Intelligent Television Demo International #5859 (Mattel)
    { 0x6E4E8EB4,"5000+3000" },                               // Pac-Man (Intv Corp)
    { 0x71F5BE4E,"5000+2000 9000+2000" },                     // Song Player - Nut Waltz (PD)
    { 0x7217CA7B,"7000+1000" },                               // IMI Test Cart (Mattel) [!]
    { 0x72C2A343,"5000+2000 9000+2000" },                     // Song Player - Back in the USSR (PD)
    { 0x752FD927,"5000+2000 rD000+0800" },                    // USCF Chess (Mattel)
    { 0x800B572F,"5000+2000 9000+2000" },                     // Slam Dunk - Super Pro Basketball (Intv Corp)
    { 0x82D2E346,"5000+2000" },                               // Song Player - Nut March (PD)
    { 0x8AD19AB3,"5000+2000 D000+1000" },                     // B-17 Bomber (Mattel) [!]
    { 0x9D57498F,"5000+2000 D000+1000 noecs" },               // Mind Strike! (Mattel) [!]
    { 0xA12C27E1,"5000+2000 D000+2000 F000+1000 F000+1000p1 noecs" }, // World Series Major League Baseball (2)
    { 0xA21C31C3,"5000+3000" },                               // Pac-Man (Atarisoft)
    { 0xA3ACD160,"5000+2000 D000+2000" },                     // Intellivision - Intelligent Television Demo #5853 (Mattel)
    { 0xA4A20354,"5000+2000 D000+1000" },                     // Vectron (Mattel)
    { 0xA95021FC,"5000+2000 9000+2000" },                     // Spiker! - Super Pro Volleyball (Intv Corp)
    { 0xB45633CF,"5000+2000 D000+1000" },                     // All-Star Major League Baseball (Mattel)
    { 0xB745C1CA,"5000+2000 9000+2000" },                     // Stadium Mud Buggies (Intv Corp)
    { 0xBB939881,"5000+2000 9000+2000" },                     // Pole Position (Intv Corp)
    { 0xBEF0B0C7,"5000+2000 D000+1000 noecs" },               // Mr. Basic Meets Bits 'N Bytes (Mattel) [!]
    { 0xC047D487,"4800+2000" },                               // Beauty and the Beast (Imagic) [!]
    { 0xC2063C08,"5000+2000 D000+2000 F000+1000 F000+1000p1 noecs" }, // World Series Major League Baseball
    { 0xC83EEA4C,"5000+1000 7000+1000" },                     // Intellivision Test Cartridge and Baseball (Mattel)
    { 0xC91B1D79,"5000+2000" },                               // Song Player - Creep (PD)
    { 0xCC6F4F90,"5000+2000" },                               // Song Player - Too Sexy (PD)
    { 0xCE8FC699,"5000+2000 9000+2000 r8800+0800 noecs" },    // Game Factory
    { 0xD1D352A0,"5000+2000 9000+2000 D000+1000 F000+1000" }, // Tower of Doom (Intv Corp)
    { 0xD5363B8C,"6000+2000" },                               // Centipede (Atarisoft)
    { 0xD7C5849C,"5000+2000 D000+1000" },                     // Pinball (Mattel)
    { 0xD8F99AA2,"5000+3000" },                               // Defender (Atarisoft)
    { 0xDA5D77EA,"5000+2000" },                               // Song Player - Take on Me 3 (PD)
    { 0xE5D1A8D2,"5000+2000 D000+1000 F000+1000 noecs" },     // Number Jumble
    { 0xE806AD91,"4800+2000" },                               // Microsurgeon (Imagic) [!]
    { 0xE9E3F60D,"5000+2000 9000+2000 noecs" },               // Scooby Doo's Maze Chase (Mattel)
    { 0xEE5F1BE2,"5000+2000 D000+1000 noecs" },               // Jetsons, The - Ways With Words (Mattel)
    { 0xFCF06A8B,"5000+2000" },                               // Song Player - Nut Reed (PD)
    { 0xFF68AA22,"5000+2000 D000+1000 noecs" },               // Melody Blaster (Mattel) [!]
    { 0xFF83FF80,"5000+2000 9000+3000 D000+1000" },           // Hover Force (Intv Corp)
    { 0,NULL }
};
