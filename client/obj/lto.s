	.section	.text,"ax",@progbits
	.assume	ADL = 1
	.file	"llvm-link"
	.section	.text._main,"ax",@progbits
	.globl	_main                           ; -- Begin function main
	.type	_main,@function
_main:                                  ; @main
; %bb.0:
	ld	hl, -123
	call	__frameset
	lea	hl, ix - 52
	ld	(ix - 111), hl
	lea	hl, ix - 79
	ld	(ix - 114), hl
	lea	hl, ix - 105
	ld	(ix - 117), hl
	ld	iy, -3145600
	call	_os_ClrLCD
	call	_os_HomeUp
	call	_os_DrawStatusBar
	call	_os_DisableCursor
	ld	de, 216
	or	a, a
	sbc	hl, hl
	push	hl
	pop	bc
	.local	.LBB0_1
.LBB0_1:                                ; =>This Inner Loop Header: Depth=1
	push	bc
	pop	hl
	or	a, a
	sbc	hl, de
	jr	z, .LBB0_3
; %bb.2:                                ;   in Loop: Header=BB0_1 Depth=1
	ld	hl, _log_lines
	add	hl, bc
	ld	(hl), 32
	push	hl
	pop	iy
	inc	iy
	lea	de, iy + 0
	push	hl
	pop	iy
	ld	(ix - 108), bc
	ld	bc, 25
	ldir
	ld	(iy + 26), 0
	ld	hl, (ix - 108)
	ld	de, 27
	add	hl, de
	push	hl
	pop	bc
	ld	de, 216
	jr	.LBB0_1
	.local	.LBB0_3
.LBB0_3:
	xor	a, a
	ld	(_log_col), a
	ld	hl, _.str
	push	hl
	call	_log_line
	pop	hl
	ld	hl, _.str.1
	push	hl
	call	_log_line
	pop	hl
	ld	hl, 36106
	push	hl
	or	a, a
	sbc	hl, hl
	push	hl
	push	hl
	ld	hl, _handle_usb_event
	push	hl
	call	_usb_Init
	pop	de
	pop	de
	pop	de
	pop	de
	add	hl, bc
	or	a, a
	sbc	hl, bc
	jp	nz, .LBB0_64
; %bb.4:
	ld	iy, (ix - 111)
	lea	hl, iy + 26
	ld	(ix - 108), hl
	.local	.LBB0_5
.LBB0_5:                                ; =>This Loop Header: Depth=1
                                        ;     Child Loop BB0_28 Depth 2
                                        ;     Child Loop BB0_10 Depth 2
                                        ;     Child Loop BB0_44 Depth 2
	call	_os_GetCSC
	ld	l, a
	or	a, a
	jp	nz, .LBB0_18
	.local	.LBB0_6
.LBB0_6:                                ;   in Loop: Header=BB0_5 Depth=1
	call	_usb_HandleEvents
	add	hl, bc
	or	a, a
	sbc	hl, bc
	jp	nz, .LBB0_67
; %bb.7:                                ;   in Loop: Header=BB0_5 Depth=1
	ld	a, (_rx_done)
	bit	0, a
	jp	z, .LBB0_36
; %bb.8:                                ;   in Loop: Header=BB0_5 Depth=1
	xor	a, a
	ld	(_rx_done), a
	ld	de, (_rx_status)
	sbc	hl, hl
	adc	hl, de
	jp	nz, .LBB0_34
; %bb.9:                                ;   in Loop: Header=BB0_5 Depth=1
	ld	bc, (_rx_len)
	or	a, a
	sbc	hl, hl
	ex	de, hl
	.local	.LBB0_10
.LBB0_10:                               ;   Parent Loop BB0_5 Depth=1
                                        ; =>  This Inner Loop Header: Depth=2
	push	de
	pop	hl
	or	a, a
	sbc	hl, bc
	jp	nc, .LBB0_36
; %bb.11:                               ;   in Loop: Header=BB0_10 Depth=2
	push	bc
	pop	iy
	ld	hl, _rx_buf
	ld	(ix - 120), de
	add	hl, de
	ld	d, (hl)
	ld	a, (_line_len)
	ld	e, a
	ld	bc, 0
	ld	c, e
	ld	a, d
	cp	a, 10
	jr	z, .LBB0_13
; %bb.12:                               ;   in Loop: Header=BB0_10 Depth=2
	ld	a, e
	cp	a, 63
	jr	c, .LBB0_16
	.local	.LBB0_13
.LBB0_13:                               ;   in Loop: Header=BB0_10 Depth=2
	ld	hl, _line_buf
	add	hl, bc
	ld	(hl), 0
	ld	a, e
	or	a, a
	lea	bc, iy + 0
	jr	z, .LBB0_15
