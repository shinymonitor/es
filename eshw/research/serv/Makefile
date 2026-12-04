# The ECG benchmark on SERV.
#
#   make run               RV32I (default), output checked against the reference
#   make run ARCH=rv32ic   with COMPRESSED
#   make ge                gate count of serv_rf_top: the register file RAM is counted as flip-flops;
#                          serv_top is the core alone (see ../README.md)
#
# The program comes from ../ecg/rv (needs clang and ld.lld). SERV has no M extension here (MDU = 0).

ARCH ?= rv32i
C    := $(if $(findstring c,$(subst rv32,,$(ARCH))),1,0)
HEX  := ../ecg/rv/ecg_$(ARCH).hex
RTL  := $(filter-out serv_synth_wrapper.v serv_debug.v,$(wildcard serv_*.v))

.PHONY: run ge hex clean

sim_$(ARCH): tb.sv $(RTL)
	iverilog -g2012 -P tb.C=$(C) -o $@ tb.sv $(RTL)

hex:
	$(MAKE) -C ../ecg/rv ARCH=$(ARCH)
	$(MAKE) -C ../ecg expected.txt

run: sim_$(ARCH) hex
	vvp -n sim_$(ARCH) +hex=$(HEX) > out_$(ARCH).txt
	grep '^\[' out_$(ARCH).txt
	grep -v '^\[' out_$(ARCH).txt | grep . | cmp - ../ecg/expected.txt && echo "serv $(ARCH) matches the reference"

ge:
	../../ge.sh -P COMPRESSED=$(C) serv_top $(RTL)

clean:
	rm -f sim_rv32* out_rv32*.txt
