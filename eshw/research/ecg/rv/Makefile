# The ECG benchmark for RV32: ecg_$(ARCH).hex, loaded by ../../picorv32 and ../../serv testbenches.
#
#   make                 ARCH=rv32i (default) or rv32im
#
# Needs clang (any build with the RISC-V target) and ld.lld: on Fedora `dnf install clang lld`.

ARCH    ?= rv32i
SECONDS ?= 15
CC      := clang --target=riscv32 -march=$(ARCH) -mabi=ilp32
CFLAGS  ?= -Os -ffreestanding -fno-builtin -nostdlib -mno-relax -Wall -Wextra -Werror
LLD     ?= ld.lld

# software multiply and divide only without the M extension
LIBGCC := $(if $(findstring m,$(subst rv32,,$(ARCH))),,libgcc.c)

.PHONY: all clean

all: ecg_$(ARCH).hex

samples.c: ../gen.c
	$(MAKE) -C .. gen
	../gen -c $(SECONDS) > $@

ecg_$(ARCH).elf: start.S main.c samples.c $(LIBGCC) ../ecg.h link.ld
	$(CC) $(CFLAGS) -c start.S -o start_$(ARCH).o
	$(CC) $(CFLAGS) -c main.c -o main_$(ARCH).o
	$(CC) $(CFLAGS) -c samples.c -o samples_$(ARCH).o
	$(if $(LIBGCC),$(CC) $(CFLAGS) -c libgcc.c -o libgcc_$(ARCH).o)
	$(LLD) -T link.ld -o $@ start_$(ARCH).o main_$(ARCH).o samples_$(ARCH).o $(if $(LIBGCC),libgcc_$(ARCH).o)

ecg_$(ARCH).hex: ecg_$(ARCH).elf elf2hex.py
	python3 elf2hex.py $< $@

clean:
	rm -f samples.c *.o *.elf *.hex
