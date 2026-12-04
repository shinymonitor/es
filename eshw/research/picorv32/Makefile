# The ECG benchmark on PicoRV32.
#
#   make run               RV32I (default), output checked against the reference
#   make run ARCH=rv32im   with ENABLE_MUL and ENABLE_DIV
#   make run ARCH=rv32imc  and COMPRESSED_ISA
#   make ge                gate count of the configuration
#
# The program comes from ../ecg/rv (needs clang and ld.lld).

ARCH ?= rv32i
MUL  := $(if $(findstring m,$(subst rv32,,$(ARCH))),1,0)
C    := $(if $(findstring c,$(subst rv32,,$(ARCH))),1,0)
HEX  := ../ecg/rv/ecg_$(ARCH).hex

.PHONY: run ge hex clean

sim_$(ARCH): tb.sv picorv32.v
	iverilog -g2012 -P tb.MUL=$(MUL) -P tb.C=$(C) -o $@ tb.sv picorv32.v

hex:
	$(MAKE) -C ../ecg/rv ARCH=$(ARCH)
	$(MAKE) -C ../ecg expected.txt

run: sim_$(ARCH) hex
	vvp -n sim_$(ARCH) +hex=$(HEX) > out_$(ARCH).txt
	grep '^\[' out_$(ARCH).txt
	grep -v '^\[' out_$(ARCH).txt | grep . | cmp - ../ecg/expected.txt && echo "picorv32 $(ARCH) matches the reference"

ge:
	../../ge.sh -P ENABLE_MUL=$(MUL) -P ENABLE_DIV=$(MUL) -P COMPRESSED_ISA=$(C) picorv32 picorv32.v

clean:
	rm -f sim_rv32* out_rv32*.txt
