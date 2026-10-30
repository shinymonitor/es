`timescale 1ns/1ps

module mcu #(
    parameter int WIDTH = 16,
    parameter int DEPTH = 65536
)(
    input  logic                    clk,
    input  logic                    rst,
    output logic                    rd,
    output logic [WIDTH-1:0]        io_addr,
    inout  wire  signed [WIDTH-1:0] io_data,
    output logic                    io_clk,
    output logic                    io_rw,
    output logic                    io_enable
);

logic [WIDTH-1:0]        sys_addr;
wire  signed [WIDTH-1:0] sys_data;
logic                    sys_rw, sys_io;

es #(.WIDTH(WIDTH)) cpu (
    .clk   (clk),
    .rst   (rst),
    .addr  (sys_addr),
    .data  (sys_data),
    .rw    (sys_rw),
    .io    (sys_io),
    .rd    (rd)
);

memory #(.WIDTH(WIDTH), .DEPTH(DEPTH)) ram (
    .clk   (clk),
    .rw    (sys_rw),
    .io    (sys_io),
    .addr  (sys_addr),
    .data  (sys_data)
);

assign io_data  = (sys_io && sys_rw)  ? sys_data : {WIDTH{1'bz}};
assign sys_data = (sys_io && !sys_rw) ? io_data  : {WIDTH{1'bz}};

assign io_addr   = sys_addr;
assign io_clk    = clk;
assign io_rw     = sys_rw;
assign io_enable = sys_io;

endmodule
