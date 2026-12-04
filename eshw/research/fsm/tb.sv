`timescale 1ns/1ps

// ecg_fsm testbench: samples from a file into the RAM, prints every output word, then the cycles.
//
//   vvp -n sim +samples=../ecg/samples.txt
//
// The RAM reads combinationally and writes on the clock, like ES's testbench RAM (no wait states).

module tb;

localparam AW = 14;

logic clk = 0, rst = 1;
always #5 clk = ~clk;

logic [AW-1:0] nsamples = 0, mem_addr;
logic          mem_we, out_valid, done;
logic [31:0]   mem_wdata, mem_rdata, out_data;

ecg_fsm #(.AW(AW)) dut (
    .clk(clk), .rst(rst), .nsamples(nsamples),
    .mem_addr(mem_addr), .mem_we(mem_we), .mem_wdata(mem_wdata), .mem_rdata(mem_rdata),
    .out_valid(out_valid), .out_data(out_data), .done(done)
);

logic [31:0] mem [0:(1<<AW)-1];
assign mem_rdata = mem[mem_addr];

longint cycles = 0;

always @(posedge clk) if (!rst) begin
    cycles <= cycles + 1;
    if (mem_we) mem[mem_addr] <= mem_wdata;
    if (out_valid) $display("%0d", $signed(out_data));
    if (done) begin
        $display("\n[ecg_fsm: %0d cycles]", cycles);
        $finish(0);
    end
end

initial begin
    string path;
    int f, x;
    for (int i = 0; i < (1 << AW); i++) mem[i] = 0;
    if (!$value$plusargs("samples=%s", path)) begin $display("usage: vvp -n sim +samples=samples.txt"); $finish(1); end
    f = $fopen(path, "r");
    if (f == 0) begin $display("cannot open %s", path); $finish(1); end
    while ($fscanf(f, "%d", x) == 1) begin
        if (nsamples == 16'h3F00) begin $display("too many samples"); $finish(1); end
        mem[nsamples] = x;
        nsamples++;
    end
    $fclose(f);
    repeat (4) @(posedge clk);
    rst <= 0;
end

endmodule
