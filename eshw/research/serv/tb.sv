`timescale 1ns/1ps

// SERV testbench: runs a program from ../ecg/rv (64 KiB RAM at 0, OUT at 0x80000000, HALT at 0x80000004).
//
//   vvp -n sim +hex=../ecg/rv/ecg_rv32i.hex [+max=N]
//
// serv_rf_top (core + register file in a RAM inside it). The instruction and data buses are Wishbone, answered
// by one RAM the way SERV's own SoC (servant) does: ack one cycle after the request.
// Prints every OUT word, then cycles and instructions (instruction fetches).

module tb;

parameter C = 0;            // RV32IC: COMPRESSED

localparam WORDS = 16384;

logic clk = 0, rst = 1;
always #5 clk = ~clk;

logic [31:0] ibus_adr, ibus_rdt, dbus_adr, dbus_dat, dbus_rdt;
logic        ibus_cyc, ibus_ack, dbus_we, dbus_cyc, dbus_ack;
logic [3:0]  dbus_sel;

serv_rf_top #(
    .RESET_PC   (32'd0),
    .COMPRESSED (C)
) dut (
    .clk(clk), .i_rst(rst), .i_timer_irq(1'b0),
    .o_ibus_adr(ibus_adr), .o_ibus_cyc(ibus_cyc), .i_ibus_rdt(ibus_rdt), .i_ibus_ack(ibus_ack),
    .o_dbus_adr(dbus_adr), .o_dbus_dat(dbus_dat), .o_dbus_sel(dbus_sel), .o_dbus_we(dbus_we),
    .o_dbus_cyc(dbus_cyc), .i_dbus_rdt(dbus_rdt), .i_dbus_ack(dbus_ack),
    .o_ext_rs1(), .o_ext_rs2(), .o_ext_funct3(), .i_ext_rd(32'b0), .i_ext_ready(1'b0),
    .o_mdu_valid()
);

logic [31:0] mem [0:WORDS-1];

longint cycles = 0, instructions = 0, max_cycles = 1000000000;

always @(posedge clk) begin
    ibus_ack <= ibus_cyc && !ibus_ack;
    ibus_rdt <= mem[ibus_adr[15:2]];
    dbus_ack <= dbus_cyc && !dbus_ack;
    dbus_rdt <= mem[dbus_adr[15:2]];
    if (!rst) begin
        cycles <= cycles + 1;
        if (ibus_cyc && !ibus_ack) instructions <= instructions + 1;
        if (dbus_cyc && !dbus_ack && dbus_we) begin
            if (dbus_adr == 32'h80000000) $display("%0d", $signed(dbus_dat));
            else if (dbus_adr == 32'h80000004) begin
                $display("\n[serv: %0d cycles, %0d instructions, %.2f cycles per instruction]",
                         cycles, instructions, real'(cycles) / instructions);
                $finish(0);
            end
            else if (dbus_adr < 4 * WORDS) begin
                for (int i = 0; i < 4; i++) if (dbus_sel[i]) mem[dbus_adr[15:2]][8*i +: 8] <= dbus_dat[8*i +: 8];
            end
            else begin $display("write to 0x%08x: no device", dbus_adr); $finish(1); end
        end
        if (cycles >= max_cycles) begin $display("no halt after %0d cycles, %0d instructions", cycles, instructions); $finish(1); end
    end
end

initial begin
    string hex;
    if (!$value$plusargs("hex=%s", hex)) begin $display("usage: vvp -n sim +hex=program.hex [+max=N]"); $finish(1); end
    void'($value$plusargs("max=%d", max_cycles));
    $readmemh(hex, mem);
    repeat (4) @(posedge clk);
    rst <= 0;
end

endmodule
