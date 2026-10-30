`timescale 1ns/1ps

// testbench
// iverilog -g2012 -o sim subleq.sv memory.sv mcu.sv tb.sv && vvp sim

module tb;

parameter int WIDTH    = 16;
parameter int DEPTH    = 65536;
parameter int IO_PORTS = 16; // IO ports modelled by this testbench
parameter int CLK_HALF = 1;
parameter int TIMEOUT  = 500_000;

logic                    clk, rst, rd;
logic [WIDTH-1:0]        io_addr;
wire  signed [WIDTH-1:0] io_data;
logic                    io_clk, io_rw, io_enable;
logic                    halted;

logic signed [WIDTH-1:0] io_in [0:IO_PORTS-1];

initial begin
    for (int i = 0; i < IO_PORTS; i++) io_in[i] = '0;
    io_in[0] = 16'sd3;
end

assign io_data = (io_enable && !io_rw) ? io_in[io_addr[$clog2(IO_PORTS)-1 : 0]] : {WIDTH{1'bz}};

mcu #(.WIDTH(WIDTH), .DEPTH(DEPTH)) dut (
    .clk       (clk),
    .rst       (rst),
    .rd        (rd),
    .io_addr   (io_addr),
    .io_data   (io_data),
    .io_clk    (io_clk),
    .io_rw     (io_rw),
    .io_enable (io_enable)
);

initial clk = 0;
always  #(CLK_HALF) clk = ~clk;


always @(posedge clk) begin
    if (io_enable && !io_rw) $display("[%6t ns]  IO  IN   port=%0d  ->  val=%0d", $time, io_addr, $signed(io_in[io_addr[$clog2(IO_PORTS)-1:0]]));
end

always @(posedge clk) begin
    if (io_enable && io_rw) $display("[%6t ns]  IO  OUT  port=%0d  ->  val=%0d  (0x%04X)", $time, io_addr, $signed(io_data), io_data);
end

initial halted = 0;
always @(posedge clk) begin
    if (rd && !halted) begin
        halted <= 1;
        $display("[%6t ns]  HALT -- rd asserted", $time);
    end
end

initial begin
    $dumpfile("subleq.vcd");
    $dumpvars(0, tb);

    rst = 1;
    halted = 0;
    repeat (4) @(posedge clk);
    @(negedge clk);
    rst = 0;
    $display("[%6t ns]  Reset released -- MCU running", $time);

    fork
        begin : wait_halt
            @(posedge halted);
            #(CLK_HALF * 4);
            dump_mem(0, 18);
            $finish;
        end
        begin : watchdog
            #(TIMEOUT);
            $display("[%6t ns]  WATCHDOG: no HALT -- aborting", $time);
            $finish;
        end
    join_any
    disable fork;
end

task automatic dump_mem(input int lo, input int hi);
    $display("--- RAM dump [%0d:%0d] ---", lo, hi);
    for (int i = lo; i <= hi; i++) $display("  mem[%3d] = %6d  (0x%04X)", i, $signed(dut.ram.mem[i]), dut.ram.mem[i]);
    $display("-------------------------");
endtask

endmodule
