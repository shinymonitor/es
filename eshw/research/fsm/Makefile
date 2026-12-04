# The ECG benchmark as an FSM.
#
#   make run     simulate, output checked against the reference
#   make ge      gate count (RAM outside the module)

.PHONY: run ge clean

sim: tb.sv ecg_fsm.sv
	iverilog -g2012 -o $@ tb.sv ecg_fsm.sv

run: sim
	$(MAKE) -C ../ecg samples.txt expected.txt
	vvp -n sim +samples=../ecg/samples.txt > out.txt
	grep '^\[' out.txt
	grep -v '^\[' out.txt | grep . | cmp - ../ecg/expected.txt && echo "ecg_fsm matches the reference"

ge:
	../../ge.sh ecg_fsm ecg_fsm.sv

clean:
	rm -f sim out.txt
