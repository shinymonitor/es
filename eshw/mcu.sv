`timescale 1ns/1ps

// top-level microcontroller: ES CPU + RAM
//
// No tri-states outside the CPU: the only shared net is the CPU's own data pin. es.sv drives it exactly when its rw
// output is 1, so the mcu drives it only when rw is 0. The two enables are opposite, so synthesis turns them into a 2:1 mux.
//
// While rst = 1 the CPU is held and the load_* pins (the boot loader) write the RAM instead: the clock strobes the write.
// I/O pins: io_enable = 1 marks a port access, io_rw = 1 an out(io_addr, io_dout), 0 an in(io_addr) that reads io_din.
// The CPU takes io_din at the rising edge that ends the access; there is no wait pin, so a slow device stops the clock.

module mcu #(
    parameter int WIDTH = 16,
    parameter int DEPTH = 65536
)(
    input  logic                    clk,
    input  logic                    rst,           // 1 = CPU in reset, the loader owns the RAM
    output logic                    rd,            // 1 = halted

    output logic        [WIDTH-1:0] io_addr,       // the port
    output logic signed [WIDTH-1:0] io_dout,       // out: the value
    input  logic signed [WIDTH-1:0] io_din,        // in: the answer
    output logic                    io_clk,
    output logic                    io_rw,         // 0 = in, 1 = out
    output logic                    io_enable,     // 1 = port access this cycle

    input  logic                    load_we,       // while rst = 1: write load_data to load_addr
    input  logic        [WIDTH-1:0] load_addr,
    input  logic signed [WIDTH-1:0] load_data
);

logic        [WIDTH-1:0] cpu_addr;
logic                    cpu_rw, cpu_io;
wire  signed [WIDTH-1:0] cpu_data;                 // driven by the CPU when cpu_rw = 1, by the mux below otherwise
logic signed [WIDTH-1:0] ram_dout;

es #(.WIDTH(WIDTH)) cpu (
    .clk   (clk),
    .rst   (rst),
    .addr  (cpu_addr),
    .data  (cpu_data),
    .rw    (cpu_rw),
    .io    (cpu_io),
    .rd    (rd)
);

assign cpu_data = cpu_rw ? {WIDTH{1'bz}} : (cpu_io ? io_din : ram_dout);

memory #(.WIDTH(WIDTH), .DEPTH(DEPTH)) ram (
    .clk   (clk),
    .we    (rst ? load_we   : (cpu_rw && !cpu_io)),
    .addr  (rst ? load_addr : cpu_addr),
    .din   (rst ? load_data : cpu_data),
    .dout  (ram_dout)
);

assign io_addr   = cpu_addr;
assign io_dout   = cpu_data;
assign io_rw     = cpu_rw;
assign io_enable = cpu_io && !rst;
assign io_clk    = clk;

endmodule