; %bb.14:                               ;   in Loop: Header=BB0_10 Depth=2
	ld	hl, _line_buf
	push	hl
	call	_log_line
	pop	hl
	ld	bc, (_rx_len)
	.local	.LBB0_15
.LBB0_15:                               ;   in Loop: Header=BB0_10 Depth=2
	xor	a, a
	ld	(_line_len), a
	jr	.LBB0_17
	.local	.LBB0_16
.LBB0_16:                               ;   in Loop: Header=BB0_10 Depth=2
	inc	e
	ld	a, e
	ld	(_line_len), a
	ld	hl, _line_buf
	add	hl, bc
	ld	(hl), d
	lea	bc, iy + 0
	.local	.LBB0_17
.LBB0_17:                               ;   in Loop: Header=BB0_10 Depth=2
	ld	de, (ix - 120)
	inc	de
	jr	.LBB0_10
	.local	.LBB0_18
.LBB0_18:                               ;   in Loop: Header=BB0_5 Depth=1
	ld	a, l
	cp	a, 15
	jp	z, .LBB0_67
; %bb.19:                               ;   in Loop: Header=BB0_5 Depth=1
	ld	a, l
	cp	a, 9
	jp	nz, .LBB0_30
; %bb.20:                               ;   in Loop: Header=BB0_5 Depth=1
	ld	a, (_in_len)
	ld	e, a
	or	a, a
	jp	z, .LBB0_6
; %bb.21:                               ;   in Loop: Header=BB0_5 Depth=1
	ld	a, (_device_ready)
	bit	0, a
	jp	z, .LBB0_54
; %bb.22:                               ;   in Loop: Header=BB0_5 Depth=1
	ld	bc, (_dev)
	sbc	hl, hl
	adc	hl, bc
	jp	z, .LBB0_54
; %bb.23:                               ;   in Loop: Header=BB0_5 Depth=1
	or	a, a
	sbc	hl, hl
	ld	l, e
	ld	(ix - 120), hl
	push	hl
	ld	hl, _in_buf
	push	hl
	ld	hl, _tx_buf
	push	hl
	ld	(ix - 123), bc
	call	_memcpy
	pop	hl
	pop	hl
	pop	hl
	ld	hl, _tx_buf
	ld	de, (ix - 120)
	add	hl, de
	ld	(hl), 10
	ld	hl, 1
	push	hl
	ld	hl, (ix - 123)
	push	hl
	call	_usb_GetDeviceEndpoint
	ex	de, hl
	pop	hl
	pop	hl
	or	a, a
	sbc	hl, hl
	ld	(ix - 52), hl
	sbc	hl, hl
	adc	hl, de
	jp	z, .LBB0_62
; %bb.24:                               ;   in Loop: Header=BB0_5 Depth=1
	ld	bc, (ix - 120)
	inc	bc
	pea	ix - 52
	ld	hl, 3
	push	hl
	push	bc
	ld	hl, _tx_buf
	push	hl
	push	de
	call	_usb_Transfer
	pop	de
	pop	de
	pop	de
	pop	de
	pop	de
	add	hl, bc
	or	a, a
	sbc	hl, bc
	jp	nz, .LBB0_62
; %bb.25:                               ;   in Loop: Header=BB0_5 Depth=1
	ld	a, (_log_col)
	or	a, a
	ld	hl, _log_lines+189
	inc	hl
	ld	(ix - 120), hl
	jr	z, .LBB0_27
; %bb.26:                               ;   in Loop: Header=BB0_5 Depth=1
	ld	hl, 189
	push	hl
	ld	hl, _log_lines+27
	push	hl
	ld	hl, _log_lines
	push	hl
	call	_memmove
	pop	hl
	pop	hl
	pop	hl
	ld	a, 32
	ld	(_log_lines+189), a
	ld	de, (ix - 120)
	ld	hl, _log_lines+189
	ld	bc, 25
	ldir
	xor	a, a
	ld	(_log_lines+215), a
	ld	(_log_col), a
	ld	(_log_dirty), a
	.local	.LBB0_27
.LBB0_27:                               ;   in Loop: Header=BB0_5 Depth=1
	ld	hl, 62
	push	hl
	call	_log_putc
	pop	hl
	ld	hl, 32
	push	hl
	call	_log_putc
	pop	hl
	or	a, a
	sbc	hl, hl
	push	hl
	pop	bc
	.local	.LBB0_28
.LBB0_28:                               ;   Parent Loop BB0_5 Depth=1
                                        ; =>  This Inner Loop Header: Depth=2
	ld	a, (_in_len)
	ld	de, 0
	ld	e, a
	push	bc
	pop	hl
	or	a, a
	sbc	hl, de
	jp	nc, .LBB0_63
