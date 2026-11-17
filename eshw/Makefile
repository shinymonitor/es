.PHONY: build run clean

build: sim

sim: es.sv memory.sv mcu.sv io.sv tb.sv
	iverilog -g2012 -o sim es.sv memory.sv mcu.sv io.sv tb.sv

run: sim
	vvp sim

clean:
	rm -f sim es.vcd
