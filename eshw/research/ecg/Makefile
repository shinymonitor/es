SECONDS ?= 15
ESASM   ?= ../../../esasm/esasm
CFLAGS  ?= -std=c99 -O2 -Wall -Wextra -Werror

.PHONY: all check sim clean

all: ecg.es expected.txt

gen: gen.c
	$(CC) $(CFLAGS) -o $@ $<

ecg: ecg.c ecg.h
	$(CC) $(CFLAGS) -o $@ ecg.c

esrun: esrun.c ../../../es.h
	$(CC) $(CFLAGS) -o $@ esrun.c

samples.txt: gen
	./gen $(SECONDS) > $@

samples.esasm: gen
	./gen -esasm $(SECONDS) > $@

expected.txt: ecg samples.txt
	./ecg < samples.txt > $@

ecg.es: ecg.esasm samples.esasm
	cat ecg.esasm samples.esasm > ecg_full.esasm
	$(ESASM) ecg_full.esasm $@

# ES output against the reference
check: ecg.es expected.txt esrun
	./esrun ecg.es > es.txt
	cmp es.txt expected.txt && echo "ES matches the reference"

# the same on the ES hardware (../../es.sv in iverilog), prints the cycles
sim: ecg.es expected.txt
	$(MAKE) -C ../.. sim32
	vvp -n ../../sim32 +prog=ecg.es > hw.txt
	grep '^\[' hw.txt
	grep -v '^\[' hw.txt | grep . | cmp - expected.txt && echo "hardware matches the reference"

clean:
	rm -f gen ecg esrun samples.txt samples.esasm expected.txt ecg_full.esasm ecg.es es.txt hw.txt
