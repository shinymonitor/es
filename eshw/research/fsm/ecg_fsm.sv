`timescale 1ns/1ps

// ecg_fsm.sv  the ECG benchmark (../ecg) as a fixed-function FSM.
//
// Built for the smallest gate count, under the same rules as ES: RAM outside the module, one RAM access per
// cycle, the algorithm's variables and ring buffers in the RAM. The datapath is one 32-bit adder/subtractor,
// an accumulator, a 12-bit multiplier shift register, a loop counter, the ring indexes and a 16-bit CRC shift
// register. Multiplication, shifts and division are loops over the adder, like on ES and on RV32I without M.
//
// RAM map (words, AW = 14):
//   0x0000 ..         the samples (nsamples of them)
//   0x3F00 .. 0x3F1F  variables          0x3F60 .. 0x3F7D  integration window (30)
//   0x3F20 .. 0x3F2D  x[n-6], x[n-12]    0x3F80 .. 0x3F8F  last 8 intervals, sorted copy
//   0x3F30 .. 0x3F4F  lp[n-16], lp[n-32] 0x3F90 .. 0x3F93  packet: beat, interval, rate, irregular
// The RAM must be zero except for the samples. Each output word is out_data while out_valid = 1;
// done = 1 after the last one.

module ecg_fsm #(
    parameter int AW = 14
)(
    input  logic          clk,
    input  logic          rst,
    input  logic [AW-1:0] nsamples,
    output logic [AW-1:0] mem_addr,
    output logic          mem_we,
    output logic [31:0]   mem_wdata,
    input  logic [31:0]   mem_rdata,
    output logic          out_valid,
    output logic [31:0]   out_data,
    output logic          done
);

// ---------------------------------------------------------------- RAM map

localparam [4:0] V_X = 0, V_XD6 = 1, V_XD12 = 2, V_LP = 3, V_LP1 = 4, V_LP2 = 5, V_LD16 = 6, V_LD32 = 7,
                 V_HPSUM = 8, V_HP = 9, V_HP1 = 10, V_HP2 = 11, V_HP3 = 12, V_HP4 = 13, V_D = 14, V_A = 15,
                 V_SQ = 16, V_OLD = 17, V_MWI = 18, V_M1 = 19, V_M2 = 20, V_O2 = 21, V_LMAX = 22, V_SPKI = 23,
                 V_NPKI = 24, V_THR = 25, V_LAST = 26, V_MED = 27, V_REM = 28, V_KEY = 29, V_T = 30, V_BEATS = 31;
localparam [1:0] P_BT = 0, P_RR = 1, P_HR = 2, P_IRR = 3;

function automatic [13:0] V(input [4:0] s);  V = {9'h1F8, s};  endfunction     // 0x3F00 + s
function automatic [13:0] P(input [1:0] s);  P = {12'hFE4, s}; endfunction     // 0x3F90 + s

// ---------------------------------------------------------------- state

typedef enum logic [7:0] {
    SMP0, SMP1,
    LP0, LP1, LP2, LP3, LP4, LP5, LP6, LP7, LP8, LP9, LP10, LP11, LP12, LP13, LP14, LP15, LP16, LP17, LP18, LP19,
    HP0, HP1, HP2, HP3, HP4, HP5, HP6, HP7, HP8, HP9, HP10, HP11, HP12, HP13, HP14, HP15,
    DV0, DV1, DV2, DV3, DV4, DV5, DV6, DV7, DV8, DV9, DV10, DV11, DV12, DV13,
    MG0, MG1, MG2, MG3, MG4, MG5, MG6, MG7, MG8, MG9,
    MW0, MW1, MW2, MW3, MW4, MW5, MW6, MW7, MW8,
    DT0, DT1, DT2, DT3, DT4, DT5, DT6, DT7, DT8, DT9, DT10, DT11, DT12, DT13, DT14, DT15, DT16, DT17, DT18, DT19, DT20,
    SG0, SG1, SG2, SG3, SG4, SG5, SG6, SG7,
    NO0, NO1, NO2, NO3, NO4, NO5,
    LR0, LR1, LR2, LR3, LR4, LR5, LR6, LR7, LR8, LR9, LR10,
    BT0, BTF, BT1, BT2, BT3, BT4, BT5, BT6, BT7, BT8, BT9,
    SO0, SO1, SI0, SI1, SI2, SI3, SI4, SP0, SP1,
    MD0, MD1, MD2, MD3, MD4, MD5, MD6, MD7, DIV0, DIV1, DIV2, DIV3, DIV4, DIV5,
    IR0, IR1, IR2, IR3, IR4, IR5, IR6, IR7, IR8, IR9, IR10,
    PK0, PK1, PK2, PK3, PO0, PO1, PO2, PO3, PO4, PO5, PO6, PO7,
    NXT, FIN0, FIN1, FIN2
} state_t;

logic [7:0]    state, next;    // state_t values (plain vectors: iverilog needs casts on enum ternaries)
logic [31:0]   acc;            // accumulator
logic [11:0]   t;              // multiplier bits
logic [3:0]    cnt;            // loop counter
logic [AW-1:0] n;              // sample index
logic [2:0]    i6, rrn;        // ring indexes
logic [3:0]    i16, rrc, si, sj;
logic [4:0]    i30;
logic          have;           // a beat has been seen
logic [15:0]   crc;

// ---------------------------------------------------------------- datapath

typedef enum logic [1:0] { AI_ACC, AI_ACC2, AI_ZERO, AI_N } ain_t;      // adder input a
typedef enum logic [1:0] { BI_RD, BI_K, BI_ACC, BI_CRD } bin_t;         // adder input b
typedef enum logic [2:0] { A_HOLD, A_SUM, A_RD, A_SHR, A_CRC } asel_t;  // new accumulator

ain_t  ain;
bin_t  bin;
asel_t asel;
logic  sub, only_neg;           // only_neg: change acc only if it is negative
logic [13:0] k;                 // constant

logic [31:0] a_in, b_in, sum;
always_comb begin
    case (ain)
        AI_ACC:  a_in = acc;
        AI_ACC2: a_in = {acc[30:0], 1'b0};
        AI_ZERO: a_in = '0;
        default: a_in = {{(32-AW){1'b0}}, n};
    endcase
    case (bin)
        BI_RD:   b_in = mem_rdata;
        BI_K:    b_in = {18'b0, k};
        BI_ACC:  b_in = acc;
        default: b_in = t[11] ? mem_rdata : '0;
    endcase
    sum = a_in + (sub ? ~b_in : b_in) + {31'b0, sub};
end

wire neg  = acc[31];
wire le   = neg || acc == 0;
wire last = cnt == 0;
wire crc_fb = crc[15] ^ acc[{~cnt[3], cnt[2:0]}];      // bits 7..0 then 15..8 as cnt counts 15 down to 0

assign mem_wdata = acc;
assign out_data  = acc;

// ---------------------------------------------------------------- control

logic cnt_dec, t_load, t_shl, n_inc, i6_inc, i16_inc, i30_inc, rr_inc, si_clr, si_inc, sj_load, sj_dec;
logic have_set, crc_init, crc_step;
logic [3:0] cnt_load;
logic cnt_set;

`define LD(A)   begin mem_addr = A; asel = A_RD; end
`define ST(A)   begin mem_addr = A; mem_we = 1; end
`define ADD(A)  begin mem_addr = A; asel = A_SUM; end
`define SUB(A)  begin mem_addr = A; asel = A_SUM; sub = 1; end
`define DBL     begin ain = AI_ACC2; bin = BI_K; asel = A_SUM; end
`define ADDK(K) begin bin = BI_K; k = K; asel = A_SUM; end
`define SUBK(K) begin bin = BI_K; k = K; asel = A_SUM; sub = 1; end
`define LDK(K)  begin ain = AI_ZERO; bin = BI_K; k = K; asel = A_SUM; end
`define NEG     begin ain = AI_ZERO; bin = BI_ACC; asel = A_SUM; sub = 1; end
`define CNT(C)  begin cnt_set = 1; cnt_load = C; end
`define LOOP(S) begin cnt_dec = 1; if (last) next = S; end

