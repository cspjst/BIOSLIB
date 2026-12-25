/**
* @author      Jeremy Simon Thornton
* @copyright   2024 Jeremy Simon Thornton
*
*/
#include "bios_memory_services.h"

#pragma disable_message(107)    // the result is left in AX/AL by the __asm block
unsigned short bios_get_startup_memory_kb() {
    __asm {
        .8086
        int     BIOS_MEMORY_SERVICES    ; Returns KB of base memory in AX
    }
}
#pragma enable_message(107)
