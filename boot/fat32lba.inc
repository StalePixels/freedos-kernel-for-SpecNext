; FAT32 code that the boot ROMs of the PC cores share: finds KERNEL.SYS in the
; root directory with LBA reads and loads it.
; You can use and copy source code and binaries under the terms of the
; GNU Public License (GPL), version 2 or newer. See www.gnu.org for more.

; Based on earlier work by FreeDOS kernel hackers, modified heavily by
; Eric Auer and Jon Gentle in 7 / 2003.
; Modified 12 / 2026: 8086 version of boot/boot32lb.asm, FreeDOS kernel.
;
; Each macro is used once. The file that uses them has to supply:
;   DS = SS, with BP on a copy of the FAT32 boot sector
;   the names of the boot sector fields, fat_sector, fat_start and data_start
;   LOADSEG, FATSEG, and loadsegoff_60, a far pointer to LOADSEG:0
;   filename, 11 bytes in DS
;   boot_error, for no such file, and boot_success, for a loaded file
; FAT32_READDISK with a number also needs tries_left, a byte, and read_failed.
;
; 32-bit sector and cluster numbers are held in DX:AX.

%macro FAT32_LOAD_KERNEL 0

;	CALCPARAMS: figure out where FAT and DATA area starts
;	(modifies AX CX DX, sets fat_start and data_start variables)

calc_params:	mov	ax, [nHidden]
		mov	dx, [nHidden+2]
		add	ax, [bsResSectors]
		adc	dx, byte 0
		mov	[fat_start], ax		; first FAT sector
		mov	[fat_start+2], dx

		mov	cx, [bsFATs]		; the byte after the bsFATs db
						; is 0 by FAT32 definition
cp_add_fat:	add	ax, [xsectPerFat]
		adc	dx, [xsectPerFat+2]
		loop	cp_add_fat
		mov	[data_start], ax	; first DATA sector
		mov	[data_start+2], dx

		mov	[fat_sector], cx	; init buffer status: sector 0
		mov	[fat_sector+2], cx	; is never a FAT sector

; -------------

; FINDFILE:	Searches for the file in the root directory.
; Returns:	DX:AX = first cluster of file

		mov	ax, [xrootClst]		; root dir cluster
		mov	dx, [xrootClst+2]

ff_next_clust:	push	dx			; save cluster
		push	ax
		call	convert_cluster
		jc	boot_error		; EOC encountered
		; CX is sectors in cluster, DX:AX is sector

ff_next_sector:	les	bx, [loadsegoff_60]	; load to loadseg:0
		call	readDisk
		xor	di, di			; first dir. entry in this sector

		; Search for KERNEL.SYS file name, and find start cluster.
