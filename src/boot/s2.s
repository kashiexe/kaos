;
;   Copyright 2026 Kashi
;
;   Licensed under the Apache License, Version 2.0 (the "License");
;   you may not use this file except in compliance with the License.
;   You may obtain a copy of the License at
;
;       http://www.apache.org/licenses/LICENSE-2.0
;
;   Unless required by applicable law or agreed to in writing, software
;   distributed under the License is distributed on an "AS IS" BASIS,
;   WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
;   See the License for the specific language governing permissions and
;   limitations under the License.
;
;   =========== Bootloader ===========
;
;   Second stage of the bootloader.
;   This stage is responsible to setup the environment for the kernel before jumping to it.
;   Mainly: getting info from BIOS, activating A20 line, GDT, switching to protected mode and some other things.
;
;   ==================================

; loaded at 0x7E00 which is after the 512 byte-first stage of the bootloader
[BITS 16]
[ORG 0x7E00]

; known address for stage 1's boot drive (in scratch space)
%define BOOT_DRIVE 0x0500

; store VESA info for kernel
%define VESA_INFO_o 0x0510

; store availability of certain features (like CPUID) for kernel
%define CPUID_AVAILABLE 0x0530

; stores E820 mmap for kernel
; (some padding for safety, in case I decide to add more vesa info in the future)
%define mmap_entry_amt 0x0540
%define mmap_entry_size 0x0550
%define mmap_o 0x0560

; stores EDID
%define EDID_o 0x6900

; kernel size
%define KERNEL_SIZE 32768

; beginning of stage 2
s2_start:
    ; re-setup segments
    xor ax, ax
    mov ds, ax
    mov es, ax

    ; immediately get the E820 mmap from BIOS and store it in [mmap_o]
    mov si, mmap_msg
    call print_string
    call get_mmap

    ; get EDID block 
    call get_edid

    ; check if CPUID instruction is available
    call check_cpuid

    ; enable A20 (if needed)
    call enable_a20

    ; load kernel from disk
    mov ah, 0x42
    mov dl, [BOOT_DRIVE]
    mov si, disk_packet
    int 0x13
    jc .disk_error

    ; get LFB
    call lfb_init

    ; load gdt
    cli
    lgdt [gdtr]

    ; jump to protected mode
    mov eax, cr0
    or eax, 1
    mov cr0, eax

    ; far jump to protected mode (code segment is at 0x08 in GDT and offset at 0x8800 which is 2560 bytes after the start of this stage)
    jmp 0x08:0x8800

.disk_error:
    mov si, disk_error_msg
    call print_string
    jmp $       ; hang

enable_a20:
    ; check if A20 is already enabled
    call check_if_a20_enabled
    cmp al, 1
    je .is_enabled

; activates A20 line with different methods until it is enabled
.activate:
    mov si, a20_activating_msg
    call print_string

    ; first try with keyboard controller
    call keyboard
    call check_if_a20_enabled
    cmp al, 1
    je .is_enabled

    ; if not enabled, try fast A20
    call fast_a20_gate
    call check_if_a20_enabled
    cmp al, 1
    je .is_enabled

    ; if still not enabled, int 0x15
    call a20_inth15
    call check_if_a20_enabled
    cmp al, 1
    je .is_enabled

    ; if all fails, print message and hang
    jmp .failed_to_enable

; once it's enabled, just return to when was called
.is_enabled:
    mov si, a20_enabled_msg
    call print_string
    ret

; failed to enable the a20 line (just print message and hang)
.failed_to_enable:
    mov si, a20_failed_msg
    call print_string
    jmp $       ; hang


; checks if A20 line is enabled
; AL = 1 if enabled
check_if_a20_enabled:
    ; setup stack
    pushf       ; push flag
    push si
    push di
    push ds
    push es
    cli

    mov ax, 0x0000  ; ds:si -> 0x0000:0x0500 (scratch space)
    mov ds, ax
    mov si, 0x0500

    not ax          ; es:si -> 0xffff:0x0510 (because of +0x0510, it becomes the same place but 0xffff+0x0010 above it (relative to 0x0500))
    mov es, ax
    mov di, 0x0510

    ; save the buffers from both locations before comparing
    mov al, [ds:si]
    mov [.buffer_below_mb], al
    mov al, [es:di]
    mov [.buffer_above_mb], al

    ; now compare bytes in the different locations
    mov ah, 1
    mov byte [ds:si], 0
    mov byte [es:di], 1
    mov al, [ds:si]
    cmp al, [es:di]
    jne .exit
    dec ah

