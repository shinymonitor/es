.PHONY: build run ge clean

WIDTH ?= 32
PROG  ?= ../esasm/examples/hello.es

build: sim$(WIDTH)

sim$(WIDTH): es.sv memory.sv mcu.sv tb.sv
	iverilog -g2012 -P tb.WIDTH=$(WIDTH) -o $@ es.sv memory.sv mcu.sv tb.sv

run: sim$(WIDTH)
	vvp -n sim$(WIDTH) +prog=$(PROG)

ge:
	./ge.sh -P WIDTH=$(WIDTH) es es.sv

clean:
	rm -f sim16 sim32
