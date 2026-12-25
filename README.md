# FreeDOS kernel for SpecNext

FreeDOS boot code for PCs with an 8086 or 8088. The FreeDOS boot sector that this code comes from needs a 386. [PCXT](https://github.com/StalePixels/PCXT-for-SpecNext) and [Next186 PC](https://github.com/StalePixels/next186-for-SpecNext), our PC cores for the ZX Spectrum Next, start FreeDOS with it.

This is a changed copy of **[FreeDOS kernel](https://github.com/FDOS/kernel)**. For the original project, its documentation and its issues, go there.

## What we changed

The branch `specnext` is the original at commit [`4b1a88d`](https://github.com/FDOS/kernel/commit/4b1a88d) with these changes:

- `boot/boot32lb86.asm` is the FAT32 LBA boot sector for the 8086, from `boot/boot32lb.asm`.
- `boot/fat32lba.inc` finds and loads `KERNEL.SYS`. The boot ROMs of both cores use it.
- `.gitattributes` keeps the line ends of these two files.

[See every changed line](https://github.com/StalePixels/freedos-kernel-for-SpecNext/compare/4b1a88d...specnext). The licences are those of the original.

---

The README of the original project follows.

fd kernel
=========

FreeDOS kernel - current 0xFD version is 2.45 (2045)

http://www.fdos.org/kernel/

The FreeDOS kernel implements the core MS/PC-DOS (R) compatible functions.  It is derived from Pat Villani's DOS-C kernel and released under the GPL v2.  Please see http://www.freedos.org/ for more details about the FreeDOS (TM) Project.   This was originally a branch based on 2042 SVN 0xFD kernel; the full svn history has since been added to git (see other branches) and current development of release kernels are available here.  Please fork and submit a Pull Request!

Compiled kernels ready to use (just copy kernel.sys over an existing install) are available at http://www.fdos.org/kernel/testing/git/ - also available are the source archive and fdpkg compatible packages.  *** TODO update links/upload archives


This version of the kernel is intended only for 8086+ or 80386+ IBM compatible computers in continuation of the goals of the FreeDOS Project.  Please see http://www.fdos.org/kernel for my 0xDC kernel that is work on merging back in some of the original portability aspects and other supported features at the cost of some compatibility with older hardware/software.

Please feel free to email me - PerditionC@gmail.com

Now with automatic builds and soon tests [![Build](../../workflows/Build/badge.svg)](../../actions)
