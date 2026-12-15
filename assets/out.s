	.build_version macos, 14, 0
	.section	__TEXT,__text,regular,pure_instructions
	.globl	_main                           ; -- Begin function main
	.p2align	2
_main:                                  ; @main
	.cfi_startproc
; %bb.0:                                ; %entry
	sub	sp, sp, #128
	stp	d9, d8, [sp, #16]               ; 16-byte Folded Spill
	stp	x28, x27, [sp, #32]             ; 16-byte Folded Spill
	stp	x26, x25, [sp, #48]             ; 16-byte Folded Spill
	stp	x24, x23, [sp, #64]             ; 16-byte Folded Spill
	stp	x22, x21, [sp, #80]             ; 16-byte Folded Spill
	stp	x20, x19, [sp, #96]             ; 16-byte Folded Spill
	stp	x29, x30, [sp, #112]            ; 16-byte Folded Spill
	.cfi_def_cfa_offset 128
	.cfi_offset w30, -8
	.cfi_offset w29, -16
	.cfi_offset w19, -24
	.cfi_offset w20, -32
	.cfi_offset w21, -40
	.cfi_offset w22, -48
	.cfi_offset w23, -56
	.cfi_offset w24, -64
	.cfi_offset w25, -72
	.cfi_offset w26, -80
	.cfi_offset w27, -88
	.cfi_offset w28, -96
	.cfi_offset b8, -104
	.cfi_offset b9, -112
	mov	x3, sp
	mov	w0, #1000                       ; =0x3e8
	mov	w1, #2000                       ; =0x7d0
	mov	w2, #7                          ; =0x7
	bl	_rt_mkrtl
	ldp	x24, x22, [sp]
	mov	x3, sp
	mov	w0, #1002                       ; =0x3ea
	mov	w1, #3000                       ; =0xbb8
	mov	w2, #8                          ; =0x8
	bl	_rt_mkrtl
	ldp	x25, x6, [sp]
	mov	w8, #100                        ; =0x64
	mul	x8, x22, x8
	cmp	x24, x8
	b.ge	LBB0_2
LBB0_1:                                 ; %bb6
	mov	w9, #0                          ; =0x0
	b	LBB0_5
LBB0_2:                                 ; %bb2
	mov	w9, #200                        ; =0xc8
	mul	x9, x22, x9
	cmp	x24, x9
	b.le	LBB0_4
; %bb.3:                                ; %bb4
	mul	x9, x6, x24
	mul	x10, x25, x22
	cmp	x9, x10
	b.ne	LBB0_1
LBB0_4:
	mov	w9, #-1                         ; =0xffffffff
LBB0_5:                                 ; %bb7
	mov	x10, #0                         ; =0x0
	mov	x20, #0                         ; =0x0
	mov	x19, #0                         ; =0x0
	mov	x11, #0                         ; =0x0
	mov	w21, #-1                        ; =0xffffffff
	mov	w12, #101                       ; =0x65
	adrp	x13, _arr.0@PAGE
	mov	x14, #4607182418800017408       ; =0x3ff0000000000000
	mov	x15, #55051                     ; =0xd70b
	movk	x15, #28835, lsl #16
	movk	x15, #2621, lsl #32
	movk	x15, #41943, lsl #48
	mov	w16, #100                       ; =0x64
Lloh0:
	adrp	x17, _arr.0@PAGE
Lloh1:
	add	x17, x17, _arr.0@PAGEOFF
	b	LBB0_8
LBB0_6:                                 ; %cont0
                                        ;   in Loop: Header=BB0_8 Depth=1
	str	x14, [x13, _arr.0@PAGEOFF]
	cmp	x20, #1
	csinc	x20, x20, xzr, gt
LBB0_7:                                 ; %bb22
                                        ;   in Loop: Header=BB0_8 Depth=1
	add	x11, x11, #2
	sub	x0, x12, #2
	add	x10, x10, #8
	cmp	x11, x0
	b.gt	LBB0_14
LBB0_8:                                 ; %bb18
                                        ; =>This Inner Loop Header: Depth=1
	cbz	x11, LBB0_6
; %bb.9:                                ; %cont1
                                        ;   in Loop: Header=BB0_8 Depth=1
	subs	x0, x10, #8
	b.mi	LBB0_21
; %bb.10:                               ; %cont1
                                        ;   in Loop: Header=BB0_8 Depth=1
	asr	x1, x0, #3
	cmp	x1, #256, lsl #12               ; =1048576
	b.hs	LBB0_21
; %bb.11:                               ; %cont4
                                        ;   in Loop: Header=BB0_8 Depth=1
	tbnz	x10, #63, LBB0_22
; %bb.12:                               ; %cont4
                                        ;   in Loop: Header=BB0_8 Depth=1
	asr	x0, x10, #3
	cmp	x0, #256, lsl #12               ; =1048576
	b.hs	LBB0_22
; %bb.13:                               ; %cont5
                                        ;   in Loop: Header=BB0_8 Depth=1
	mov	w21, #0                         ; =0x0
	asr	x19, x11, #1
	lsl	x1, x1, #4
	ldr	d0, [x17, x1]
	scvtf	d1, x19
	fmul	d0, d0, d0
	fadd	d0, d0, d1
	fcvtzs	x1, d0
	smulh	x2, x1, x15
	add	x2, x2, x1
	asr	x3, x2, #6
	add	x2, x3, x2, lsr #63
	msub	x1, x2, x16, x1
	scvtf	d0, x1
	lsl	x1, x0, #4
	str	d0, [x17, x1]
	add	x1, x0, #1
	cmp	x1, x20
	csinc	x20, x20, x0, le
	add	x12, x12, #1
	b	LBB0_7
LBB0_14:                                ; %bb28.preheader.preheader
	movi	d8, #0000000000000000
	mov	w26, #-1                        ; =0xffffffff
	mov	w13, #98                        ; =0x62
	mov	w12, #99                        ; =0x63
Lloh2:
	adrp	x10, _arr.0@PAGE+16
Lloh3:
	add	x10, x10, _arr.0@PAGEOFF+16
	b	LBB0_16
LBB0_15:                                ; %bb35
                                        ;   in Loop: Header=BB0_16 Depth=1
	sub	x13, x11, #1
	sub	x12, x27, #1
	cbz	x11, LBB0_20
LBB0_16:                                ; %bb28.preheader
                                        ; =>This Loop Header: Depth=1
                                        ;     Child Loop BB0_18 Depth 2
	mov	x14, #0                         ; =0x0
	mov	x11, x13
	mov	x27, x12
	mov	x12, x10
	b	LBB0_18
LBB0_17:                                ; %bb34
                                        ;   in Loop: Header=BB0_18 Depth=2
	add	x12, x12, #16
	mov	x14, x13
	cmp	x27, x13
	b.eq	LBB0_15
LBB0_18:                                ; %cont7
                                        ;   Parent Loop BB0_16 Depth=1
                                        ; =>  This Inner Loop Header: Depth=2
	ldur	d0, [x12, #-16]
	add	x13, x14, #1
	ldr	d1, [x12]
	fcmp	d0, d1
	b.le	LBB0_17
; %bb.19:                               ; %cont10
                                        ;   in Loop: Header=BB0_18 Depth=2
	stur	d1, [x12, #-16]
	cmp	x13, x20
	csinc	x15, x20, x14, le
	add	x14, x14, #2
	str	d0, [x12]
	cmp	x14, x15
	csel	x20, x14, x15, hi
	mov	w26, #2                         ; =0x2
	fmov	d8, d0
	b	LBB0_17
LBB0_20:                                ; %exit
	cmp	x24, x8
	mov	w8, #200                        ; =0xc8
	mul	x8, x22, x8
	ccmp	x24, x8, #0, ge
	cset	w8, gt
	mul	x10, x6, x24
	mul	x11, x25, x22
	cmp	x10, x11
	cset	w10, ne
	ands	w28, w8, w10
	csel	w23, wzr, w9, ne
Lloh4:
	adrp	x0, l_.str.8@PAGE
Lloh5:
	add	x0, x0, l_.str.8@PAGEOFF
	mov	x5, x22
Lloh6:
	adrp	x22, l_.str.9@PAGE
Lloh7:
	add	x22, x22, l_.str.9@PAGEOFF
	movi	d0, #0000000000000000
	movi	d1, #0000000000000000
	movi	d2, #0000000000000000
	mov	x1, x22
	mov	w2, #1                          ; =0x1
	mov	x3, #0                          ; =0x0
	mov	x4, x24
	mov	x24, x6
	bl	_rt_dump_scalar
Lloh8:
	adrp	x0, l_.str.10@PAGE
Lloh9:
	add	x0, x0, l_.str.10@PAGEOFF
	movi	d0, #0000000000000000
	movi	d1, #0000000000000000
	movi	d2, #0000000000000000
	mov	x1, x22
	mov	w2, #1                          ; =0x1
	mov	x3, #0                          ; =0x0
	mov	x4, x25
	mov	x5, x24
	bl	_rt_dump_scalar
Lloh10:
	adrp	x0, l_.str.11@PAGE
Lloh11:
	add	x0, x0, l_.str.11@PAGEOFF
Lloh12:
	adrp	x22, l_.str.12@PAGE
Lloh13:
	add	x22, x22, l_.str.12@PAGEOFF
	movi	d0, #0000000000000000
	movi	d1, #0000000000000000
	movi	d2, #0000000000000000
	mov	x1, x22
	mov	x2, x23
	mov	x3, x28
	mov	x4, #0                          ; =0x0
	mov	w5, #1                          ; =0x1
	bl	_rt_dump_scalar
Lloh14:
	adrp	x0, l_.str.13@PAGE
Lloh15:
	add	x0, x0, l_.str.13@PAGEOFF
	movi	d0, #0000000000000000
	movi	d1, #0000000000000000
	movi	d2, #0000000000000000
	mov	x1, x22
	mov	w2, #0                          ; =0x0
	mov	w3, #100                        ; =0x64
	mov	x4, #0                          ; =0x0
	mov	w5, #1                          ; =0x1
	bl	_rt_dump_scalar
Lloh16:
	adrp	x0, l_.str.14@PAGE
Lloh17:
	add	x0, x0, l_.str.14@PAGEOFF
	movi	d0, #0000000000000000
	movi	d1, #0000000000000000
	movi	d2, #0000000000000000
	mov	x1, x22
	mov	w2, #0                          ; =0x0
	mov	x3, x27
	mov	x4, #0                          ; =0x0
	mov	w5, #1                          ; =0x1
	bl	_rt_dump_scalar
Lloh18:
	adrp	x0, l_.str.15@PAGE
Lloh19:
	add	x0, x0, l_.str.15@PAGEOFF
	movi	d0, #0000000000000000
	movi	d1, #0000000000000000
	movi	d2, #0000000000000000
	mov	x1, x22
	mov	w2, #0                          ; =0x0
	mov	x3, #-1                         ; =0xffffffffffffffff
	mov	x4, #0                          ; =0x0
	mov	w5, #1                          ; =0x1
	bl	_rt_dump_scalar
Lloh20:
	adrp	x0, l_.str.16@PAGE
Lloh21:
	add	x0, x0, l_.str.16@PAGEOFF
Lloh22:
	adrp	x23, l_.str.18@PAGE
Lloh23:
	add	x23, x23, l_.str.18@PAGEOFF
Lloh24:
	adrp	x2, _arr.0@PAGE
Lloh25:
	add	x2, x2, _arr.0@PAGEOFF
	mov	x1, x23
	mov	x3, x20
	mov	w4, #2                          ; =0x2
	bl	_rt_dump_array
Lloh26:
	adrp	x0, l_.str.19@PAGE
Lloh27:
	add	x0, x0, l_.str.19@PAGEOFF
	movi	d0, #0000000000000000
	movi	d1, #0000000000000000
	movi	d2, #0000000000000000
	mov	x1, x22
	mov	x2, x21
	mov	x3, x19
	mov	x4, #0                          ; =0x0
	mov	w5, #1                          ; =0x1
	bl	_rt_dump_scalar
Lloh28:
	adrp	x0, l_.str.20@PAGE
Lloh29:
	add	x0, x0, l_.str.20@PAGEOFF
	movi	d1, #0000000000000000
	movi	d2, #0000000000000000
	mov	x1, x23
	mov	x2, x26
	mov	x3, #0                          ; =0x0
	mov	x4, #0                          ; =0x0
	mov	w5, #1                          ; =0x1
	fmov	d0, d8
	bl	_rt_dump_scalar
	mov	w0, #0                          ; =0x0
	ldp	x29, x30, [sp, #112]            ; 16-byte Folded Reload
	ldp	x20, x19, [sp, #96]             ; 16-byte Folded Reload
	ldp	x22, x21, [sp, #80]             ; 16-byte Folded Reload
	ldp	x24, x23, [sp, #64]             ; 16-byte Folded Reload
	ldp	x26, x25, [sp, #48]             ; 16-byte Folded Reload
	ldp	x28, x27, [sp, #32]             ; 16-byte Folded Reload
	ldp	d9, d8, [sp, #16]               ; 16-byte Folded Reload
	add	sp, sp, #128
	ret
LBB0_21:                                ; %fail2
Lloh30:
	adrp	x8, l_.str.1@PAGE
Lloh31:
	add	x8, x8, l_.str.1@PAGEOFF
Lloh32:
	adrp	x9, l_.str.0@PAGE
Lloh33:
	add	x9, x9, l_.str.0@PAGEOFF
	cmp	x0, #0
	csel	x2, x9, x8, lt
Lloh34:
	adrp	x1, l_.str.5@PAGE
Lloh35:
	add	x1, x1, l_.str.5@PAGEOFF
	mov	w0, #1042                       ; =0x412
	bl	_rt_fail
LBB0_22:                                ; %fail5
Lloh36:
	adrp	x8, l_.str.1@PAGE
Lloh37:
	add	x8, x8, l_.str.1@PAGEOFF
Lloh38:
	adrp	x9, l_.str.0@PAGE
Lloh39:
	add	x9, x9, l_.str.0@PAGEOFF
	cmp	x10, #0
	csel	x2, x9, x8, lt
Lloh40:
	adrp	x1, l_.str.2@PAGE
Lloh41:
	add	x1, x1, l_.str.2@PAGEOFF
	mov	w0, #1053                       ; =0x41d
	bl	_rt_fail
	.loh AdrpAdd	Lloh0, Lloh1
	.loh AdrpAdd	Lloh2, Lloh3
	.loh AdrpAdd	Lloh28, Lloh29
	.loh AdrpAdd	Lloh26, Lloh27
	.loh AdrpAdd	Lloh24, Lloh25
	.loh AdrpAdd	Lloh22, Lloh23
	.loh AdrpAdd	Lloh20, Lloh21
	.loh AdrpAdd	Lloh18, Lloh19
	.loh AdrpAdd	Lloh16, Lloh17
	.loh AdrpAdd	Lloh14, Lloh15
	.loh AdrpAdd	Lloh12, Lloh13
	.loh AdrpAdd	Lloh10, Lloh11
	.loh AdrpAdd	Lloh8, Lloh9
	.loh AdrpAdd	Lloh6, Lloh7
	.loh AdrpAdd	Lloh4, Lloh5
	.loh AdrpAdd	Lloh34, Lloh35
	.loh AdrpAdd	Lloh32, Lloh33
	.loh AdrpAdd	Lloh30, Lloh31
	.loh AdrpAdd	Lloh40, Lloh41
	.loh AdrpAdd	Lloh38, Lloh39
	.loh AdrpAdd	Lloh36, Lloh37
	.cfi_endproc
                                        ; -- End function
	.section	__TEXT,__cstring,cstring_literals
	.p2align	4, 0x0                          ; @.str.0
l_.str.0:
	.asciz	"bad array offset"

	.p2align	4, 0x0                          ; @.str.1
l_.str.1:
	.asciz	"array offset too large"

l_.str.2:                               ; @.str.2
	.asciz	"fstrarr"

l_.str.5:                               ; @.str.5
	.asciz	"fgetarr"

l_.str.8:                               ; @.str.8
	.asciz	"x"

l_.str.9:                               ; @.str.9
	.asciz	"rtl"

l_.str.10:                              ; @.str.10
	.asciz	"y"

l_.str.11:                              ; @.str.11
	.asciz	"z"

l_.str.12:                              ; @.str.12
	.asciz	"int"

l_.str.13:                              ; @.str.13
	.asciz	"n"

l_.str.14:                              ; @.str.14
	.asciz	"j"

l_.str.15:                              ; @.str.15
	.asciz	"i"

l_.str.16:                              ; @.str.16
	.asciz	"A"

l_.str.18:                              ; @.str.18
	.asciz	"flt"

l_.str.19:                              ; @.str.19
	.asciz	"k"

l_.str.20:                              ; @.str.20
	.asciz	"t"

.zerofill __DATA,__bss,_arr.0,16777216,4 ; @arr.0
.subsections_via_symbols