; %bb.29:                               ;   in Loop: Header=BB0_28 Depth=2
	ld	hl, _in_buf
	add	hl, bc
	ld	a, (hl)
	ld	l, a
	push	hl
	ld	(ix - 123), bc
	call	_log_putc
	ld	bc, (ix - 123)
	pop	hl
	inc	bc
	jr	.LBB0_28
	.local	.LBB0_30
.LBB0_30:                               ;   in Loop: Header=BB0_5 Depth=1
	ld	a, l
	cp	a, 48
	jp	nz, .LBB0_51
; %bb.31:                               ;   in Loop: Header=BB0_5 Depth=1
	ld	a, (_alpha_mode)
	ld	l, 1
	xor	a, l
	ld	l, a
	ld	(_alpha_mode), a
	.local	.LBB0_32
.LBB0_32:                               ;   in Loop: Header=BB0_5 Depth=1
	xor	a, a
	.local	.LBB0_33
.LBB0_33:                               ;   in Loop: Header=BB0_5 Depth=1
	ld	(_in_dirty), a
	jp	.LBB0_6
	.local	.LBB0_34
.LBB0_34:                               ;   in Loop: Header=BB0_5 Depth=1
	ld	l, -126
	ld	a, e
	and	a, l
	ld	l, a
	or	a, a
	jr	z, .LBB0_36
; %bb.35:                               ;   in Loop: Header=BB0_5 Depth=1
	xor	a, a
	ld	(_device_ready), a
	.local	.LBB0_36
.LBB0_36:                               ; %.loopexit
                                        ;   in Loop: Header=BB0_5 Depth=1
	ld	a, (_device_ready)
	bit	0, a
	jr	z, .LBB0_42
; %bb.37:                               ; %.loopexit
                                        ;   in Loop: Header=BB0_5 Depth=1
	ld	de, (_dev)
	sbc	hl, hl
	adc	hl, de
	jr	z, .LBB0_42
; %bb.38:                               ;   in Loop: Header=BB0_5 Depth=1
	ld	a, (_read_pending)
	bit	0, a
	jr	nz, .LBB0_42
; %bb.39:                               ;   in Loop: Header=BB0_5 Depth=1
	ld	hl, 129
	push	hl
	push	de
	call	_usb_GetDeviceEndpoint
	ex	de, hl
	pop	hl
	pop	hl
	sbc	hl, hl
	adc	hl, de
	jr	z, .LBB0_42
; %bb.40:                               ;   in Loop: Header=BB0_5 Depth=1
	or	a, a
	sbc	hl, hl
	push	hl
	ld	hl, _rx_callback
	push	hl
	ld	hl, 64
	push	hl
	ld	hl, _rx_buf
	push	hl
	push	de
	call	_usb_ScheduleTransfer
	pop	de
	pop	de
	pop	de
	pop	de
	pop	de
	add	hl, bc
	or	a, a
	sbc	hl, bc
	jr	nz, .LBB0_42
; %bb.41:                               ;   in Loop: Header=BB0_5 Depth=1
	ld	a, 1
	ld	(_read_pending), a
	.local	.LBB0_42
.LBB0_42:                               ;   in Loop: Header=BB0_5 Depth=1
	ld	a, (_log_dirty)
	bit	0, a
	jr	nz, .LBB0_47
; %bb.43:                               ; %.preheader.preheader
                                        ;   in Loop: Header=BB0_5 Depth=1
	or	a, a
	sbc	hl, hl
	xor	a, a
	ld	c, a
	.local	.LBB0_44
.LBB0_44:                               ; %.preheader
                                        ;   Parent Loop BB0_5 Depth=1
                                        ; =>  This Inner Loop Header: Depth=2
	ld	(ix - 120), hl
	ld	de, 216
	or	a, a
	sbc	hl, de
	jr	z, .LBB0_46
; %bb.45:                               ;   in Loop: Header=BB0_44 Depth=2
	or	a, a
	sbc	hl, hl
	push	hl
	push	bc
	ld	(ix - 123), bc
	call	_os_SetCursorPos
	pop	hl
	pop	hl
	ld	hl, _log_lines
	ld	de, (ix - 120)
	add	hl, de
	push	hl
	call	_os_PutStrFull
	ld	bc, (ix - 123)
	pop	hl
	inc	c
	ld	hl, (ix - 120)
	ld	de, 27
	add	hl, de
	jr	.LBB0_44
	.local	.LBB0_46
.LBB0_46:                               ;   in Loop: Header=BB0_5 Depth=1
	ld	a, 1
	ld	(_log_dirty), a
	.local	.LBB0_47
.LBB0_47:                               ;   in Loop: Header=BB0_5 Depth=1
	ld	a, (_in_dirty)
	bit	0, a
	jp	nz, .LBB0_5
