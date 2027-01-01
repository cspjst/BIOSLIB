/**
 * A test to try by hand for bios_keyboard_handler. Written by Claude.
 */
#ifndef TEST_BIOS_KEYBOARD_HANDLER_H
#define TEST_BIOS_KEYBOARD_HANDLER_H

/**
 * hold and tap keys: shows the scan codes held down now, and how many times any key was pressed; ESC quits
 * a held key must stay on the line until it is let go, several can show at once, and holding one counts as one press
 */
void test_bios_keyboard_handler();

#endif
