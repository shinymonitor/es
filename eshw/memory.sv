`timescale 1ns/1ps

module memory #(
    parameter int WIDTH = 16,
    parameter int DEPTH = 65536
)(
    input  logic                    clk,
    input  logic                    rw,  // 0 = read, 1 = write
    input  logic                    io,  // 1 = this cycle targets IO and not RAM
    input  logic        [WIDTH-1:0] addr,
    inout  wire  signed [WIDTH-1:0] data
);

localparam ABITS       = $clog2(DEPTH);
localparam [WIDTH-1:0] NULL = {WIDTH{1'b1}};

logic signed [WIDTH-1:0] mem [0:DEPTH-1];

initial begin
    for (int i = 0; i < DEPTH; i++) mem[i] = '0;
    // a      b     c     d
    mem[0]  = NULL; mem[1]  = 16'd0;  mem[2]  = 16'd16; mem[3]  = 16'd4;   // mem[16] = in(port 0)
    mem[4]  = 16'd17; mem[5] = 16'd16; mem[6]  = 16'd17; mem[7]  = 16'd8;   // mem[17] = mem[17] - mem[16]
    mem[8]  = 16'd17; mem[9] = NULL;   mem[10] = 16'd0;  mem[11] = 16'd12;  // out(port 0, mem[17])
    mem[12] = 16'd18; mem[13] = 16'd18; mem[14] = 16'd18; mem[15] = NULL;   // halt: mem[18] - mem[18] = 0, goto NULL
    mem[16] = 16'd0;
    mem[17] = 16'd10;
end

assign data = (!io && !rw) ? mem[addr[ABITS-1:0]] : {WIDTH{1'bz}};
always_ff @(posedge clk) begin
    if (!io && rw) mem[addr[ABITS-1:0]] <= data;
end

endmodule