.exit:
    ; restoring the original bytes (because we modified them and it's good practice to restore)
    mov al, [.buffer_below_mb]
    mov [ds:si], al
    mov al, [.buffer_above_mb]
    mov [es:di], al
    shr ax, 8                   ; move result from ah to al register and clean ah

    ; now pop all stack in order
    pop es
    pop ds 
    pop di
    pop si
    popf
    ret

.buffer_below_mb db 0
.buffer_above_mb db 0

; different A20 activation methods

; first method: through keyboard controller (8042 chip)
keyboard:
    ; the flow to activate the A20 line through the keyboard controller is as follows:
    ; disable interrupts -> disable keyboard -> read output port -> save res -> write next byte to output port -> activate A20 -> activate keyboard -> enable interrupts
    cli

    ; disable keyboard
    call a20_kb_wait
    mov al, 0xAD
    out 0x64, al

    ; read controller output port
    call a20_kb_wait
    mov al, 0xD0
    out 0x64, al

    ; save response byte
    call a20_kb_wait_response
    in al, 0x60
    push ax

    ; write next byte to output port
    call a20_kb_wait
    mov al, 0xD1
    out 0x64, al

    ; activate A20
    call a20_kb_wait
    pop ax
    or al, 2
    out 0x60, al

    ; activate keyboard
    call a20_kb_wait
    mov al, 0xAE
    out 0x64, al

    ; reactivate interrupts
    call a20_kb_wait
    sti
    ret
    
; wait until the input buffer is empty
a20_kb_wait:
    in al, 0x64
    test al, 2
    jnz a20_kb_wait
    ret

; wait until response byte arrives
a20_kb_wait_response:
    in al, 0x64
    test al, 1
    jz a20_kb_wait_response
    ret


; another method to activate the A20 line is through the fast A20 gate (only IF supported, though, which we need to check as it could do something else on unsupported systems)
fast_a20_gate:
    ; check if fast A20 is supported by checking bit 1 of port 0x92 (0x10 = fast a20 gate)
    in al, 0x92
    test al, 2
    jz .not_supported

    ; if supported, just set bit 1 of port 0x92 to enable A20 line
    in al, 0x92
    or al, 2
    out 0x92, al
    ret

.not_supported:
    ret


; some older BIOSes provide a function at int 0x15 to enable the A20 line
a20_inth15:
    ; query A20 support
    mov ax, 0x2403 
    int 0x15
    jc .ns          ; not supported
    test ah, ah
    jnz .ns

    ; if this is hit, that means a20 was already tested for not being activated, so we can skip 0x2402 query

    ; activating A20 line
    mov ax, 0x2401
    int 0x15
    jc .failed      ; failed to activate
    test ah, ah
    jnz .failed
    ret

; if one of the below is hit, just return and try the last method
.failed:
.ns:
    ret

; get EDID block
get_edid:
    ; get EDID block through int 0x10
    mov ax, 0x4F15
    xor bx, bx
    xor cx, cx          ; primary controller
    mov es, bx          ; required by VESA
    xor di, di
    int 0x10

    ; is not supported?
    cmp ax, 0x004F
    jne .unsupported

    ; read EDID block from es:di to [EDID_o]
    mov ax, 0x4F15
    mov bx, 1
    xor cx, cx
    xor dx, dx          ; block 0
    mov di, EDID_o
    int 0x10

    ; check if failed
    cmp ax, 0x004F
    jne .failed

    mov si, edid_msg
    call print_string
    ret

.unsupported:
    mov si, edid_unsupported_msg
    call print_string
    ret

.failed:
    mov si, edid_failed_msg
    call print_string
    ret

; LFB initialization
lfb_init:
    push bp
    mov bp, sp

    ; get vbe info
    mov ax, 0x4F00
    mov di, 0x7000 ; temp buffer for vbe info
    int 0x10
    cmp ax, 0x004F
    jne .failed

    ; find the mode we want (1024x768x32bpp)
    call find_vbe_mode
    jc .failed

    ; get vbe mode info
    mov ax, 0x4F01
    mov cx, [vbe_mode]
    mov di, 0x7200 ; temp buffer for vbe mode info
    int 0x10
    cmp ax, 0x004F
    jne .failed

    ; save pitch
    mov ax, [0x7200 + 16]
    mov [VESA_INFO_o + 0], ax

    ; save width
    mov ax, [0x7200 + 18]
    mov [VESA_INFO_o + 2], ax

    ; save height
    mov ax, [0x7200 + 20]
    mov [VESA_INFO_o + 4], ax

    ; save bpp
    mov al, [0x7200 + 25]
    mov [VESA_INFO_o + 6], al

    ; save addr
    mov eax, [0x7200 + 40]
    mov [VESA_INFO_o + 7], eax

    ; set vbe mode
    mov ax, 0x4F02

    ; enable LFB (bit 14) on vbe mode
    mov bx, [vbe_mode]
    or bx, 0x4000
    int 0x10
    cmp ax, 0x004F
    jne .failed

    pop bp
    ret

.failed:
    pop bp
    mov si, vesa_failed
    call print_string
    ret

; leave number in [vbe_mode]
; we already have vbeinfoblock at 0x7000, so we can just check the list of modes there
find_vbe_mode:
    mov si, [0x7000 + 0x0E] ; pointer to list of modes (list offset)
    mov ax, [0x7000 + 0x10] ; number of modes (list segment)
    mov fs, ax

.next:
    mov cx, [fs:si] ; get mode number
    add si, 2       ; increment to next mode in list
    cmp cx, 0xFFFF  ; end of list
    je .none

    ; check temp buffer for mode info
    push cx
    push si
    push fs

    mov ax, 0x4F01
    mov di, 0x7200
    int 0x10
    pop fs
    pop si
    pop cx

    cmp ax, 0x004F
    jne .next

    mov ax, [0x7200]    ; get mode attributes
    and ax, 0x91        ; bit0 support, bit4 graphics, bit7 LFB
    cmp ax, 0x91
    jne .next

    cmp word [0x7200 + 18], 1024 ; check width
    jne .next
    cmp word [0x7200 + 20], 768  ; check height
    jne .next
    cmp byte [0x7200 + 25], 32   ; check bpp
    jne .next

    ; found the mode number
    mov [vbe_mode], cx
    clc
    ret

.none:
    stc
    ret


; get memory map for kernel (E820)
get_mmap:
    ; save address to store the memory map
    mov di, mmap_o

    ; ebx at 0 for first entry and bp is the entry counter
    xor ebx, ebx
    xor bp, bp

.next:
    ; reload ax every interation 
    mov ax, 0xE820
    mov edx, 0x534D4150
    mov ecx, 24             ; ACPI 3.X says that the buffer size should be 24 bytes
    int 0x15

    ; error/end of list check
    jc .done

    ; BIOS must return signature "SMAP" in eax
    cmp eax, 0x534D4150
    jne .done

    ; some BIOSes return less than 24 bytes
    test ecx, ecx
    jz .skip

    ; increment entry counter and add the actual size of the entry to di
    inc bp
    add di, cx
    mov [mmap_entry_size], cx

.skip:
    ; if ebx is 0, that means it's the last entry
    test ebx, ebx
    jnz .next

.done:
    ; save number of entries, print done message and return
    mov [mmap_entry_amt], bp
    mov si, mmap_done_msg
    call print_string
    ret


; check if CPUID instruction is available
check_cpuid:
    ; test ID bit at 0x200000 of EFLAGS register
    pushfd
    pushfd
    xor dword [esp], 0x200000
    popfd
    pushfd
    pop eax
    xor eax, [esp]
    popfd
    and eax, 0x200000
    jz .not_available

    ; available so set the byte at [CPUID_AVAILABLE] to 1
    mov byte [CPUID_AVAILABLE], 1
    ret

; cpuid not available
.not_available:
    mov byte [CPUID_AVAILABLE], 0
    ret

; --- Utilities ---

; prints string at si until null terminator
print_string:
    ; print string in si
    mov ah, 0x0E
.next_char:
    lodsb
    cmp al, 0
    je .done
    int 0x10
    jmp .next_char
.done:
    ret

; --- Messages & data ---
mmap_msg db "[Bootloader] Retrieving memory map through E820...", 10, 13, 0
mmap_done_msg db "[Bootloader] Memory map retrieved.", 10, 13, 0
a20_enabled_msg db "[Bootloader] A20 line enabled.", 10, 13, 0
a20_activating_msg db "[Bootloader] Activating A20 line...", 10, 13, 0
a20_failed_msg db "[Bootloader] Failed to enable A20 line.", 10, 13, 0
disk_error_msg db "[Bootloader] Error reading disk.", 10, 13, 0
edid_msg db "[Bootloader] Got EDID block.", 10, 13, 0
edid_unsupported_msg db "[Bootloader] EDID not supported.", 10, 13, 0
edid_failed_msg db "[Bootloader] Failed to get EDID block.", 10, 13, 0
vesa_failed db "[Bootloader] Failed to set VBE mode.", 10, 13, 0

vbe_mode dw 0

; GDT
gdt_start: dq 0x0000000000000000, 0x00CF9A000000FFFF, 0x00CF92000000FFFF, 0x00CFFA000000FFFF, 0x00CFF2000000FFFF
gdt_end db 0
gdtr: 
    dw gdt_end - gdt_start - 1
    dd gdt_start

; data for disk packet to load kernel from disk
align 4
disk_packet:
    db 0x10                     ; size of the packet
    db 0                        ; reserved (must be 0)
    dw KERNEL_SIZE / 512        ; sectors to read
    dw 0x0000                   ; offset
    dw 0x1000                   ; segment
    dq 7                        ; start LBA sector to read from


; pad to 2560 bytes (5 sectors, each sector 512 bytes)
times 2560-($-$$) db 0