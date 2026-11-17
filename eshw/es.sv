// Evolved Subleq
// instruction: a b c d      c = a - b ; if (c <= 0) goto d
//   a == SENTINEL : input   mem[c] = in(b)
//   b == SENTINEL : output  out(c, mem[a])
//   d == SENTINEL : halt (only when the branch is taken)

// registers: pc, ptr (address of the next access), acc (accumulator)

module es #(parameter int WIDTH = 16)(
    input logic clk,
    input logic rst,
    output logic [WIDTH-1:0] addr,
    inout wire signed [WIDTH-1:0] data,
    output logic rw,  // 0 = read, 1 = write
    output logic io,  // 0 = RAM, 1 = IO
    output logic rd   // 1 = halted
);

localparam [WIDTH-1:0] SENTINEL = {WIDTH{1'b1}};

typedef enum logic [3:0] {
    FETCH_A   = 4'd0,   // ptr = mem[pc]    (a)                  SENTINEL -> input
    READ_A    = 4'd1,   // acc = mem[ptr]
    FETCH_B   = 4'd2,   // ptr = mem[pc]    (b)                  SENTINEL -> output
    READ_B    = 4'd3,   // acc = acc - mem[ptr]
    FETCH_C   = 4'd4,   // ptr = mem[pc]    (c)
    WRITE     = 4'd5,   // mem[ptr] = acc ; branch if acc <= 0
    FETCH_D   = 4'd6,   // pc  = mem[pc]    (d, branch taken)    SENTINEL -> halt
    IN_PORT   = 4'd7,   // ptr = mem[pc]    (input: b = port)
    IN_READ   = 4'd8,   // acc = io[ptr]
    IN_DST    = 4'd9,   // ptr = mem[pc]    (input: c = destination)
    IN_WRITE  = 4'd10,  // mem[ptr] = acc ; skip d
    OUT_PORT  = 4'd11,  // ptr = mem[pc]    (output: c = port)
    OUT_WRITE = 4'd12,  // io[ptr] = acc ; skip d
    HALT      = 4'd13   // rd = 1, freeze
} state_t;

state_t state;
logic [WIDTH-1:0] pc;
logic signed [WIDTH-1:0] ptr, acc;

assign data = rw ? acc : {WIDTH{1'bz}};
assign rd   = (state == HALT);

// pc advances by one in every fetch state, and in the states that skip d
// (I/O completion, or WRITE when the branch is not taken)

logic pc_inc;
assign pc_inc = (state == FETCH_A)  | (state == FETCH_B)   | (state == FETCH_C)
              | (state == IN_PORT)  | (state == IN_DST)    | (state == IN_WRITE)
              | (state == OUT_PORT) | (state == OUT_WRITE) | (state == WRITE && acc > 0);

always_comb begin
    unique case (state)
        READ_A, READ_B:            begin addr = ptr; rw = 1'b0; io = 1'b0; end
        IN_READ:                   begin addr = ptr; rw = 1'b0; io = 1'b1; end
        WRITE, IN_WRITE:           begin addr = ptr; rw = 1'b1; io = 1'b0; end
        OUT_WRITE:                 begin addr = ptr; rw = 1'b1; io = 1'b1; end
        default:                   begin addr = pc;  rw = 1'b0; io = 1'b0; end // all fetches, HALT
    endcase
end

always_ff @(posedge clk) begin
    ptr <= data;
    pc  <= pc + pc_inc;
    if (rst) begin
        pc    <= '0;
        state <= FETCH_A;
    end
    else begin
        case (state)
            FETCH_A: begin
                if (data == SENTINEL) state <= IN_PORT; // input
                else              state <= READ_A;
            end
            READ_A: begin
                acc   <= data;
                state <= FETCH_B;
            end
            FETCH_B: begin
                if (data == SENTINEL) state <= OUT_PORT; // output
                else              state <= READ_B;
            end
            READ_B: begin
                acc   <= acc - data;
                state <= FETCH_C;
            end
            FETCH_C: begin
                state <= WRITE;
            end
            WRITE: begin
                if (acc <= 0) state <= FETCH_D;
                else          state <= FETCH_A;
            end
            FETCH_D: begin
                pc <= data;
                if (data == SENTINEL) state <= HALT;
                else              state <= FETCH_A;
            end

            IN_PORT: begin
                state <= IN_READ;
            end
            IN_READ: begin
                acc   <= data;
                state <= IN_DST;
            end
            IN_DST: begin
                state <= IN_WRITE;
            end
            IN_WRITE: begin
                state <= FETCH_A;
            end

            OUT_PORT: begin
                state <= OUT_WRITE;
            end
            OUT_WRITE: begin
                state <= FETCH_A;
            end

            default: state <= HALT; // HALT, and any illegal state
        endcase
    end
end

endmodule