always_comb begin
    next = state;
    mem_addr = V(V_X); mem_we = 0;
    ain = AI_ACC; bin = BI_RD; sub = 0; asel = A_HOLD; only_neg = 0; k = '0;
    {cnt_dec, t_load, t_shl, n_inc, i6_inc, i16_inc, i30_inc, rr_inc, si_clr, si_inc, sj_load, sj_dec} = '0;
    {have_set, crc_init, crc_step, cnt_set, out_valid, done} = '0;
    cnt_load = '0;

    case (state)
        // x = samples[n]
        SMP0: begin `LD(n) next = n == nsamples ? FIN0 : SMP1; end
        SMP1: begin `ST(V(V_X)) next = LP0; end

        // 1. low-pass: lp = 2 lp1 - lp2 + x - 2 x[n-6] + x[n-12]
        LP0:  begin `LD({11'h7E4, i6}) next = LP1; end
        LP1:  begin `ST(V(V_XD6)) next = LP2; end
        LP2:  begin `LD({11'h7E5, i6}) next = LP3; end
        LP3:  begin `ST(V(V_XD12)) next = LP4; end
        LP4:  begin `LD(V(V_XD6)) next = LP5; end
        LP5:  begin `ST({11'h7E5, i6}) next = LP6; end
        LP6:  begin `LD(V(V_X)) next = LP7; end
        LP7:  begin `ST({11'h7E4, i6}) i6_inc = 1; next = LP8; end
        LP8:  begin `LD(V(V_LP1)) next = LP9; end
        LP9:  begin `DBL next = LP10; end
        LP10: begin `SUB(V(V_LP2)) next = LP11; end
        LP11: begin `ADD(V(V_X)) next = LP12; end
        LP12: begin `SUB(V(V_XD6)) next = LP13; end
        LP13: begin `SUB(V(V_XD6)) next = LP14; end
        LP14: begin `ADD(V(V_XD12)) next = LP15; end
        LP15: begin `ST(V(V_LP)) next = LP16; end
        LP16: begin `LD(V(V_LP1)) next = LP17; end
        LP17: begin `ST(V(V_LP2)) next = LP18; end
        LP18: begin `LD(V(V_LP)) next = LP19; end
        LP19: begin `ST(V(V_LP1)) next = HP0; end

        // 2. high-pass: hpsum += lp - lp[n-32]; hp = 32 lp[n-16] - hpsum
        HP0:  begin `LD({10'h3F3, i16}) next = HP1; end
        HP1:  begin `ST(V(V_LD16)) next = HP2; end
        HP2:  begin `LD({10'h3F4, i16}) next = HP3; end
        HP3:  begin `ST(V(V_LD32)) next = HP4; end
        HP4:  begin `LD(V(V_LD16)) next = HP5; end
        HP5:  begin `ST({10'h3F4, i16}) next = HP6; end
        HP6:  begin `LD(V(V_LP)) next = HP7; end
        HP7:  begin `ST({10'h3F3, i16}) i16_inc = 1; next = HP8; end
        HP8:  begin `LD(V(V_HPSUM)) next = HP9; end
        HP9:  begin `ADD(V(V_LP)) next = HP10; end
        HP10: begin `SUB(V(V_LD32)) next = HP11; end
        HP11: begin `ST(V(V_HPSUM)) next = HP12; end
        HP12: begin `LD(V(V_LD16)) `CNT(4) next = HP13; end
        HP13: begin `DBL `LOOP(HP14) end
        HP14: begin `SUB(V(V_HPSUM)) next = HP15; end
        HP15: begin `ST(V(V_HP)) next = DV0; end

        // 3. derivative: d = 2 hp + hp1 - hp3 - 2 hp4, then shift the history
        DV0:  begin `DBL next = DV1; end
        DV1:  begin `ADD(V(V_HP1)) next = DV2; end
        DV2:  begin `SUB(V(V_HP3)) next = DV3; end
        DV3:  begin `SUB(V(V_HP4)) next = DV4; end
        DV4:  begin `SUB(V(V_HP4)) next = DV5; end
        DV5:  begin `ST(V(V_D)) next = DV6; end
        DV6:  begin `LD(V(V_HP3)) next = DV7; end
        DV7:  begin `ST(V(V_HP4)) next = DV8; end
        DV8:  begin `LD(V(V_HP2)) next = DV9; end
        DV9:  begin `ST(V(V_HP3)) next = DV10; end
        DV10: begin `LD(V(V_HP1)) next = DV11; end
        DV11: begin `ST(V(V_HP2)) next = DV12; end
        DV12: begin `LD(V(V_HP)) next = DV13; end
        DV13: begin `ST(V(V_HP1)) next = MG0; end

        // 4. a = min(|d| >> 10, 4095), 5. sq = a * a (shift and add over the 12 bits of a)
        MG0:  begin `LD(V(V_D)) `CNT(9) next = MG1; end
        MG1:  begin `NEG only_neg = 1; next = MG2; end
        MG2:  begin asel = A_SHR; `LOOP(MG3) end
        MG3:  begin `ST(V(V_A)) next = MG4; end
        MG4:  begin `SUBK(14'd4095) next = MG5; end
        MG5:  begin `LD(V(V_A)) next = le ? MG8 : MG6; end
        MG6:  begin `LDK(14'd4095) next = MG7; end
        MG7:  begin `ST(V(V_A)) next = MG8; end
        MG8:  begin t_load = 1; `LDK(14'd0) `CNT(11) next = MG9; end
        MG9:  begin mem_addr = V(V_A); ain = AI_ACC2; bin = BI_CRD; asel = A_SUM; t_shl = 1; `LOOP(MW0) end

        // 6. integration over 30 samples
        MW0:  begin `ST(V(V_SQ)) next = MW1; end
        MW1:  begin `LD({9'h1FB, i30}) next = MW2; end
        MW2:  begin `ST(V(V_OLD)) next = MW3; end
        MW3:  begin `LD(V(V_SQ)) next = MW4; end
        MW4:  begin `ST({9'h1FB, i30}) i30_inc = 1; next = MW5; end
        MW5:  begin `LD(V(V_MWI)) next = MW6; end
        MW6:  begin `ADD(V(V_SQ)) next = MW7; end
        MW7:  begin `SUB(V(V_OLD)) next = MW8; end
        MW8:  begin `ST(V(V_MWI)) next = DT0; end

        // 7. detection: o2 = m2, m2 = m1, m1 = mwi; the candidate peak is m2 (sample n - 1)
        DT0:  begin `LD(V(V_M2)) next = DT1; end
        DT1:  begin `ST(V(V_O2)) next = DT2; end
        DT2:  begin `LD(V(V_M1)) next = DT3; end
        DT3:  begin `ST(V(V_M2)) next = DT4; end
        DT4:  begin `LD(V(V_MWI)) next = DT5; end
        DT5:  begin `ST(V(V_M1)) next = n < 100 ? NXT : n < 500 ? LR0 : DT6; end
        DT6:  begin `LD(V(V_M2)) next = DT7; end
        DT7:  begin `SUB(V(V_O2)) next = DT8; end
        DT8:  begin `LD(V(V_MWI)) next = le ? NXT : DT9; end             // m2 <= o2: no peak
        DT9:  begin `SUB(V(V_M2)) next = DT10; end
        DT10: begin `LD(V(V_SPKI)) next = le ? DT11 : NXT; end           // mwi > m2: no peak
        DT11: begin `SUB(V(V_NPKI)) `CNT(1) next = DT12; end              // thr = npki + (spki - npki) / 4
        DT12: begin `ADDK(14'd3) only_neg = 1; next = DT13; end
        DT13: begin asel = A_SHR; `LOOP(DT14) end
        DT14: begin `ADD(V(V_NPKI)) next = DT15; end
        DT15: begin `ST(V(V_THR)) next = DT16; end
        DT16: begin `LD(V(V_M2)) next = DT17; end
        DT17: begin `SUB(V(V_THR)) next = DT18; end
        DT18: begin ain = AI_N; mem_addr = V(V_LAST); asel = A_SUM; sub = 1;      // acc = n - last
                    next = le ? NO0 : !have ? SG0 : DT19; end
        DT19: begin `SUBK(14'd41) next = DT20; end
        DT20: begin `LD(V(V_M2)) next = le ? NO1 : SG1; end              // (n - 1) - last <= 40: noise
        SG0:  begin `LD(V(V_M2)) next = SG1; end                         // spki += (m2 - spki) / 8
        SG1:  begin `SUB(V(V_SPKI)) `CNT(2) next = SG2; end
        SG2:  begin `ADDK(14'd7) only_neg = 1; next = SG3; end
        SG3:  begin asel = A_SHR; `LOOP(SG4) end
        SG4:  begin `ADD(V(V_SPKI)) next = SG5; end
        SG5:  begin `ST(V(V_SPKI)) next = SG6; end
        SG6:  begin ain = AI_N; bin = BI_K; k = 14'd1; asel = A_SUM; sub = 1; next = SG7; end
        SG7:  begin `ST(P(P_BT)) next = BT0; end
        NO0:  begin `LD(V(V_M2)) next = NO1; end                         // npki += (m2 - npki) / 8
        NO1:  begin `SUB(V(V_NPKI)) `CNT(2) next = NO2; end
        NO2:  begin `ADDK(14'd7) only_neg = 1; next = NO3; end
        NO3:  begin asel = A_SHR; `LOOP(NO4) end
        NO4:  begin `ADD(V(V_NPKI)) next = NO5; end
        NO5:  begin `ST(V(V_NPKI)) next = NXT; end

        // learning: lmax = max(mwi); at n = 499: spki = lmax / 2, npki = lmax / 8
        LR0:  begin `LD(V(V_MWI)) next = LR1; end
        LR1:  begin `SUB(V(V_LMAX)) next = LR2; end
        LR2:  begin `LD(V(V_MWI)) next = le ? LR4 : LR3; end
        LR3:  begin `ST(V(V_LMAX)) next = LR4; end
        LR4:  begin next = n == 499 ? LR5 : NXT; end
        LR5:  begin `LD(V(V_LMAX)) next = LR6; end
        LR6:  begin asel = A_SHR; next = LR7; end
        LR7:  begin `ST(V(V_SPKI)) next = LR8; end
        LR8:  begin `LD(V(V_LMAX)) `CNT(2) next = LR9; end
        LR9:  begin asel = A_SHR; `LOOP(LR10) end
        LR10: begin `ST(V(V_NPKI)) next = NXT; end

        // 8. a beat at P_BT
        BT0:  begin `LD(P(P_BT)) next = have ? BT1 : BTF; end
        BTF:  begin `ST(V(V_LAST)) have_set = 1; next = NXT; end         // the first beat: reference only
        BT1:  begin `SUB(V(V_LAST)) next = BT2; end
        BT2:  begin `ST(P(P_RR)) next = BT3; end
        BT3:  begin `LD(P(P_BT)) next = BT4; end
        BT4:  begin `ST(V(V_LAST)) next = BT5; end
        BT5:  begin `LD(P(P_RR)) next = BT6; end
        BT6:  begin `ST({11'h7F0, rrn}) rr_inc = 1; next = BT7; end
        BT7:  begin `LDK(14'd0) next = BT8; end
        BT8:  begin `ST(P(P_HR)) next = BT9; end
        BT9:  begin `ST(P(P_IRR)) si_clr = 1; next = rrc == 8 ? SO0 : PK0; end

        // insertion sort of the 8 intervals into the sorted copy
        SO0:  begin `LD({11'h7F0, si[2:0]}) sj_load = 1; next = SO1; end
        SO1:  begin `ST(V(V_KEY)) next = SI0; end
        SI0:  begin next = sj[3] ? SP0 : SI1; end
        SI1:  begin `LD({11'h7F1, sj[2:0]}) next = SI2; end
        SI2:  begin `SUB(V(V_KEY)) next = SI3; end
        SI3:  begin `LD({11'h7F1, sj[2:0]}) next = le ? SP0 : SI4; end
        SI4:  begin `ST({11'h7F1, sj[2:0] + 3'd1}) sj_dec = 1; next = SI0; end
        SP0:  begin `LD(V(V_KEY)) next = SP1; end
        SP1:  begin `ST({11'h7F1, sj[2:0] + 3'd1}) si_inc = 1; next = si == 7 ? MD0 : SO0; end

        // median, rate = 12000 / median by repeated subtraction, irregular
        MD0:  begin `LD({11'h7F1, 3'd3}) next = MD1; end
        MD1:  begin `ADD({11'h7F1, 3'd4}) next = MD2; end
        MD2:  begin asel = A_SHR; next = MD3; end
        MD3:  begin `ST(V(V_MED)) next = MD4; end
        MD4:  begin `LDK(14'd12000) next = MD5; end
        MD5:  begin `ST(V(V_REM)) next = MD6; end
        MD6:  begin `LDK(14'd0) next = MD7; end
        MD7:  begin `ST(P(P_HR)) next = DIV0; end
        DIV0: begin `LD(V(V_REM)) next = DIV1; end
        DIV1: begin `SUB(V(V_MED)) next = DIV2; end
        DIV2: begin mem_addr = V(V_REM); mem_we = !neg; next = neg ? IR0 : DIV3; end
        DIV3: begin `LD(P(P_HR)) next = DIV4; end
        DIV4: begin `ADDK(14'd1) next = DIV5; end
        DIV5: begin `ST(P(P_HR)) next = DIV0; end
        IR0:  begin `LD(P(P_RR)) next = IR1; end                         // irregular = |rr - med| > med / 4
        IR1:  begin `SUB(V(V_MED)) next = IR2; end
        IR2:  begin `NEG only_neg = 1; next = IR3; end
        IR3:  begin `ST(V(V_T)) next = IR4; end
        IR4:  begin `LD(V(V_MED)) `CNT(1) next = IR5; end
        IR5:  begin asel = A_SHR; `LOOP(IR6) end
        IR6:  begin `ST(V(V_REM)) next = IR7; end
        IR7:  begin `LD(V(V_T)) next = IR8; end
        IR8:  begin `SUB(V(V_REM)) next = IR9; end
        IR9:  begin `LDK(14'd1) next = le ? PK0 : IR10; end
        IR10: begin `ST(P(P_IRR)) next = PK0; end

        // 9. CRC over the four packet words, then send them and the CRC
        PK0:  begin si_clr = 1; crc_init = 1; next = PK1; end
        PK1:  begin `LD(P(si[1:0])) `CNT(15) next = PK2; end
        PK2:  begin crc_step = 1; `LOOP(PK3) end
        PK3:  begin si_inc = 1; next = si == 3 ? PO0 : PK1; end
        PO0:  begin si_clr = 1; next = PO1; end
        PO1:  begin `LD(P(si[1:0])) next = PO2; end
        PO2:  begin out_valid = 1; si_inc = 1; next = si == 3 ? PO3 : PO1; end
        PO3:  begin asel = A_CRC; next = PO4; end
        PO4:  begin out_valid = 1; next = PO5; end
        PO5:  begin `LD(V(V_BEATS)) next = PO6; end
        PO6:  begin `ADDK(14'd1) next = PO7; end
        PO7:  begin `ST(V(V_BEATS)) next = NXT; end

        NXT:  begin n_inc = 1; next = SMP0; end
        FIN0: begin `LD(V(V_BEATS)) next = FIN1; end
        FIN1: begin out_valid = 1; next = FIN2; end
        FIN2: begin done = 1; end
        default: next = SMP0;
    endcase
end

`undef LD
`undef ST
`undef ADD
`undef SUB
`undef DBL
`undef ADDK
`undef SUBK
`undef LDK
`undef NEG
`undef CNT
`undef LOOP

always_ff @(posedge clk) begin
    if (rst) begin
        state <= SMP0;
        acc <= '0; t <= '0; cnt <= '0; n <= '0;
        i6 <= '0; i16 <= '0; i30 <= '0; rrn <= '0; rrc <= '0; si <= '0; sj <= '0;
        have <= 0; crc <= '0;
    end else begin
        state <= next;
        if (!(only_neg && !neg))
            case (asel)
                A_SUM:   acc <= sum;
                A_RD:    acc <= mem_rdata;
                A_SHR:   acc <= {acc[31], acc[31:1]};
                A_CRC:   acc <= {16'b0, crc};
                default: ;
            endcase
        if (t_load) t <= acc[11:0];
        else if (t_shl) t <= {t[10:0], 1'b0};
        if (cnt_set) cnt <= cnt_load;
        else if (cnt_dec) cnt <= cnt - 1;
        if (n_inc) n <= n + 1;
        if (i6_inc) i6 <= i6 == 5 ? 3'd0 : i6 + 1;
        if (i16_inc) i16 <= i16 + 1;
        if (i30_inc) i30 <= i30 == 29 ? 5'd0 : i30 + 1;
        if (rr_inc) begin
            rrn <= rrn + 1;
            if (rrc != 8) rrc <= rrc + 1;
        end
        if (si_clr) si <= '0;
        else if (si_inc) si <= si + 1;
        if (sj_load) sj <= si - 1;
        else if (sj_dec) sj <= sj - 1;
        if (have_set) have <= 1;
        if (crc_init) crc <= 16'hFFFF;
        else if (crc_step) crc <= {crc[14:0], 1'b0} ^ (crc_fb ? 16'h1021 : 16'h0000);
    end
end

endmodule