; %bb.48:                               ;   in Loop: Header=BB0_5 Depth=1
	ld	(ix - 52), 32
	ld	hl, (ix - 111)
	push	hl
	pop	iy
	inc	iy
	lea	de, iy + 0
	push	hl
	pop	iy
	ld	bc, 51
	ldir
	ld	a, (_in_len)
	or	a, a
	sbc	hl, hl
	ld	l, a
	ld	(ix - 120), hl
	push	hl
	ld	hl, _in_buf
	push	hl
	push	iy
	call	_memcpy
	pop	hl
	pop	hl
	pop	hl
	ld	a, (_alpha_mode)
	bit	0, a
	ld	a, 95
	jr	nz, .LBB0_50
; %bb.49:                               ;   in Loop: Header=BB0_5 Depth=1
	ld	a, 35
	.local	.LBB0_50
.LBB0_50:                               ;   in Loop: Header=BB0_5 Depth=1
	ld	hl, (ix - 111)
	push	hl
	pop	iy
	ld	de, (ix - 120)
	add	iy, de
	ld	(iy), a
	ld	de, (ix - 114)
	ld	bc, 26
	ldir
	ld	(ix - 53), 0
	ld	de, (ix - 117)
	ld	hl, (ix - 108)
	ld	bc, 25
	ldir
	ld	(ix - 80), 0
	or	a, a
	sbc	hl, hl
	push	hl
	ld	hl, 8
	push	hl
	call	_os_SetCursorPos
	pop	hl
	pop	hl
	ld	hl, (ix - 114)
	push	hl
	call	_os_PutStrFull
	pop	hl
	or	a, a
	sbc	hl, hl
	push	hl
	ld	hl, 9
	push	hl
	call	_os_SetCursorPos
	pop	hl
	pop	hl
	ld	hl, (ix - 117)
	push	hl
	call	_os_PutStrFull
	pop	hl
	ld	a, 1
	ld	(_in_dirty), a
	jp	.LBB0_5
	.local	.LBB0_51
.LBB0_51:                               ;   in Loop: Header=BB0_5 Depth=1
	ld	a, l
	cp	a, 56
	jr	nz, .LBB0_56
; %bb.52:                               ;   in Loop: Header=BB0_5 Depth=1
	ld	a, (_in_len)
	ld	l, a
	or	a, a
	jp	z, .LBB0_6
; %bb.53:                               ;   in Loop: Header=BB0_5 Depth=1
	dec	l
	ld	a, l
	ld	(_in_len), a
	jp	.LBB0_32
	.local	.LBB0_54
.LBB0_54:                               ;   in Loop: Header=BB0_5 Depth=1
	ld	hl, _.str.7
	.local	.LBB0_55
.LBB0_55:                               ;   in Loop: Header=BB0_5 Depth=1
	push	hl
	call	_log_line
	pop	hl
	jp	.LBB0_6
	.local	.LBB0_56
.LBB0_56:                               ;   in Loop: Header=BB0_5 Depth=1
	ld	a, l
	cp	a, 64
	jp	nc, .LBB0_6
; %bb.57:                               ;   in Loop: Header=BB0_5 Depth=1
	ld	a, (_alpha_mode)
	bit	0, a
	ld	iy, _letter_map
	jr	nz, .LBB0_59
; %bb.58:                               ;   in Loop: Header=BB0_5 Depth=1
	ld	iy, _number_map
	.local	.LBB0_59
.LBB0_59:                               ;   in Loop: Header=BB0_5 Depth=1
	ld	de, 0
	ld	e, l
	add	iy, de
	ld	c, (iy)
	ld	a, (_in_len)
	ld	e, a
	ld	a, c
	or	a, a
	jp	z, .LBB0_6
; %bb.60:                               ;   in Loop: Header=BB0_5 Depth=1
	ld	a, e
	cp	a, 50
	jp	nc, .LBB0_6
; %bb.61:                               ;   in Loop: Header=BB0_5 Depth=1
	or	a, a
	sbc	hl, hl
	push	hl
	pop	iy
	ld	iyl, e
	inc	e
	ld	a, e
	ld	(_in_len), a
	ld	hl, _in_buf
	lea	de, iy + 0
	add	hl, de
	ld	(hl), c
	jp	.LBB0_32
	.local	.LBB0_62
.LBB0_62:                               ;   in Loop: Header=BB0_5 Depth=1
	ld	hl, _.str.8
	jr	.LBB0_55
	.local	.LBB0_63
