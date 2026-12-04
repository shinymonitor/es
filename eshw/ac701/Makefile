.PHONY: build run clean

SRC = ../es.sv ../memory.sv ../mcu.sv io.sv tb.sv

build: sim

sim: $(SRC)
	iverilog -g2012 -o sim $(SRC)

run: sim
	vvp sim

clean:
	rm -f sim ac701.vcd
