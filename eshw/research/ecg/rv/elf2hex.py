#!/usr/bin/env python3
"""elf2hex.py  ELF32 little-endian program -> $readmemh file of 32-bit words, and its size.

    elf2hex.py program.elf program.hex [words]       words: memory size, default 16384 (64 KiB)

Copies every loadable segment (PT_LOAD, file bytes only: .bss stays zero) to its physical address.
Prints the size of each allocated section (.text is the code).
No dependencies, so no RISC-V binutils are needed.
"""

import struct
import sys


def main():
    if len(sys.argv) not in (3, 4):
        sys.exit(__doc__)
    words = int(sys.argv[3]) if len(sys.argv) == 4 else 16384
    elf = open(sys.argv[1], "rb").read()
    if elf[:4] != b"\x7fELF" or elf[4] != 1 or elf[5] != 1:
        sys.exit("not a 32-bit little-endian ELF file")
    phoff, = struct.unpack_from("<I", elf, 0x1C)
    phentsize, phnum = struct.unpack_from("<HH", elf, 0x2A)

    mem = bytearray(4 * words)
    for i in range(phnum):
        p_type, offset, _vaddr, paddr, filesz, memsz, _flags, _align = struct.unpack_from("<8I", elf, phoff + i * phentsize)
        if p_type != 1 or memsz == 0:
            continue
        if paddr + memsz > len(mem):
            sys.exit("segment at 0x%x (%d bytes) does not fit in %d words" % (paddr, memsz, words))
        mem[paddr:paddr + filesz] = elf[offset:offset + filesz]

    shoff, = struct.unpack_from("<I", elf, 0x20)
    shentsize, shnum, shstrndx = struct.unpack_from("<HHH", elf, 0x2E)
    sections = [struct.unpack_from("<10I", elf, shoff + i * shentsize) for i in range(shnum)]
    names = sections[shstrndx][4]
    sizes = []
    for sh in sections:
        if sh[2] & 2 and sh[5]:             # SHF_ALLOC, non-empty
            name = elf[names + sh[0]:elf.index(b"\0", names + sh[0])].decode()
            sizes.append("%s %d" % (name, sh[5]))

    with open(sys.argv[2], "w") as f:
        for w in struct.iter_unpack("<I", mem):
            f.write("%08x\n" % w[0])
    print("%s bytes: %s" % (sys.argv[1], ", ".join(sizes)))


if __name__ == "__main__":
    main()
