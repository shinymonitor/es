`timescale 1ns/1ps

// PicoRV32 testbench: runs a program from ../ecg/rv (64 KiB RAM at 0, OUT at 0x80000000, HALT at 0x80000004).
//
//   vvp -n sim +hex=../ecg/rv/ecg_rv32i.hex [+max=N]
//
// The RAM answers in the same cycle (mem_ready = mem_valid, combinational read), like the RAM of ES's testbench:
// no wait states, so the cycles are the core's own. Prints every OUT word, then cycles and instructions.

module tb;

parameter MUL = 0;          // RV32IM: ENABLE_MUL and ENABLE_DIV
parameter C   = 0;          // RV32IMC: COMPRESSED_ISA

localparam WORDS = 16384;

logic clk = 0, resetn = 0;
always #5 clk = ~clk;

logic        mem_valid, mem_instr, mem_ready;
logic [31:0] mem_addr, mem_wdata, mem_rdata;
logic [3:0]  mem_wstrb;
logic        trap;

picorv32 #(
    .ENABLE_MUL     (MUL),
    .ENABLE_DIV     (MUL),
    .COMPRESSED_ISA (C)
) dut (
    .clk(clk), .resetn(resetn), .trap(trap),
    .mem_valid(mem_valid), .mem_instr(mem_instr), .mem_ready(mem_ready),
    .mem_addr(mem_addr), .mem_wdata(mem_wdata), .mem_wstrb(mem_wstrb), .mem_rdata(mem_rdata),
    .mem_la_read(), .mem_la_write(), .mem_la_addr(), .mem_la_wdata(), .mem_la_wstrb(),
    .pcpi_valid(), .pcpi_insn(), .pcpi_rs1(), .pcpi_rs2(),
    .pcpi_wr(1'b0), .pcpi_rd(32'b0), .pcpi_wait(1'b0), .pcpi_ready(1'b0),
    .irq(32'b0), .eoi(),
    .trace_valid(), .trace_data()
);

logic [31:0] mem [0:WORDS-1];

assign mem_ready = mem_valid;
assign mem_rdata = mem[mem_addr[15:2]];

longint cycles = 0, max_cycles = 1000000000;

always @(posedge clk) if (resetn) begin
    cycles <= cycles + 1;
    if (mem_valid && mem_wstrb != 0) begin
        if (mem_addr == 32'h80000000) $display("%0d", $signed(mem_wdata));
        else if (mem_addr == 32'h80000004) begin
            $display("\n[picorv32: %0d cycles, %0d instructions, %.2f cycles per instruction]",
                     cycles, dut.count_instr, real'(cycles) / dut.count_instr);
            $finish(0);
        end
        else if (mem_addr < 4 * WORDS) begin
            for (int i = 0; i < 4; i++) if (mem_wstrb[i]) mem[mem_addr[15:2]][8*i +: 8] <= mem_wdata[8*i +: 8];
        end
        else begin $display("write to 0x%08x: no device", mem_addr); $finish(1); end
    end
    if (trap) begin $display("trap at %0d cycles", cycles); $finish(1); end
    if (cycles >= max_cycles) begin $display("no halt after %0d cycles", cycles); $finish(1); end
end

initial begin
    string hex;
    if (!$value$plusargs("hex=%s", hex)) begin $display("usage: vvp -n sim +hex=program.hex [+max=N]"); $finish(1); end
    void'($value$plusargs("max=%d", max_cycles));
    $readmemh(hex, mem);
    repeat (4) @(posedge clk);
    resetn <= 1;
end

endmodule