.LBB0_63:                               ;   in Loop: Header=BB0_5 Depth=1
	ld	hl, 189
	push	hl
	ld	hl, _log_lines+27
	push	hl
	ld	hl, _log_lines
	push	hl
	call	_memmove
	pop	hl
	pop	hl
	pop	hl
	ld	a, 32
	ld	(_log_lines+189), a
	ld	de, (ix - 120)
	ld	hl, _log_lines+189
	ld	bc, 25
	ldir
	ld	l, 0
	ld	a, l
	ld	(_log_lines+215), a
	ld	(_log_col), a
	ld	e, l
	ld	a, e
	ld	(_log_dirty), a
	ld	a, l
	ld	(_in_len), a
	ld	a, e
	jp	.LBB0_33
	.local	.LBB0_64
.LBB0_64:
	ld	iy, -3145600
	call	_os_ClrLCD
	call	_os_HomeUp
	call	_os_DrawStatusBar
	ld	hl, _.str.2
	push	hl
	call	_os_PutStrFull
	pop	hl
	call	_usb_Cleanup
	.local	.LBB0_65
.LBB0_65:                               ; =>This Inner Loop Header: Depth=1
	call	_os_GetCSC
	or	a, a
	jr	z, .LBB0_65
; %bb.66:
	ld	hl, 1
	jr	.LBB0_68
	.local	.LBB0_67
.LBB0_67:
	call	_detach
	call	_usb_Cleanup
	ld	iy, -3145600
	call	_os_ClrLCD
	call	_os_HomeUp
	call	_os_DrawStatusBar
	or	a, a
	sbc	hl, hl
	.local	.LBB0_68
.LBB0_68:                               ; %.loopexit16
	ld	sp, ix
	pop	ix
	ret
	.local	.Lfunc_end0
.Lfunc_end0:
	.size	_main, .Lfunc_end0-_main
                                        ; -- End function
	.section	.text._log_line,"ax",@progbits
	.type	_log_line,@function             ; -- Begin function log_line
_log_line:                              ; @log_line
; %bb.0:
	ld	hl, -6
	call	__frameset
	ld	hl, _log_lines+189
	ld	a, (_log_col)
	or	a, a
	inc	hl
	ld	(ix - 3), hl
	jr	z, .LBB1_2
; %bb.1:
	ld	hl, 189
	push	hl
	ld	hl, _log_lines+27
	push	hl
	ld	hl, _log_lines
	push	hl
	call	_memmove
	pop	hl
	pop	hl
	pop	hl
	ld	a, 32
	ld	(_log_lines+189), a
	ld	bc, 25
	ld	de, (ix - 3)
	ld	hl, _log_lines+189
	ldir
	xor	a, a
	ld	(_log_lines+215), a
	ld	(_log_col), a
	ld	(_log_dirty), a
	.local	.LBB1_2
.LBB1_2:                                ; %.preheader
	ld	iy, (ix + 6)
	.local	.LBB1_3
.LBB1_3:                                ; =>This Inner Loop Header: Depth=1
	ld	l, (iy)
	ld	a, l
	or	a, a
	jp	z, .LBB1_5
; %bb.4:                                ;   in Loop: Header=BB1_3 Depth=1
	inc	iy
	ld	(ix - 6), iy
                                        ; kill: def $l killed $l def $uhl
	push	hl
	call	_log_putc
	ld	iy, (ix - 6)
	pop	hl
	jp	.LBB1_3
	.local	.LBB1_5
.LBB1_5:
	ld	hl, 189
	push	hl
	ld	hl, _log_lines+27
	push	hl
	ld	hl, _log_lines
	push	hl
	call	_memmove
	pop	hl
	pop	hl
	pop	hl
	ld	a, 32
	ld	(_log_lines+189), a
	ld	bc, 25
	ld	de, (ix - 3)
	ld	hl, _log_lines+189
	ldir
	xor	a, a
	ld	(_log_lines+215), a
	ld	(_log_col), a
	ld	(_log_dirty), a
	ld	sp, ix
	pop	ix
	ret
	.local	.Lfunc_end1
.Lfunc_end1:
	.size	_log_line, .Lfunc_end1-_log_line
                                        ; -- End function
	.section	.text._handle_usb_event,"ax",@progbits
	.type	_handle_usb_event,@function     ; -- Begin function handle_usb_event
_handle_usb_event:                      ; @handle_usb_event
; %bb.0:
	ld	hl, -25
	call	__frameset
	call	_usb_GetRole
	ld	a, l
	bit	4, a
	jp	nz, .LBB2_13
; %bb.1:
	ld	de, (ix + 6)
	dec	de
	ld	bc, 4
	push	de
	pop	hl
	or	a, a
	sbc	hl, bc
	jp	nc, .LBB2_13
; %bb.2:
	ld	bc, (ix + 9)
	ld	hl, JTI2_0
	add	hl, de
	add	hl, de
	add	hl, de
	ld	hl, (hl)
	jp	(hl)
	.local	.LBB2_3
