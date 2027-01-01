/**
 *  @author      Jeremy Simon Thornton
 *  @copyright   2027 Jeremy Simon Thornton
 */
#include "bios_keyboard_handler.h"

#include <string.h>

#include "bios_keyboard_services.h"

#define KEYS    128                     // a scan code is 7 bits, and the 8th says the key went up

typedef void (__far* handler_t)();

static handler_t old_keyboard;          // INT 9 before us
static handler_t old_terminate;         // where DOS was to go when the program ends
static bool installed;
static uint8_t last_code;
static volatile uint8_t down[KEYS];
static volatile uint32_t pressed_in[KEYS];      // the frame each key last went down in
static volatile uint32_t frame;                 // 32 bits, as 16 would come round again in 18 minutes

/**
 * INT 9: note the key, then go on to the old handler, which still finds the scan code at port 60h
 * the 4 bytes made at the top of the stack hold the old handler's address, for RETF to go to
 */
static void __declspec(naked) __far on_key() {
    __asm {
        .8086
        // 1. put the old handler's address where RETF will find it
        sub     sp, 4                       ; room for old_keyboard
        push    bp
        mov     bp, sp                      ; [bp+2] offset, [bp+4] segment
        push    ax
        push    bx
        push    ds
        mov     ax, seg down
        mov     ds, ax                      ; DS -> our data
        mov     ax, word ptr old_keyboard
        mov     [bp + 2], ax
        mov     ax, word ptr old_keyboard + 2
        mov     [bp + 4], ax
        // 2. which key?
        in      al, 60h                     ; AL = scan code, bit 7 set if it went up
        mov     ah, last_code               ; AH = the code before it
        mov     last_code, al
        cmp     al, 0E0h                    ; E0h and above are an AT keyboard's prefixes and messages
        jae     DONE
        mov     bl, al
        and     bx, 7Fh                     ; BX = key
        cmp     ah, 0E0h                    ; after the E0h prefix
        jne     KEY
        cmp     bl, 2Ah                     ; a shift is not a key
        je      DONE                        ; AT keyboards send it round the grey arrows
        cmp     bl, 36h
        je      DONE
        // 3. up or down?
KEY:    test    al, 80h
        jnz     UP
        cmp     byte ptr down[bx], 0
        jne     DONE                        ; down already, so only repeating
        mov     byte ptr down[bx], 1
        shl     bx, 1                       ; BX dword pointer
        shl     bx, 1
        mov     ax, word ptr frame          ; stamp it with this frame
        mov     word ptr pressed_in[bx], ax
        mov     ax, word ptr frame + 2
        mov     word ptr pressed_in[bx + 2], ax
        jmp     DONE
UP:     mov     byte ptr down[bx], 0
        // 4. on to the old handler
DONE:   pop     ds
        pop     bx
        pop     ax
        pop     bp
        retf                                ; to old_keyboard, the stack as the interrupt left it
    }
}

/**
 * DOS jumps here when the program has ended, however it ended, on its way back to COMMAND.COM
 * our memory has been given back, but nothing has had the chance to use it yet; no DOS calls
 */
static void __declspec(naked) __far on_terminate() {
    __asm {
        .8086
        // 1. put DOS's own address where RETF will find it
        sub     sp, 4                       ; room for old_terminate
        push    bp
        mov     bp, sp                      ; [bp+2] offset, [bp+4] segment
        pushf
        push    ax
        push    ds
        push    es
        mov     ax, seg old_terminate
        mov     ds, ax                      ; DS -> our data
        mov     ax, word ptr old_terminate
        mov     [bp + 2], ax
        mov     ax, word ptr old_terminate + 2
        mov     [bp + 4], ax
        // 2. give INT 9 back, if it is still ours
        xor     ax, ax
        mov     es, ax                      ; ES -> interrupt table
        cli
        mov     ax, offset on_key
        cmp     es:[24h], ax
        jne     DONE
        mov     ax, cs
        cmp     es:[26h], ax
        jne     DONE
        mov     ax, word ptr old_keyboard
        mov     es:[24h], ax
        mov     ax, word ptr old_keyboard + 2
        mov     es:[26h], ax
        // 3. on to where DOS was going
DONE:   pop     es
        pop     ds
        pop     ax
        popf
        pop     bp
        retf                                ; to old_terminate
    }
}

