`timescale 1ns/1ps

// AC701 top: mcu + io (loader and I/O bridge), the host is on the board's USB-UART
//
// Send the program (esasm output) to the UART: the CPU starts when the stream stops. From then on every
// I/O access of the program goes over the same UART, the host decides what each port does (eshost.py).
// A break on the UART, or CPU_RESET, starts loading again.
//
//   LED0 loading (CPU held in reset)    LED1 running    LED2 halted    LED3 clock locked

module ac701_top #(
    parameter int BAUD    = 115_200,
    parameter int IDLE_MS = 100          // silence that ends the upload
)(
    input  logic       sysclk_p,         // 200 MHz LVDS
    input  logic       sysclk_n,
    input  logic       cpu_reset,        // push button, active high
    input  logic       uart_rxd,         // CP2103 -> FPGA   (USB_UART_TX in UG952)
    output logic       uart_txd,         // FPGA -> CP2103   (USB_UART_RX in UG952)
    output logic [3:0] led
);

localparam int CLK_HZ = 50_000_000;

// --- clock: 200 MHz -> 50 MHz ---

logic clk200, clk_mmcm, clk, mcu_clk, clkfb_out, clkfb_in, locked;
logic mcu_ce;

IBUFDS ibufds (.I(sysclk_p), .IB(sysclk_n), .O(clk200));

MMCME2_BASE #(
    .CLKIN1_PERIOD    (5.0),
    .DIVCLK_DIVIDE    (1),
    .CLKFBOUT_MULT_F  (5.0),             // VCO = 200 * 5 = 1000 MHz
    .CLKOUT0_DIVIDE_F (20.0)             // 1000 / 20 = 50 MHz
) mmcm (
    .CLKIN1   (clk200),
    .CLKFBIN  (clkfb_in),
    .CLKFBOUT (clkfb_out),
    .CLKOUT0  (clk_mmcm),
    .LOCKED   (locked),
    .PWRDWN   (1'b0),
    .RST      (1'b0)
);

BUFG   bufg_fb  (.I(clkfb_out), .O(clkfb_in));
BUFG   bufg_clk (.I(clk_mmcm),  .O(clk));                       // free running: UART, loader
BUFGCE bufg_mcu (.I(clk_mmcm),  .CE(mcu_ce), .O(mcu_clk));      // the mcu, stopped while an I/O access waits for the host

// --- reset: held until the clock is locked and the button is released ---

logic [2:0] rst_q = 3'b111;
always_ff @(posedge clk) rst_q <= {rst_q[1:0], cpu_reset | ~locked};

// --- io + mcu ---

logic                    mcu_rst, halted;
localparam int WIDTH = 32;              // word size: assemble with the default esasm (32 bit)
localparam int DEPTH = 65536;           // RAM words: 64K x 32 = 64 RAMB36

logic [WIDTH-1:0]        io_addr, load_addr;
logic signed [WIDTH-1:0] io_dout, io_din, load_data;
logic                    io_rw, io_enable, load_we;

io #(
    .WIDTH        (WIDTH),
    .CLKS_PER_BIT ((CLK_HZ + BAUD / 2) / BAUD),
    .IDLE_CYCLES  (CLK_HZ / 1000 * IDLE_MS)
) io (
    .clk       (clk),
    .rst       (rst_q[2]),
    .rxd       (uart_rxd),
    .txd       (uart_txd),
    .mcu_rst   (mcu_rst),
    .mcu_ce    (mcu_ce),
    .mcu_rd    (halted),
    .io_addr   (io_addr),
    .io_dout   (io_dout),
    .io_din    (io_din),
    .io_rw     (io_rw),
    .io_enable (io_enable),
    .load_we   (load_we),
    .load_addr (load_addr),
    .load_data (load_data)
);

mcu #(.WIDTH(WIDTH), .DEPTH(DEPTH)) mcu (
    .clk       (mcu_clk),
    .rst       (mcu_rst),
    .rd        (halted),
    .io_addr   (io_addr),
    .io_dout   (io_dout),
    .io_din    (io_din),
    .io_clk    (),
    .io_rw     (io_rw),
    .io_enable (io_enable),
    .load_we   (load_we),
    .load_addr (load_addr),
    .load_data (load_data)
);

assign led = {locked, halted, ~mcu_rst & ~halted, mcu_rst};

endmodule