.LBB2_3:
	ld	hl, (_dev)
	or	a, a
	sbc	hl, bc
	jp	nz, .LBB2_13
; %bb.4:
	call	_detach
	ld	hl, _.str.3
	.local	.LBB2_5
.LBB2_5:
	push	hl
	call	_log_line
	jp	.LBB2_12
	.local	.LBB2_6
.LBB2_6:
	ld	iy, 18
	lea	hl, ix - 22
	ld	de, 0
	ld	(ix - 22), de
	ld	(ix - 25), hl
	push	hl
	push	iy
	pea	ix - 19
	push	de
	ld	hl, 1
	push	hl
	push	bc
	call	_usb_GetDescriptor
	pop	de
	pop	de
	pop	de
	pop	de
	pop	de
	pop	de
	add	hl, bc
	or	a, a
	sbc	hl, bc
	jp	nz, .LBB2_13
; %bb.7:
	ld	hl, (ix - 22)
	ld	de, 18
	or	a, a
	sbc	hl, de
	jp	c, .LBB2_13
; %bb.8:
	ld	hl, (ix - 11)
	ld.sis	de, -13570
                                        ; kill: def $hl killed $hl killed $uhl
	or	a, a
	sbc.sis	hl, de
	jr	nz, .LBB2_13
; %bb.9:
	or	a, a
	sbc	hl, hl
	push	hl
	ld	hl, (ix + 9)
	push	hl
	call	_usb_GetConfigurationDescriptorTotalLength
	push	hl
	pop	iy
	pop	hl
	pop	hl
	lea	hl, iy + 0
	ld	de, -129
	add	hl, de
	inc	de
	or	a, a
	sbc	hl, de
	jr	nc, .LBB2_14
; %bb.10:
	ld	hl, _.str.4
	jp	.LBB2_5
	.local	.LBB2_11
.LBB2_11:
	push	bc
	call	_usb_ResetDevice
	.local	.LBB2_12
.LBB2_12:
	pop	hl
	.local	.LBB2_13
.LBB2_13:
	or	a, a
	sbc	hl, hl
	ld	sp, ix
	pop	ix
	ret
	.local	.LBB2_14
.LBB2_14:
	ld	hl, 2
	ld	bc, _attach.cfg
	ld	de, (ix - 25)
	push	de
	push	iy
	push	bc
	ld	de, 0
	push	de
	push	hl
	ld	hl, (ix + 9)
	push	hl
	call	_usb_GetDescriptor
	pop	de
	pop	de
	pop	de
	pop	de
	pop	de
	pop	de
	add	hl, bc
	or	a, a
	sbc	hl, bc
	jr	nz, .LBB2_17
; %bb.15:
	ld	hl, (ix - 22)
	push	hl
	ld	hl, _attach.cfg
	push	hl
	ld	hl, (ix + 9)
	push	hl
	call	_usb_SetConfiguration
	pop	de
	pop	de
	pop	de
	add	hl, bc
	or	a, a
	sbc	hl, bc
	ld	hl, _.str.5
	jp	nz, .LBB2_5
; %bb.16:
	call	_detach
	ld	hl, (ix + 9)
	push	hl
	call	_usb_RefDevice
	pop	de
	ld	(_dev), hl
	ld	hl, _.str.6
	ld	a, 1
	ld	(_device_ready), a
	jp	.LBB2_5
	.local	.LBB2_17
.LBB2_17:
	ld	hl, _.str.5
	jp	.LBB2_5
	.local	.Lfunc_end2
.Lfunc_end2:
	.size	_handle_usb_event, .Lfunc_end2-_handle_usb_event
	.section	.rodata._handle_usb_event,"a",@progbits
JTI2_0:
	d24	.LBB2_3
	d24	.LBB2_11
	d24	.LBB2_3
	d24	.LBB2_6
                                        ; -- End function
	.section	.text._log_putc,"ax",@progbits
	.type	_log_putc,@function             ; -- Begin function log_putc
_log_putc:                              ; @log_putc
; %bb.0:
	call	__frameset0
	ld	a, (ix + 6)
	ld	iy, _log_lines
	ld	bc, _log_lines+27
	ld	de, 189
	cp	a, 10
	jr	nz, .LBB3_2
; %bb.1:
	push	de
	push	bc
	push	iy
	call	_memmove
	pop	hl
	pop	hl
	pop	hl
	ld	a, 32
	ld	(_log_lines+189), a
	ld	hl, _log_lines+189
	push	hl
	pop	iy
	inc	iy
	ld	bc, 25
	lea	de, iy + 0
	ldir
	xor	a, a
	ld	(_log_lines+215), a
	ld	(_log_col), a
	jr	.LBB3_6
	.local	.LBB3_2
