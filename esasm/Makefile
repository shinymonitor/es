.PHONY: all compile_examples run_examples clean_examples

EXAMPLES := $(patsubst %.esasm,%.es,$(wildcard examples/*.esasm))

all: esasm

esasm: main.c esasm.h picoch.h ../es.h
	gcc -o esasm main.c -Wall -Wextra -Werror -pedantic -Ofast

examples/%.es: examples/%.esasm esasm
	./esasm $< $@

compile_examples: $(EXAMPLES)

run_examples: compile_examples
	for file in $(EXAMPLES); do echo $$file; time ../esvm/esvm $$file; echo; done

clean_examples:
	rm -f examples/*.es