void bios_keyboard_handler_install() {
    if (installed) return;
    memset((void*)down, 0, sizeof(down));
    memset((void*)pressed_in, 0, sizeof(pressed_in));
    frame = 2;                              // so that 0 is never the last frame
    last_code = 0;
    __asm {
        .8086
        push    es
        push    ds
        mov     ax, seg old_keyboard        ; DS is scratch in Watcom, so it may point anywhere
        mov     ds, ax                      ; DS -> our data
        // 1. hook the terminate address in the PSP
        mov     ah, 51h                     ; DOS get PSP
        int     21h
        mov     es, bx                      ; ES -> PSP
        mov     ax, es:[0Ah]                ; the terminate address, where DOS goes at the end
        mov     word ptr old_terminate, ax
        mov     ax, es:[0Ch]
        mov     word ptr old_terminate + 2, ax
        mov     word ptr es:[0Ah], offset on_terminate
        mov     es:[0Ch], cs
        // 2. hook INT 9
        xor     ax, ax
        mov     es, ax                      ; ES -> interrupt table
        cli
        mov     ax, es:[24h]                ; INT 9 at 9 x 4
        mov     word ptr old_keyboard, ax
        mov     ax, es:[26h]
        mov     word ptr old_keyboard + 2, ax
        mov     word ptr es:[24h], offset on_key
        mov     es:[26h], cs
        sti
        pop     ds
        pop     es
    }
    installed = true;
}

bool bios_keyboard_handler_remove() {
    uint8_t removed = 0;
    if (!installed) return true;
    __asm {
        .8086
        push    es
        push    ds
        mov     ax, seg old_keyboard        ; DS is scratch in Watcom, so it may point anywhere
        mov     ds, ax                      ; DS -> our data
        // 1. is INT 9 still ours?
        xor     ax, ax
        mov     es, ax                      ; ES -> interrupt table
        cli
        mov     ax, offset on_key
        cmp     es:[24h], ax
        jne     DONE
        mov     ax, cs
        cmp     es:[26h], ax
        jne     DONE
        // 2. give it back
        mov     ax, word ptr old_keyboard
        mov     es:[24h], ax
        mov     ax, word ptr old_keyboard + 2
        mov     es:[26h], ax
        sti
        // 3. and the terminate address
        mov     ah, 51h                     ; DOS get PSP
        int     21h
        mov     es, bx                      ; ES -> PSP
        mov     ax, word ptr old_terminate
        mov     es:[0Ah], ax
        mov     ax, word ptr old_terminate + 2
        mov     es:[0Ch], ax
        mov     removed, 1
DONE:   sti
        pop     ds
        pop     es
    }
    if (!removed) return false;
    installed = false;
    memset((void*)down, 0, sizeof(down));
    memset((void*)pressed_in, 0, sizeof(pressed_in));
    return true;
}

void bios_keyboard_next_frame() {
    __asm {
        .8086
        push    ds
        mov     ax, seg frame
        mov     ds, ax                      ; DS -> our data
        cli                                 ; on_key mustn't see one word without the other
        add     word ptr frame, 1
        adc     word ptr frame + 2, 0
        sti
        pop     ds
    }
}

bool bios_is_key_down(bios_keyboard_scan_code_t key) {
    return down[key];
}

bool bios_is_key_pressed(bios_keyboard_scan_code_t key) {
    return pressed_in[key] == frame - 1;
}

void bios_keyboard_flush() {
    bios_key_status_t status;
    bios_key_t key;
    for (bios_get_keystroke_status(&status); status.pressed; bios_get_keystroke_status(&status))
        bios_wait_for_keystroke_and_read(&key);
}
