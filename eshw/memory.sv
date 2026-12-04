`timescale 1ns/1ps

// RAM, one port, synchronous: infers block RAM (32 x RAMB36 for 64K x 16 on 7 series)

module memory #(
    parameter int WIDTH = 16,
    parameter int DEPTH = 65536
)(
    input  logic                    clk,
    input  logic                    we,
    input  logic        [WIDTH-1:0] addr,
    input  logic signed [WIDTH-1:0] din,
    output logic signed [WIDTH-1:0] dout
);

localparam ABITS       = $clog2(DEPTH);
localparam [WIDTH-1:0] SENTINEL = {WIDTH{1'b1}};

(* ram_style = "block" *) logic signed [WIDTH-1:0] mem [0:DEPTH-1];

initial begin
    for (int i = 0; i < DEPTH; i++) mem[i] = '0;
    // a      b     c     d
    mem[0]  = SENTINEL; mem[1]  = 16'd0;  mem[2]  = 16'd16; mem[3]  = 16'd4;   // mem[16] = in(port 0): version, 1
    mem[4]  = 16'd17; mem[5] = 16'd16; mem[6]  = 16'd17; mem[7]  = 16'd8;   // mem[17] = mem[17] - mem[16]
    mem[8]  = 16'd17; mem[9] = SENTINEL;   mem[10] = 16'd2;  mem[11] = 16'd12;  // out(port 2, mem[17]): prints 9
    mem[12] = 16'd18; mem[13] = 16'd18; mem[14] = 16'd18; mem[15] = SENTINEL;   // halt: mem[18] - mem[18] = 0, goto SENTINEL
    mem[16] = 16'd0;
    mem[17] = 16'd10;
end

always_ff @(negedge clk) begin
    if (we) mem[addr[ABITS-1:0]] <= din;
    dout <= mem[addr[ABITS-1:0]];
end

endmodule