.LBB3_2:
	ld	l, -32
	add	a, l
	ld	l, a
	cp	a, 95
	jr	nc, .LBB3_7
; %bb.3:
	ld	a, (_log_col)
	ld	l, a
	cp	a, 26
	jr	c, .LBB3_5
; %bb.4:
	push	de
	push	bc
	push	iy
	call	_memmove
	pop	hl
	pop	hl
	pop	hl
	ld	a, 32
	ld	(_log_lines+189), a
	ld	hl, _log_lines+189
	push	hl
	pop	iy
	inc	iy
	ld	bc, 25
	lea	de, iy + 0
	ldir
	xor	a, a
	ld	(_log_lines+215), a
	ld	l, a
	.local	.LBB3_5
.LBB3_5:
	ld	a, l
	inc	a
	ld	(_log_col), a
	ld	de, 0
	ld	e, l
	ld	hl, _log_lines+189
	add	hl, de
	ld	a, (ix + 6)
	ld	(hl), a
	.local	.LBB3_6
.LBB3_6:
	xor	a, a
	ld	(_log_dirty), a
	.local	.LBB3_7
.LBB3_7:
	pop	ix
	ret
	.local	.Lfunc_end3
.Lfunc_end3:
	.size	_log_putc, .Lfunc_end3-_log_putc
                                        ; -- End function
	.section	.text._rx_callback,"ax",@progbits
	.type	_rx_callback,@function          ; -- Begin function rx_callback
_rx_callback:                           ; @rx_callback
; %bb.0:
	call	__frameset0
	ld	hl, (ix + 9)
	ld	de, 0
	xor	a, a
	ld	c, 1
	ld	(_rx_status), hl
	add	hl, bc
	or	a, a
	sbc	hl, bc
	jr	z, .LBB4_2
; %bb.1:
	push	de
	pop	hl
	jr	.LBB4_3
	.local	.LBB4_2
.LBB4_2:
	ld	hl, (ix + 12)
	.local	.LBB4_3
.LBB4_3:
	ld	(_rx_len), hl
	ld	(_read_pending), a
	ld	a, c
	ld	(_rx_done), a
	ex	de, hl
	pop	ix
	ret
	.local	.Lfunc_end4
.Lfunc_end4:
	.size	_rx_callback, .Lfunc_end4-_rx_callback
                                        ; -- End function
	.section	.text._detach,"ax",@progbits
	.type	_detach,@function               ; -- Begin function detach
_detach:                                ; @detach
; %bb.0:
	xor	a, a
	ld	(_device_ready), a
	ld	(_read_pending), a
	ld	de, (_dev)
	sbc	hl, hl
	adc	hl, de
	jr	z, .LBB5_2
; %bb.1:
	push	de
	call	_usb_UnrefDevice
	pop	hl
	or	a, a
	sbc	hl, hl
	ld	(_dev), hl
	.local	.LBB5_2
.LBB5_2:
	ret
	.local	.Lfunc_end5
.Lfunc_end5:
	.size	_detach, .Lfunc_end5-_detach
                                        ; -- End function
	.section	.rodata._.str,"a",@progbits
	.balign	1
	.local	_.str
_.str:
	.asciz	"Calc2PC Client"

	.section	.rodata._.str.1,"a",@progbits
	.balign	1
	.local	_.str.1
_.str.1:
	.asciz	"Waiting for device..."

	.section	.rodata._.str.2,"a",@progbits
	.balign	1
	.local	_.str.2
_.str.2:
	.asciz	"USB init failed."

	.section	.bss._log_dirty,"aw",@nobits
	.balign	1
	.local	_log_dirty
_log_dirty:
	.zero	1

	.section	.bss._in_dirty,"aw",@nobits
	.balign	1
	.local	_in_dirty
_in_dirty:
	.zero	1

	.section	.bss._log_lines,"aw",@nobits
	.balign	1
	.local	_log_lines
_log_lines:
	.zero	216

	.section	.bss._log_col,"aw",@nobits
	.balign	1
	.local	_log_col
_log_col:
	.zero	1

	.section	.bss._dev,"aw",@nobits
	.balign	1
	.local	_dev
_dev:
	.zero	3

	.section	.rodata._.str.3,"a",@progbits
	.balign	1
	.local	_.str.3
_.str.3:
	.asciz	"Device disconnected."

	.section	.bss._attach.cfg,"aw",@nobits
	.balign	1
	.local	_attach.cfg
_attach.cfg:
	.zero	128

	.section	.rodata._.str.4,"a",@progbits
	.balign	1
	.local	_.str.4
