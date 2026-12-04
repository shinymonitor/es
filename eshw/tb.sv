`timescale 1ns/1ps

// testbench: mcu (CPU + RAM) running an esasm program, for checking the CPU and counting cycles
//
//   vvp sim +prog=../esasm/examples/hello.es [+max=100000000]
//
// The program is read from the .es file (WIDTH / 8 bytes per word, low byte first) straight into the RAM.
// Devices, a subset of esvm's (../esvm/IO.md): 0 query, 1 console (output only, input reads -1), 2 debug number,
// 8 and 9 random numbers (xorshift32, same sequence as esvm). Every other in returns 0.
// At the halt it prints the clock cycles and the ES instructions executed, from reset release to halt.

module tb;

parameter int WIDTH = 32;
parameter int DEPTH = 65536;

logic                    clk = 0, rst = 1, rd;
logic [WIDTH-1:0]        io_addr;
logic signed [WIDTH-1:0] io_dout, io_din;
logic                    io_clk, io_rw, io_enable;

mcu #(.WIDTH(WIDTH), .DEPTH(DEPTH)) dut (
    .clk       (clk),
    .rst       (rst),
    .rd        (rd),
    .io_addr   (io_addr),
    .io_dout   (io_dout),
    .io_din    (io_din),
    .io_clk    (io_clk),
    .io_rw     (io_rw),
    .io_enable (io_enable),
    .load_we   (1'b0),
    .load_addr ('0),
    .load_data ('0)
);

always #5 clk = ~clk;

// --- devices ---

logic [WIDTH-1:0] query     = 0;
logic [31:0]      rng_state = 1;
logic [WIDTH-1:0] rng_mod   = 0;

function automatic logic [31:0] xorshift32(input logic [31:0] x);
    x = x ^ (x << 13);
    x = x ^ (x >> 17);
    x = x ^ (x << 5);
    return x;
endfunction

logic [31:0] rng_next;
assign rng_next = xorshift32(rng_state);

// the CPU takes io_din at the rising edge that ends the IN cycle
always_comb begin
    io_din = '0;
    if (io_enable && !io_rw) case (io_addr)
        0: case (query)
            0: io_din = 1;                              // version
            1: io_din = 1;                              // console
            2: io_din = 2;                              // debug number
            8: io_din = 5;                              // random numbers
            default: ;
        endcase
        1: io_din = '1;                                 // console: no input, -1
        9: io_din = WIDTH'(rng_mod == 0 ? rng_next : rng_next % rng_mod);
        default: ;
    endcase
end

always @(posedge clk) if (io_enable) begin
    if (io_rw) case (io_addr)
        0:  query     <= io_dout;
        1:  $write("%c", io_dout[7:0]);
        2:  $display("%0d", io_dout);
        8:  rng_state <= (WIDTH'(unsigned'(io_dout)) == 0) ? 32'd1 : 32'(unsigned'(io_dout));
        9:  rng_mod   <= io_dout;
        default: ;
    endcase
    else if (io_addr == 9) rng_state <= rng_next;
end

// --- load, run, count ---

longint cycles = 0, instructions = 0, max_cycles = 1_000_000_000;

initial begin
    string path;
    int fd, c, n;
    logic [WIDTH-1:0] w;

    if (!$value$plusargs("prog=%s", path)) begin
        $display("usage: vvp sim +prog=<program.es> [+max=<cycles>]");
        $finish(0);
    end
    void'($value$plusargs("max=%d", max_cycles));

    for (int i = 0; i < DEPTH; i++) dut.ram.mem[i] = '0;
    fd = $fopen(path, "rb");
    if (fd == 0) begin
        $display("cannot open %s", path);
        $finish(0);
    end
    n = 0;
    forever begin
        w = '0;
        for (int b = 0; b < WIDTH / 8; b++) begin
            c = $fgetc(fd);
            if (c < 0) break;
            w[b*8 +: 8] = c[7:0];
        end
        if (c < 0) break;
        if (n == DEPTH) begin
            $display("%s does not fit the RAM (%0d words)", path, DEPTH);
            $finish(0);
        end
        dut.ram.mem[n] = w;
        n++;
    end
    $fclose(fd);

    repeat (2) @(posedge clk);
    @(negedge clk) rst = 0;
end

always @(posedge clk) if (!rst) begin
    if (rd) begin
        $display("\n[%0d-bit: %0d cycles, %0d instructions, %.2f cycles per instruction]",
                 WIDTH, cycles, instructions, instructions ? real'(cycles) / real'(instructions) : 0.0);
        $finish(0);
    end
    cycles++;
    if (dut.cpu.state == dut.cpu.FETCH_A) instructions++;
    if (cycles == max_cycles) begin
        $display("\n[no halt after %0d cycles]", cycles);
        $finish(0);
    end
end

endmodule
