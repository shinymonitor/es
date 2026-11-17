`timescale 1ns/1ps

// host link for mcu: boot loader and I/O bridge over one UART (8N1)
//
// LOADING   (power-up, board reset, or a break from the host)
//   The CPU is held in reset and this module writes the RAM through the mcu load pins.
//   host  -> board  the program as raw words, low byte first (the esasm output, as it is)
//                   it ends with a silence of IDLE_CYCLES clocks after at least one word
//   board -> host   02 nl nh        LOADED: nl:nh = number of words written
//
// RUNNING
//   Every I/O access of the CPU goes to the host, which decides what each port does.
//   board -> host   00 pl ph vl vh  OUT:  out(port ph:pl, value vh:vl)
//                   01 pl ph        IN:   in(port ph:pl), the CPU waits for the answer
//                   03              HALT: the CPU halted
//   host  -> board  vl vh           the answer to an IN
//
// The CPU has no wait input, so while an access is pending the mcu clock is stopped: mcu_ce = 0.
// Drive mcu_ce into a clock gate that switches only while the clock is low (BUFGCE on a Xilinx part).
// An OUT stops the CPU only until the frame is in the UART, an IN until the host has answered.
//
// A break on rxd (low for 20 bit times) starts loading again, a normal frame never has more than 9 low bits.

module io #(
    parameter int WIDTH        = 16,         // keep 16: the host protocol is 16 bit words
    parameter int CLKS_PER_BIT = 434,        // clk / baud: 50 MHz / 115200
    parameter int IDLE_CYCLES  = 5_000_000   // 100 ms at 50 MHz
)(
    input  logic             clk,            // free running, not the gated mcu clock
    input  logic             rst,            // board reset
    input  logic             rxd,            // UART from the host, idles high
    output logic             txd,            // UART to the host

    output logic             mcu_rst,        // to mcu.rst
    output logic             mcu_ce,         // clock enable for the mcu clock
    input  logic             mcu_rd,         // from mcu.rd

    input  logic [WIDTH-1:0] io_addr,        // the mcu I/O pins
    input  logic [WIDTH-1:0] io_dout,        // out: the value
    output logic [WIDTH-1:0] io_din,         // in: the answer
    input  logic             io_rw,
    input  logic             io_enable,

    output logic             load_we,        // the mcu load pins, used while mcu_rst = 1
    output logic [WIDTH-1:0] load_addr,
    output logic [WIDTH-1:0] load_data
);

localparam int BREAK_CYCLES = 20 * CLKS_PER_BIT;

// --- UART receiver ---

typedef enum logic [1:0] {RX_IDLE, RX_START, RX_DATA, RX_STOP} rx_state_t;

rx_state_t                          rx_state = RX_IDLE;
logic [1:0]                         rx_sync  = 2'b11;
logic [$clog2(CLKS_PER_BIT)-1:0]    rx_cnt;
logic [2:0]                         rx_bit;
logic [7:0]                         rx_shift;
logic [7:0]                         rx_byte;
logic                               rx_valid = 1'b0;
logic [$clog2(BREAK_CYCLES+1)-1:0]  low_cnt  = '0;
logic                               brk;

assign brk = (low_cnt == BREAK_CYCLES);

always_ff @(posedge clk) begin
    rx_sync  <= {rx_sync[0], rxd};
    rx_valid <= 1'b0;
    if (rx_sync[1])                   low_cnt <= '0;
    else if (low_cnt != BREAK_CYCLES) low_cnt <= low_cnt + 1'b1;
    case (rx_state)
        RX_IDLE: if (!rx_sync[1]) begin
            rx_cnt   <= CLKS_PER_BIT / 2 - 1;      // go to the middle of the start bit
            rx_state <= RX_START;
        end
        RX_START: begin
            if (rx_cnt != 0) rx_cnt <= rx_cnt - 1'b1;
            else if (!rx_sync[1]) begin            // still low, it is a start bit
                rx_cnt   <= CLKS_PER_BIT - 1;
                rx_bit   <= 3'd0;
                rx_state <= RX_DATA;
            end
            else rx_state <= RX_IDLE;              // glitch
        end
        RX_DATA: begin
            if (rx_cnt != 0) rx_cnt <= rx_cnt - 1'b1;
            else begin
                rx_shift <= {rx_sync[1], rx_shift[7:1]};
                rx_cnt   <= CLKS_PER_BIT - 1;
                rx_bit   <= rx_bit + 1'b1;
                if (rx_bit == 3'd7) rx_state <= RX_STOP;
            end
        end
        RX_STOP: begin
            if (rx_cnt != 0) rx_cnt <= rx_cnt - 1'b1;
            else begin
                rx_byte  <= rx_shift;
                rx_valid <= rx_sync[1];            // stop bit must be high
                rx_state <= RX_IDLE;
            end
        end
    endcase
    if (rst || brk) rx_state <= RX_IDLE;           // a break would decode as zero bytes, drop them
end

// --- UART transmitter ---

logic [9:0]                         tx_shift = 10'h3FF;   // stop, data, start; all ones = idle
logic [3:0]                         tx_bits  = '0;        // bits left, 0 = idle
logic [$clog2(CLKS_PER_BIT)-1:0]    tx_cnt;
logic [7:0]                         tx_byte;
logic                               tx_go;                // start tx_byte, only when !tx_busy
wire                                tx_busy = (tx_bits != 0);

assign txd = tx_shift[0];

always_ff @(posedge clk) begin
    if (tx_busy) begin
        if (tx_cnt != 0) tx_cnt <= tx_cnt - 1'b1;
        else begin
            tx_cnt   <= CLKS_PER_BIT - 1;
            tx_shift <= {1'b1, tx_shift[9:1]};
            tx_bits  <= tx_bits - 1'b1;
        end
    end
    else if (tx_go) begin
        tx_shift <= {1'b1, tx_byte, 1'b0};
        tx_bits  <= 4'd10;
        tx_cnt   <= CLKS_PER_BIT - 1;
    end
end

// --- loader and I/O bridge ---

typedef enum logic [2:0] {
    ST_LOAD,    // receiving the program, CPU in reset
    ST_RUN,     // CPU runs, waiting for an I/O access or a halt
    ST_SEND,    // sending a frame to the host
    ST_WAIT,    // IN: waiting for the answer, CPU stopped
    ST_GO       // the CPU takes one clock to finish the access
} st_t;

typedef enum logic [1:0] {K_OUT, K_IN, K_LOADED, K_HALT} kind_t;   // the frame header byte

st_t                        st       = ST_LOAD;
kind_t                      kind;
logic [2:0]                 k;                     // index of the next frame byte
logic [2:0]                 last;                  // index of the last frame byte
logic                       loading  = 1'b1;       // powers up loading
logic                       half;                  // low byte of the next word received
logic                       got;                   // at least one word written
logic                       we;                    // write strobe for the RAM
logic                       got_lo;                // IN: low byte of the answer received
logic                       halt_sent;
logic [WIDTH-1:0]           addr;                  // loader: next word to write, then the word count
logic [WIDTH-1:0]           word;
logic [WIDTH-1:0]           resp;                  // IN: the answer
logic [7:0]                 lo;
logic [$clog2(IDLE_CYCLES)-1:0] idle;

// the frame being sent: header, then up to two words, low byte first. The CPU is stopped while this
// is sent, so io_addr and io_dout hold still and are read straight from the pins.
logic [WIDTH-1:0] w0, w1;
assign w0 = (kind == K_LOADED) ? addr : io_addr;   // word count, or port
assign w1 = io_dout;                                // OUT value

assign last    = (kind == K_OUT) ? 3'd4 : (kind == K_HALT) ? 3'd0 : 3'd2;
assign tx_byte = (k == 3'd0) ? {6'b0, kind} :
                 (k == 3'd1) ? w0[7:0]  :
                 (k == 3'd2) ? w0[15:8] :
                 (k == 3'd3) ? w1[7:0]  : w1[15:8];

assign tx_go = (st == ST_SEND) && !tx_busy;

always_ff @(posedge clk) begin
    we <= 1'b0;
    if (rst || brk) begin
        st        <= ST_LOAD;
        loading   <= 1'b1;
        half      <= 1'b0;
        got       <= 1'b0;
        got_lo    <= 1'b0;
        halt_sent <= 1'b0;
        addr      <= '0;
        idle      <= '0;
    end
    else case (st)
        ST_LOAD: begin
            if (rx_valid) begin
                idle <= '0;
                if (!half) begin
                    lo   <= rx_byte;
                    half <= 1'b1;
                end
                else begin
                    word <= {rx_byte, lo};         // addr and word are stable in the cycle where we = 1
                    we   <= 1'b1;
                    half <= 1'b0;
                end
            end
            else if (got) begin
                if (idle == IDLE_CYCLES - 1) begin
                    kind <= K_LOADED;
                    k    <= 3'd0;
                    st   <= ST_SEND;
                end
                else idle <= idle + 1'b1;
            end
            if (we) begin                          // the RAM took the word at this edge
                addr <= addr + 1'b1;
                got  <= 1'b1;
            end
        end

        ST_RUN: begin
            if (io_enable) begin
                if (io_rw) kind <= K_OUT;
                else       kind <= K_IN;
                k  <= 3'd0;
                st <= ST_SEND;
            end
            else if (mcu_rd && !halt_sent) begin
                kind      <= K_HALT;
                k         <= 3'd0;
                halt_sent <= 1'b1;
                st        <= ST_SEND;
            end
        end

        ST_SEND: if (!tx_busy) begin               // tx_go: this byte starts now
            k <= k + 1'b1;
            if (k == last) begin
                case (kind)
                    K_OUT:    st <= ST_GO;
                    K_IN:     begin st <= ST_WAIT; got_lo <= 1'b0; end
                    K_LOADED: begin st <= ST_RUN;  loading <= 1'b0; end   // release the CPU
                    default:  st <= ST_RUN;
                endcase
            end
        end

        ST_WAIT: if (rx_valid) begin
            if (!got_lo) begin
                lo     <= rx_byte;
                got_lo <= 1'b1;
            end
            else begin
                resp <= {rx_byte, lo};
                st   <= ST_GO;
            end
        end

        ST_GO: st <= ST_RUN;

        default: st <= ST_LOAD;
    endcase
end

// one flop (loading) holds the CPU in reset and hands the RAM to the loader
assign mcu_rst   = loading;

assign load_we   = we;
assign load_addr = addr;
assign load_data = word;
assign io_din    = resp;                   // the answer to an IN, read by the CPU at the edge after ST_GO

// the mcu stops at an I/O access and goes on after ST_GO
assign mcu_ce    = !(io_enable && st != ST_GO);

endmodule
