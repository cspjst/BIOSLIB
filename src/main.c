/**
 *  @author      Jeremy Simon Thornton
 *  @copyright   2026 Jeremy Simon Thornton
 */
#include <stdio.h>
#include "TEST/test_bios.h"
#include "TEST/test_bios_keyboard_handler.h"

int main() {
    printf("BIOSLIB tests\n");
    test_bios_keyboard_handler();
    //test_bios();
    return 0;
}