ff_next_entry:	push	cx
		mov	cx, 11
		mov	si, filename
		repe	cmpsb
		pop	cx			; (keeps the flags)
		jz	ff_done		; note that di now is at dirent+11

		add	di, byte 0x20		; next directory entry
		and	di, strict word 0xffe0	; (the imm8 form of AND is not
						; in Intel's 8086 opcode list)
		cmp	di, [bsBytesPerSec]	; end of sector reached?
		jnz	ff_next_entry

		loop	ff_next_sector		; next sector in cluster

		pop	ax			; restore current cluster
		pop	dx
		call	next_cluster		; find next cluster
		jmp	short ff_next_clust

ff_done:	mov	dx, [es:di+0x14-11]	; get cluster number HI
		mov	ax, [es:di+0x1A-11]	; get cluster number LO

		sub	bx, bx			; ES points to LOADSEG
						; (kernel -> ES:BX)

; -------------

read_kernel:	push	dx
		push	ax
		call	convert_cluster
		jc	boot_success		; EOC encountered - done
		; CX is sectors in cluster, DX:AX is sector

rk_in_cluster:	call	readDisk
		loop	rk_in_cluster		; loop over sect. in cluster

		pop	ax
		pop	dx
		call	next_cluster
		jmp	short read_kernel

%endmacro

%macro FAT32_CLUSTERS 0

; given a cluster number, find the number of the next cluster in
; the FAT chain. Needs fat_start.
; input:	DX:AX - cluster
; output:	DX:AX - next cluster
; modifies	CX SI DI

next_cluster:	push	es
		push	bx

		mov	cx, [bsBytesPerSec]
		shr	cx, 1
		shr	cx, 1			; FAT entries per sector

		; Divide in two steps: the quotient can exceed 16 bits.
		mov	si, ax
		xchg	ax, dx
		xor	dx, dx
		div	cx
		xchg	ax, si			; SI is quotient HI
		div	cx			; AX is quotient LO
		mov	di, dx
		shl	di, 1
		shl	di, 1			; offset of entry in sector
		mov	dx, si

		add	ax, [fat_start]		; absolute sector number now
		adc	dx, [fat_start+2]

		mov	bx, FATSEG
		mov	es, bx
		sub	bx, bx

		cmp	ax, [fat_sector]	; already buffered?
		jne	cn_read
		cmp	dx, [fat_sector+2]
		je	cn_buffered
cn_read:	mov	[fat_sector], ax	; number of buffered sector
		mov	[fat_sector+2], dx
		call	readDisk

cn_buffered:	les	ax, [es:di]		; read next cluster number
		mov	dx, es
		and	dh, 0x0f		; mask out top 4 bits

		pop	bx
		pop	es
		ret

;-----------------------------------------------------------------------

; Convert cluster number to the absolute sector number
; ... or return carry if EndOfChain! Needs data_start.
; input:	DX:AX - target cluster
; output:	DX:AX - absolute sector
;		CX - sectors per cluster, 1 to 256
;		carry clear
;		(if carry set, DX:AX unchanged, end of chain)

convert_cluster:
		cmp	ax, 0xfff8	; if end of cluster chain...
		mov	cx, dx
		sbb	cx, 0x0fff	; (DX:AX >= 0x0ffffff8)
		cmc
		jc	cc_return	; indicate EOC by carry

		; sector = (cluster-2) * clustersize + data_start
		sub	ax, byte 2
		sbb	dx, byte 0

		mov	ch, [bsSecPerClust]	; a power of 2, 0 means 256
		dec	ch		; spc - 1, has one bit set for each
		mov	cl, ch		; doubling of the cluster number
cc_double:	shr	ch, 1
		jnc	cc_doubled
		shl	ax, 1
		rcl	dx, 1
		jmp	short cc_double
cc_doubled:	inc	cx		; CH is 0 here, so CX is spc

		add	ax, [data_start]
		adc	dx, [data_start+2]
		; here, carry is unset (unless parameters are wrong)
cc_return:	ret

%endmacro

%macro FAT32_READDISK 0-1 0

; Read a sector from disk, using LBA. Without a macro parameter it retries
; until the read succeeds. The parameter is the largest number of tries: after
; the last one the code goes to read_failed.
; input:	DX:AX - 32-bit DOS sector number
;		ES:BX - destination buffer
;		(will be filled with 1 sector of data)
; output:	ES:BX points one byte after the last byte read.
;		DX:AX - next sector
; modifies	SI

readDisk:	push	cx
%if %1
		mov	byte [tries_left], %1
%endif

read_next:	xor	cx, cx
		push	cx
		push	cx	; [C] sector number high 32bit
		push	dx
		push	ax	; [8] sector number low 32bit
		push	es	; [6] buffer segment
		push	bx	; [4] buffer offset
		inc	cx
		push	cx	; [2] 1 sector (word)
		mov	cl, 16
		push	cx	; [0] size of parameter block (word)
		mov	si, sp
		mov	dl, [drive]
		mov	ah, 42h	; disk read
		int	0x13
		jnc	read_done	; jump if no error

		xor	ah, ah		; else, reset and retry
		int	0x13
		stc

read_done:	pop	cx		; remove parameter block from stack
		pop	cx		; (without changing flags!)
		pop	bx
		pop	es
		pop	ax
		pop	dx
		pop	cx
		pop	cx
%if %1
		jnc	read_ok
		dec	byte [tries_left]
		jnz	read_next
		jmp	read_failed
read_ok:
%else
		jc	read_next
%endif

		inc	ax			; next sector
		jnz	no_carry
		inc	dx
no_carry:	add	bx, [bsBytesPerSec]
		jnc	no_incr_es		; if overflow...

		mov	cx, es
		add	ch, 0x10		; ...add 1000h to ES
		mov	es, cx

no_incr_es:	pop	cx
		ret

%endmacro
