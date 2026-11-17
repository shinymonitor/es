`timescale 1ns/1ps

// testbench: io + mcu, the host is modelled on the UART
// iverilog -g2012 -o sim es.sv memory.sv mcu.sv io.sv tb.sv && vvp sim

module tb;

parameter int WIDTH    = 16;
parameter int DEPTH    = 65536;
parameter int IO_PORTS = 16; // IO ports modelled by this testbench
parameter int CLK_HALF = 1;
parameter int TIMEOUT  = 500_000;
parameter int UART_CPB  = 16;          // clocks per UART bit (the board uses 434)
parameter int UART_IDLE = 2000;        // clocks of silence that end the program, longer than a byte (the board uses 100 ms)
parameter int HOST_WAIT = 40;          // clocks the host takes to answer an IN
parameter int LOAD_TIMEOUT = 200_000;  // ns, the whole upload

logic                    clk, rst, rd;
logic [WIDTH-1:0]        io_addr, load_addr;
logic signed [WIDTH-1:0] io_dout, io_din, load_data;
logic                    io_clk;
logic                    io_rw, io_enable, load_we;
logic                    halted;
logic                    rxd, txd, mcu_rst, mcu_ce;
logic                    host_halt;

logic signed [WIDTH-1:0] img [0:DEPTH-1];   // the program, as it was in memory.sv
int                      img_n;

logic signed [WIDTH-1:0] io_in [0:IO_PORTS-1];

initial begin
    for (int i = 0; i < IO_PORTS; i++) io_in[i] = '0;
    io_in[0] = 16'sd3;
end

// the mcu clock is the board clock stopped by mcu_ce, latched while clk is low like a BUFGCE
logic ce_l;
always_latch if (!clk) ce_l = mcu_ce;
wire mcu_clk = clk & ce_l;

io #(.WIDTH(WIDTH), .CLKS_PER_BIT(UART_CPB), .IDLE_CYCLES(UART_IDLE)) io (
    .clk       (clk),
    .rst       (rst),
    .rxd       (rxd),
    .txd       (txd),
    .mcu_rst   (mcu_rst),
    .mcu_ce    (mcu_ce),
    .mcu_rd    (rd),
    .io_addr   (io_addr),
    .io_dout   (io_dout),
    .io_din    (io_din),
    .io_rw     (io_rw),
    .io_enable (io_enable),
    .load_we   (load_we),
    .load_addr (load_addr),
    .load_data (load_data)
);

mcu #(.WIDTH(WIDTH), .DEPTH(DEPTH)) dut (
    .clk       (mcu_clk),
    .rst       (mcu_rst),
    .rd        (rd),
    .io_addr   (io_addr),
    .io_dout   (io_dout),
    .io_din    (io_din),
    .io_clk    (io_clk),
    .io_rw     (io_rw),
    .io_enable (io_enable),
    .load_we   (load_we),
    .load_addr (load_addr),
    .load_data (load_data)
);

initial clk = 0;
always  #(CLK_HALF) clk = ~clk;

// --- the host side of the UART ---

task automatic uart_send(input logic [7:0] b);
    rxd = 0;
    repeat (UART_CPB) @(posedge clk);
    for (int i = 0; i < 8; i++) begin
        rxd = b[i];
        repeat (UART_CPB) @(posedge clk);
    end
    rxd = 1;
    repeat (UART_CPB) @(posedge clk);
endtask

// the host listens all the time, like a PC with a UART buffer: a receiver process fills a FIFO
logic [7:0] rxq [0:255];
int         rxw = 0, rxr = 0;

always begin : host_rx
    logic [7:0] b;
    @(negedge txd);
    repeat (UART_CPB / 2) @(posedge clk);
    for (int i = 0; i < 8; i++) begin
        repeat (UART_CPB) @(posedge clk);
        b[i] = txd;
    end
    repeat (UART_CPB / 2) @(posedge clk);      // the middle of the stop bit, ready for the next start bit
    rxq[rxw[7:0]] = b;
    rxw = rxw + 1;
end

task automatic uart_recv(output logic [7:0] b);
    wait (rxw != rxr);
    b = rxq[rxr[7:0]];
    rxr = rxr + 1;
endtask

// frames from the board, see io.sv. IN is answered from io_in.
initial host_halt = 0;
always begin : host
    logic [7:0] hdr, b0, b1, b2, b3;
    logic [WIDTH-1:0] port;
    logic signed [WIDTH-1:0] val;
    uart_recv(hdr);
    case (hdr)
        8'h00: begin
            uart_recv(b0); uart_recv(b1); uart_recv(b2); uart_recv(b3);
            $display("[%t]  IO  OUT  port=%0d  ->  val=%0d  (0x%04X)", $time, {b1, b0}, $signed({b3, b2}), {b3, b2});
        end
        8'h01: begin
            uart_recv(b0); uart_recv(b1);
            port = {b1, b0};
            val  = io_in[port[$clog2(IO_PORTS)-1:0]];
            $display("[%t]  IO  IN   port=%0d  ->  val=%0d", $time, port, val);
            repeat (HOST_WAIT) @(posedge clk);
            uart_send(val[7:0]);
            uart_send(val[15:8]);
        end
        8'h02: begin
            uart_recv(b0); uart_recv(b1);
            $display("[%t]  LOADED  %0d words", $time, {b1, b0});
        end
        8'h03: begin
            $display("[%t]  HALT frame", $time);
            host_halt = 1;
        end
        default: $display("[%t]  BAD FRAME header 0x%02X", $time, hdr);
    endcase
end

initial halted = 0;
always @(posedge clk) begin
    if (rd && !halted) begin
        halted <= 1;
        $display("[%t]  HALT -- rd asserted", $time);
    end
end

initial begin
    $timeformat(-9, 0, " ns", 10);
    $dumpfile("es.vcd");
    $dumpvars(0, tb);

    rxd = 1;
    rst = 1;
    halted = 0;

    // the program is the one in memory.sv: copy it, then wipe the RAM so it has to arrive over the UART
    #1;
    img_n = DEPTH;
    while (img_n > 0 && dut.ram.mem[img_n-1] == 0) img_n--;
    for (int i = 0; i < img_n; i++) img[i] = dut.ram.mem[i];
    for (int i = 0; i < DEPTH;  i++) dut.ram.mem[i] = '0;

    repeat (4) @(posedge clk);
    @(negedge clk);
    rst = 0;
    $display("[%t]  Reset released -- sending %0d words", $time, img_n);

    for (int i = 0; i < img_n; i++) begin
        uart_send(img[i][7:0]);
        uart_send(img[i][15:8]);
    end

    fork
        wait (!mcu_rst);
        begin
            #(LOAD_TIMEOUT);
            $display("[%t]  WATCHDOG: loader did not release the CPU -- aborting", $time);
            $finish;
        end
    join_any
    disable fork;

    begin : verify
        int bad;
        bad = 0;
        for (int i = 0; i < img_n; i++) if (dut.ram.mem[i] !== img[i]) bad++;
        $display("[%t]  %s -- %0d of %0d words differ, MCU running", $time, bad ? "LOAD FAIL" : "LOAD OK", bad, img_n);
    end

    fork
        begin : wait_halt
            @(posedge host_halt);
            #(CLK_HALF * 4);
            dump_mem(0, 18);
            $finish;
        end
        begin : watchdog
            #(TIMEOUT);
            $display("[%t]  WATCHDOG: no HALT -- aborting", $time);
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
