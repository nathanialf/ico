# Campaign scaffolding for sce/libgb18030/fontlib.c, not a source file of the
# library: the one thing its object carries that the stubs cannot.
#
# This ELF has a 28th section header, an empty .mdebug.eabi64, that no other
# build has.  ee-gcc 2.96's cc1 opens every file with
# `.section .mdebug.eabi64` and `.previous`; ee-gcc 2.9-991111's has no such
# directive, and tools/gen_stub_s.py writes no such section.  The section holds
# no bytes and is not allocated; without it the ELF's section headers, and so
# its SHA-1, differ from the disc's.  It goes when an object of the library
# brings the section itself.
	.section .mdebug.eabi64
	.previous