_.str.4:
	.asciz	"bad config length"

	.section	.rodata._.str.5,"a",@progbits
	.balign	1
	.local	_.str.5
_.str.5:
	.asciz	"set config failed"

	.section	.bss._device_ready,"aw",@nobits
	.balign	1
	.local	_device_ready
_device_ready:
	.zero	1

	.section	.rodata._.str.6,"a",@progbits
	.balign	1
	.local	_.str.6
_.str.6:
	.asciz	"Device ready."

	.section	.data._alpha_mode,"aw",@progbits
	.balign	1
	.local	_alpha_mode
_alpha_mode:
	db	1                               ; 0x1

	.section	.bss._in_len,"aw",@nobits
	.balign	1
	.local	_in_len
_in_len:
	.zero	1

	.section	.bss._in_buf,"aw",@nobits
	.balign	1
	.local	_in_buf
_in_buf:
	.zero	51

	.section	.rodata._.str.7,"a",@progbits
	.balign	1
	.local	_.str.7
_.str.7:
	.asciz	"Not connected."

	.section	.bss._tx_buf,"aw",@nobits
	.balign	1
	.local	_tx_buf
_tx_buf:
	.zero	64

	.section	.rodata._.str.8,"a",@progbits
	.balign	1
	.local	_.str.8
_.str.8:
	.asciz	"Send failed."

	.section	.rodata._letter_map,"a",@progbits
	.balign	1
	.local	_letter_map
_letter_map:
	.ascii	"\000\000\000\000\000\000\000\000\000\000\042WRMH\000\000?\000VQLG\000\000:ZUPKFC\000 YTOJEB\000\000XSNIDA"
	.zero	16

	.section	.rodata._number_map,"a",@progbits
	.balign	1
	.local	_number_map
_number_map:
	.ascii	"\000\000\000\000\000\000\000\000\000\000+-*/^\000\000-369)\000\000\000.258(\000\000\0000147,"
	.zero	26

	.section	.bss._rx_done,"aw",@nobits
	.balign	1
	.local	_rx_done
_rx_done:
	.zero	1

	.section	.bss._rx_status,"aw",@nobits
	.balign	1
	.local	_rx_status
_rx_status:
	.zero	3

	.section	.bss._rx_len,"aw",@nobits
	.balign	1
	.local	_rx_len
_rx_len:
	.zero	3

	.section	.bss._rx_buf,"aw",@nobits
	.balign	1
	.local	_rx_buf
_rx_buf:
	.zero	64

	.section	.bss._line_len,"aw",@nobits
	.balign	1
	.local	_line_len
_line_len:
	.zero	1

	.section	.bss._line_buf,"aw",@nobits
	.balign	1
	.local	_line_buf
_line_buf:
	.zero	64

	.section	.bss._read_pending,"aw",@nobits
	.balign	1
	.local	_read_pending
_read_pending:
	.zero	1

	.ident	"clang version 19.1.0 (https://github.com/CE-Programming/llvm-project ef28e9c54cd1333a6091ab2ffbd315b465fc5090)"
	.section	".note.GNU-stack","",@progbits
	.extern	_os_HomeUp
	.extern	_usb_Cleanup
	.extern	_llvm.eh.sjlj.functioncontext
	.extern	_usb_GetRole
	.extern	_usb_HandleEvents
	.extern	_usb_GetConfigurationDescriptorTotalLength
	.extern	_llvm.lifetime.end.p0
	.extern	_llvm.memmove.p0.p0.i24
	.extern	_os_SetCursorPos
	.extern	_memcpy
	.extern	_llvm.eh.sjlj.lsda
	.extern	_usb_GetDeviceEndpoint
	.extern	_os_DisableCursor
	.extern	__Unwind_SjLj_Unregister
	.extern	_memmove
	.extern	__frameset
	.extern	_usb_GetDescriptor
	.extern	_usb_Init
	.extern	_usb_ScheduleTransfer
	.extern	_llvm.memset.p0.i24
	.extern	_os_ClrLCD
	.extern	_llvm.memcpy.p0.p0.i24
	.extern	_os_GetCSC
	.extern	_llvm.eh.sjlj.setup.dispatch
	.extern	_llvm.stacksave.p0
	.extern	_llvm.eh.sjlj.callsite
	.extern	_llvm.lifetime.start.p0
	.extern	__frameset0
	.extern	__Unwind_SjLj_Register
	.extern	_llvm.frameaddress.p0
	.extern	_os_DrawStatusBar
	.extern	_os_PutStrFull
	.extern	_llvm.stackrestore.p0
	.extern	_usb_RefDevice
	.extern	_usb_ResetDevice
	.extern	_usb_Transfer
	.extern	_usb_UnrefDevice
	.extern	_usb_SetConfiguration
