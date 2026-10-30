#ifndef ESASM_H_
#define ESASM_H_

#ifndef ESASM_DEF
#define ESASM_DEF static inline
#endif

#ifdef ESASM_IMPLEMENTATION
#define PICOCH_IMPLEMENTATION
#define ES_IMPLEMENTATION
#define ES_NO_IO
#endif

#include "picoch.h"
#include "../es.h"

typedef enum {
    ESASM_TOKEN__BEGIN_INSTRUCTION = 0,
    ESASM_TOKEN_INSTRUCTION_ZER, ESASM_TOKEN_INSTRUCTION_INC, ESASM_TOKEN_INSTRUCTION_DEC,
    ESASM_TOKEN_INSTRUCTION_NEG, ESASM_TOKEN_INSTRUCTION_ADD, ESASM_TOKEN_INSTRUCTION_SUB, ESASM_TOKEN_INSTRUCTION_MUL, ESASM_TOKEN_INSTRUCTION_DIV, ESASM_TOKEN_INSTRUCTION_MOD,
    ESASM_TOKEN_INSTRUCTION_JMP, ESASM_TOKEN_INSTRUCTION_JLE, ESASM_TOKEN_INSTRUCTION_JLZ, ESASM_TOKEN_INSTRUCTION_JEZ, ESASM_TOKEN_INSTRUCTION_JGE, ESASM_TOKEN_INSTRUCTION_JGZ,
    ESASM_TOKEN_INSTRUCTION_SJP, ESASM_TOKEN_INSTRUCTION_LJP, ESASM_TOKEN_INSTRUCTION_MOV, ESASM_TOKEN_INSTRUCTION_ADR, ESASM_TOKEN_INSTRUCTION_DRD, ESASM_TOKEN_INSTRUCTION_DWT,
    ESASM_TOKEN_INSTRUCTION_ISP, ESASM_TOKEN_INSTRUCTION_OSP, ESASM_TOKEN_INSTRUCTION_IVP, ESASM_TOKEN_INSTRUCTION_OVP, ESASM_TOKEN_INSTRUCTION_HLT,
    ESASM_TOKEN__END_INSTRUCTION,
    ESASM_TOKEN_KEYWORD_DATA_SECTION,
    ESASM_TOKEN_KEYWORD_DEFINE, ESASM_TOKEN_KEYWORD_ARRAY, ESASM_TOKEN_KEYWORD_ALLOCATE, ESASM_TOKEN_KEYWORD_DECLARE,
    ESASM_TOKEN_SYM_COMMA, ESASM_TOKEN_SYM_HYPHEN, ESASM_TOKEN_SYM_AT, ESASM_TOKEN_SYM_DOLLAR, ESASM_TOKEN_SYM_SEMICOLON,
    ESASM_TOKEN_KEYWORD_TEXT_SECTION,
    ESASM_TOKEN_LABEL_LOCATION, ESASM_TOKEN_LABEL_USE,
    ESASM_TOKEN_IDENTIFIER, ESASM_TOKEN_NUMBER, ESASM_TOKEN_UNKNOWN, ESASM_TOKEN_EOS,
} ESASM_Token;

typedef enum {
    ESASM_INSTRUCTION_SYNTAX_NONE = 0,
    ESASM_INSTRUCTION_SYNTAX_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_LABEL,
    ESASM_INSTRUCTION_SYNTAX_VARIABLE_LABEL,
    ESASM_INSTRUCTION_SYNTAX_LADDRESS_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_VADDRESS_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_IMMEDIATE_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_IMMEDIATE,
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_NUMBERVARIABLE_VARIABLE,
} ESASM_InstructionSyntax;

typedef enum {
    ESASM_OPERAND_I = 256, ESASM_OPERAND_E, 
    ESASM_OPERAND_A, ESASM_OPERAND_B, ESASM_OPERAND_C,
    ESASM_OPERAND_Z, ESASM_OPERAND_M, ESASM_OPERAND_O, 
    ESASM_OPERAND_P, ESASM_OPERAND_Q, ESASM_OPERAND_R, ESASM_OPERAND_S, 
    ESASM_OPERAND_N,
} ESASM_Operand;

typedef struct {
    ES_UWORD a, b, c, d;
} ESASM_CodeGeneration;

typedef struct {
    ES_UWORD* words;
    size_t count;
} ESASM_Binary;

typedef struct {
    PICOCH_Context picoch_ctx;

    PICOCH_SymbolTable variable_table;
    PICOCH_SymbolTable label_table;
    PICOCH_SymbolTable vaddress_table;
    PICOCH_SymbolTable laddress_table;

    ES_UWORD* binary;
    size_t binary_capacity;
    size_t binary_idx;

    ESASM_Token token;
    PICOCH_StringView token_string_view;
    ES_UWORD token_number;

    bool debug_mode;
    bool in_data_section;
    bool in_text_section;

    size_t code_generation_offset;
} ESASM_Context;

#define ESASM_INSTRUCTION_WORDS 4
#define ESASM_HEADER_WORDS 11
#define ESASM_ENTRY_WORD 3 
#define ESASM_OPERAND_Z_ADDR 4
#define ESASM_OPERAND_M_ADDR 5
#define ESASM_OPERAND_O_ADDR 6
#define ESASM_OPERAND_P_ADDR 7
#define ESASM_OPERAND_Q_ADDR 8
#define ESASM_OPERAND_R_ADDR 9
#define ESASM_OPERAND_S_ADDR 10
#define ESASM_OPERAND_N_ADDR ES_SENTINEL

ESASM_DEF bool ESASM_assemble(char* source_file_path, char* source, size_t source_length, ESASM_Binary* binary, bool debug_mode);
ESASM_DEF void ESASM_binary_free(ESASM_Binary* binary);

#define ESASM_IMPLEMENTATION
#ifdef ESASM_IMPLEMENTATION

#define PICOCH_IMPLEMENTATION

static char** ESASM_token_type_names = (char*[]) {
    "",
    "ESASM_TOKEN_INSTRUCTION_ZER", "ESASM_TOKEN_INSTRUCTION_INC", "ESASM_TOKEN_INSTRUCTION_DEC",
    "ESASM_TOKEN_INSTRUCTION_NEG", "ESASM_TOKEN_INSTRUCTION_ADD", "ESASM_TOKEN_INSTRUCTION_SUB", "ESASM_TOKEN_INSTRUCTION_MUL", "ESASM_TOKEN_INSTRUCTION_DIV", "ESASM_TOKEN_INSTRUCTION_MOD",
    "ESASM_TOKEN_INSTRUCTION_JMP", "ESASM_TOKEN_INSTRUCTION_JLE", "ESASM_TOKEN_INSTRUCTION_JLZ", "ESASM_TOKEN_INSTRUCTION_JEZ", "ESASM_TOKEN_INSTRUCTION_JGE", "ESASM_TOKEN_INSTRUCTION_JGZ",
    "ESASM_TOKEN_INSTRUCTION_SJP", "ESASM_TOKEN_INSTRUCTION_LJP", "ESASM_TOKEN_INSTRUCTION_MOV", "ESASM_TOKEN_INSTRUCTION_ADR", "ESASM_TOKEN_INSTRUCTION_DRD", "ESASM_TOKEN_INSTRUCTION_DWT",
    "ESASM_TOKEN_INSTRUCTION_ISP", "ESASM_TOKEN_INSTRUCTION_OSP", "ESASM_TOKEN_INSTRUCTION_IVP", "ESASM_TOKEN_INSTRUCTION_OVP", "ESASM_TOKEN_INSTRUCTION_HLT",
    "",
    "\'.data\'",
    "keyword \'def\'", "keyword \'arr\'", "keyword \'alloc\'", "keyword \'decl\'",
    "\',\'", "\'-\'", "\'@\'", "\'$\'", "\';\'",
    "\'.text\'",
    "label declaration \'$\'", "label usage \'@\'",
    "identifier", "number", "UNKNOWN", "END OF SOURCE",
};

static PICOCH_Match ESASM_keyword_match_table[] = {
    {"zer", ESASM_TOKEN_INSTRUCTION_ZER}, {"inc", ESASM_TOKEN_INSTRUCTION_INC}, {"dec", ESASM_TOKEN_INSTRUCTION_DEC},
    {"neg", ESASM_TOKEN_INSTRUCTION_NEG}, {"add", ESASM_TOKEN_INSTRUCTION_ADD}, {"sub", ESASM_TOKEN_INSTRUCTION_SUB}, {"mul", ESASM_TOKEN_INSTRUCTION_MUL}, {"div", ESASM_TOKEN_INSTRUCTION_DIV}, {"mod", ESASM_TOKEN_INSTRUCTION_MOD},
    {"jmp", ESASM_TOKEN_INSTRUCTION_JMP}, {"jle", ESASM_TOKEN_INSTRUCTION_JLE}, {"jlz", ESASM_TOKEN_INSTRUCTION_JLZ}, {"jez", ESASM_TOKEN_INSTRUCTION_JEZ}, {"jge", ESASM_TOKEN_INSTRUCTION_JGE}, {"jgz", ESASM_TOKEN_INSTRUCTION_JGZ},
    {"sjp", ESASM_TOKEN_INSTRUCTION_SJP}, {"ljp", ESASM_TOKEN_INSTRUCTION_LJP}, {"mov", ESASM_TOKEN_INSTRUCTION_MOV}, {"adr", ESASM_TOKEN_INSTRUCTION_ADR}, {"drd", ESASM_TOKEN_INSTRUCTION_DRD}, {"dwt", ESASM_TOKEN_INSTRUCTION_DWT},
    {"isp", ESASM_TOKEN_INSTRUCTION_ISP}, {"osp", ESASM_TOKEN_INSTRUCTION_OSP}, {"ivp", ESASM_TOKEN_INSTRUCTION_IVP}, {"ovp", ESASM_TOKEN_INSTRUCTION_OVP}, {"hlt", ESASM_TOKEN_INSTRUCTION_HLT},
    {".data", ESASM_TOKEN_KEYWORD_DATA_SECTION},
    {"def", ESASM_TOKEN_KEYWORD_DEFINE}, {"arr", ESASM_TOKEN_KEYWORD_ARRAY}, {"alloc", ESASM_TOKEN_KEYWORD_ALLOCATE}, {"decl", ESASM_TOKEN_KEYWORD_DECLARE},
    {".text", ESASM_TOKEN_KEYWORD_TEXT_SECTION},
};
static PICOCH_Match ESASM_symbol_match_table[] = {
    {",", ESASM_TOKEN_SYM_COMMA},
    {"-", ESASM_TOKEN_SYM_HYPHEN},
    {"@", ESASM_TOKEN_SYM_AT},
    {"$", ESASM_TOKEN_SYM_DOLLAR},
    {";", ESASM_TOKEN_SYM_SEMICOLON},
};

static ESASM_InstructionSyntax ESASM_instruction_syntax_types[] = {
    0,
    ESASM_INSTRUCTION_SYNTAX_VARIABLE, 
    ESASM_INSTRUCTION_SYNTAX_VARIABLE, 
    ESASM_INSTRUCTION_SYNTAX_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_VARIABLE, 
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_NUMBERVARIABLE_VARIABLE, 
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_NUMBERVARIABLE_VARIABLE, 
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_NUMBERVARIABLE_VARIABLE, 
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_NUMBERVARIABLE_VARIABLE, 
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_NUMBERVARIABLE_VARIABLE, 
    ESASM_INSTRUCTION_SYNTAX_LABEL, 
    ESASM_INSTRUCTION_SYNTAX_VARIABLE_LABEL, 
    ESASM_INSTRUCTION_SYNTAX_VARIABLE_LABEL, 
    ESASM_INSTRUCTION_SYNTAX_VARIABLE_LABEL, 
    ESASM_INSTRUCTION_SYNTAX_VARIABLE_LABEL, 
    ESASM_INSTRUCTION_SYNTAX_VARIABLE_LABEL,
    ESASM_INSTRUCTION_SYNTAX_LADDRESS_VARIABLE, 
    ESASM_INSTRUCTION_SYNTAX_VARIABLE, 
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_VARIABLE, 
    ESASM_INSTRUCTION_SYNTAX_VADDRESS_VARIABLE, 
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_VARIABLE, 
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_IMMEDIATE_VARIABLE, 
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_IMMEDIATE,
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_NONE,
    0,
};

#define XA ESASM_OPERAND_A
#define XB ESASM_OPERAND_B
#define XC ESASM_OPERAND_C
#define XZ ESASM_OPERAND_Z
#define XM ESASM_OPERAND_M
#define XO ESASM_OPERAND_O
#define XP ESASM_OPERAND_P
#define XQ ESASM_OPERAND_Q
#define XR ESASM_OPERAND_R
#define XS ESASM_OPERAND_S
#define XN ESASM_OPERAND_N
#define XI ESASM_OPERAND_I
#define XE ESASM_OPERAND_E


static ESASM_CodeGeneration ESASM_zer_code_generation[] = {{XZ, XZ, XA, XI}};      // a = 0
static ESASM_CodeGeneration ESASM_inc_code_generation[] = {{XA, XM, XA, XI}};      // a = a + 1
static ESASM_CodeGeneration ESASM_dec_code_generation[] = {{XA, XO, XA, XI}};      // a = a - 1
static ESASM_CodeGeneration ESASM_neg_code_generation[] = {{XZ, XA, XB, XI}};      // b = -a
static ESASM_CodeGeneration ESASM_add_code_generation[] = {{XZ, XB, XP, XI}, {XA, XP, XC, XI}};   // p = -b ; c = a - p
static ESASM_CodeGeneration ESASM_sub_code_generation[] = {{XA, XB, XC, XI}};      // c = a - b

static ESASM_CodeGeneration ESASM_mul_code_generation[] = {
    {XZ, XZ, XS, XI},   //  0 s = 0
    {XO, XA, XQ, 4},    //  1 q = 1 - a ; if a > 0 goto 4
    {XA, XM, XQ, XI},   //  2 q = a + 1          (a <= 0)
    {XO, XZ, XS, XI},   //  3 s = 1
    {XZ, XB, XR, XI},   //  4 r = -b
    {XZ, XZ, XC, XI},   //  5 c = 0
    {XO, XQ, XP, XE},   //  6 if q > 0 (a == 0) goto end
    {XC, XR, XC, XI},   //  7 $loop: c -= r
    {XQ, XM, XQ, 7},    //  8 q++ ; if q <= 0 goto loop
    {XS, XZ, XP, XE},   //  9 if s <= 0 goto end
    {XZ, XC, XC, XI},   // 10 c = -c
};

static ESASM_CodeGeneration ESASM_div_code_generation[] = {
    {XZ, XZ, XS, XI},   //  0 s = 0
    {XB, XZ, XQ, 3},    //  1 q = b ; if b <= 0 goto 3
    {XZ, XZ, XZ, 5},    //  2 goto 5
    {XZ, XB, XQ, XI},   //  3 q = -b
    {XO, XZ, XS, XI},   //  4 s = 1
    {XA, XM, XR, 7},    //  5 t = a + 1 ; if a < 0 goto 7
    {XZ, XZ, XZ, 9},    //  6 goto 9
    {XO, XA, XR, XI},   //  7 t = 1 - a          (|a| + 1)
    {XO, XS, XS, XI},   //  8 s = 1 - s
    {XZ, XZ, XC, XI},   //  9 c = 0              (c collects -quotient)
    {XR, XQ, XR, 12},   // 10 $loop: t -= q ; if t <= 0 goto 12
    {XC, XO, XC, 10},   // 11 c-- ; always taken -> loop
    {XO, XS, XP, XE},   // 12 if s == 1 goto end (c already negative)
    {XZ, XC, XC, XI},   // 13 c = -c
};

static ESASM_CodeGeneration ESASM_mod_code_generation[] = {
    {XZ, XZ, XS, XI},   //  0 s = 0
    {XZ, XB, XQ, 3},    //  1 q = -b ; if b >= 0 goto 3
    {XB, XZ, XQ, XI},   //  2 q = b              (q = -|b|)
    {XZ, XA, XR, 6},    //  3 w = -a ; if a >= 0 goto 6
    {XA, XZ, XR, XI},   //  4 w = a              (w = -|a|)
    {XO, XZ, XS, XI},   //  5 s = 1
    {XR, XQ, XR, 6},    //  6 $loop: w += |b| ; if w <= 0 goto loop
    {XZ, XQ, XP, XI},   //  7 p = |b|
    {XP, XR, XP, XI},   //  8 p = |b| - w        (remainder)
    {XS, XZ, XS, 11},   //  9 if s <= 0 goto 11
    {XZ, XP, XC, XE},   // 10 c = -p ; goto end
    {XP, XZ, XC, XI},   // 11 c = p
};

static ESASM_CodeGeneration ESASM_jmp_code_generation[] = {{XZ, XZ, XZ, XA}};   // z = 0 - 0 : always taken, z stays 0
static ESASM_CodeGeneration ESASM_jle_code_generation[] = {{XA, XZ, XP, XB}};   // a <= 0
static ESASM_CodeGeneration ESASM_jlz_code_generation[] = {{XA, XM, XP, XB}};   // a+1 <= 0
static ESASM_CodeGeneration ESASM_jez_code_generation[] = {
    {XO, XA, XP, XE},   // 1-a <= 0 (a > 0): skip
    {XZ, XA, XP, XB},   // -a <= 0 (a >= 0), and a <= 0 already known -> a == 0 -> jump. Otherwise falls through to the end.
};
static ESASM_CodeGeneration ESASM_jge_code_generation[] = {{XZ, XA, XP, XB}};   // -a <= 0
static ESASM_CodeGeneration ESASM_jgz_code_generation[] = {{XO, XA, XP, XB}};   // 1-a <= 0
static ESASM_CodeGeneration ESASM_sjp_code_generation[] = {{XA, XZ, XB, XI}};
static ESASM_CodeGeneration ESASM_ljp_code_generation[] = {{XA, XZ, 7, XI}, {XZ, XZ, XZ, 0}};   // patch d of instr 1
static ESASM_CodeGeneration ESASM_mov_code_generation[] = {{XA, XZ, XB, XI}};
static ESASM_CodeGeneration ESASM_adr_code_generation[] = {{XA, XZ, XB, XI}};
static ESASM_CodeGeneration ESASM_drd_code_generation[] = {{XA, XZ, 4, XI}, {0, XZ, XB, XI}};   // patch a of instr 1
static ESASM_CodeGeneration ESASM_dwt_code_generation[] = {{XB, XZ, 6, XI}, {XA, XZ, 0, XI}};   // patch c of instr 1
static ESASM_CodeGeneration ESASM_isp_code_generation[] = {{XN, XA, XB, XI}};   // isp port dst     : dst = in(port)         port is a literal
static ESASM_CodeGeneration ESASM_osp_code_generation[] = {{XA, XN, XB, XI}};   // osp src port     : out(port, src)         port is a literal
static ESASM_CodeGeneration ESASM_ivp_code_generation[] = {{XA, XZ, 5, XI}, {XN, 0, XB, XI}};   // ivp portvar dst : patch b of instr 1 with the port
static ESASM_CodeGeneration ESASM_ovp_code_generation[] = {{XB, XZ, 6, XI}, {XA, XN, 0, XI}};   // ovp src portvar : patch c of instr 1 with the port
static ESASM_CodeGeneration ESASM_hlt_code_generation[] = {{XZ, XZ, XZ, XN}};   // d == SENTINEL: halt

#undef XA
#undef XB
#undef XC
#undef XZ
#undef XM
#undef XO
#undef XP
#undef XQ
#undef XR
#undef XS
#undef XN
#undef XI
#undef XE

static ESASM_CodeGeneration* ESASM_instruction_code_generation[] = {
    0,
    ESASM_zer_code_generation,
    ESASM_inc_code_generation,
    ESASM_dec_code_generation,
    ESASM_neg_code_generation,
    ESASM_add_code_generation,
    ESASM_sub_code_generation,
    ESASM_mul_code_generation,
    ESASM_div_code_generation,
    ESASM_mod_code_generation,
    ESASM_jmp_code_generation,
    ESASM_jle_code_generation,
    ESASM_jlz_code_generation,
    ESASM_jez_code_generation,
    ESASM_jge_code_generation,
    ESASM_jgz_code_generation,
    ESASM_sjp_code_generation,
    ESASM_ljp_code_generation,
    ESASM_mov_code_generation,
    ESASM_adr_code_generation,
    ESASM_drd_code_generation,
    ESASM_dwt_code_generation,
    ESASM_isp_code_generation,
    ESASM_osp_code_generation,
    ESASM_ivp_code_generation,
    ESASM_ovp_code_generation,
    ESASM_hlt_code_generation,
    0,
};

static size_t ESASM_instruction_code_generation_sizes[] = {
    0,
    (sizeof(ESASM_zer_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_inc_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_dec_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_neg_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_add_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_sub_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_mul_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_div_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_mod_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_jmp_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_jle_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_jlz_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_jez_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_jge_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_jgz_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_sjp_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_ljp_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_mov_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_adr_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_drd_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_dwt_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_isp_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_osp_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_ivp_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_ovp_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_hlt_code_generation) / sizeof(ESASM_CodeGeneration)),
    0,
};

static inline bool ESASM_binary_push(ESASM_Context* ctx, ES_UWORD val) {
    if (ctx->binary_idx >= ES_UWORD_MAX) { PICOCH_error_printf(&ctx->picoch_ctx, "Program does not fit in the address space"); return false; }
    if (ctx->binary_idx >= ctx->binary_capacity) {
        size_t capacity = ctx->binary_capacity ? ctx->binary_capacity * 2 : 1024;
        ES_UWORD* binary = (ES_UWORD*)PICOCH_REALLOC(ctx->binary, capacity * sizeof(ES_UWORD));
        if (!binary) { PICOCH_error_printf(&ctx->picoch_ctx, "Out of memory"); return false; }
        ctx->binary = binary;
        ctx->binary_capacity = capacity;
    }
    ctx->binary[ctx->binary_idx++] = val;
    return true;
}
static inline bool ESASM_binary_add_value(ESASM_Context* ctx, ES_UWORD value) {
    if (!ESASM_binary_push(ctx, value)) return false;
    ++ctx->binary[ESASM_ENTRY_WORD];
    return true;
}
static inline bool ESASM_binary_add_variable(ESASM_Context* ctx, PICOCH_StringView identifier, ES_UWORD value) {
    if (!PICOCH_symbol_table_set(&ctx->variable_table, identifier, ctx->binary_idx)) return false;
    if (!ESASM_binary_add_value(ctx, value)) return false;
    return true;
}
static inline bool ESASM_binary_add_array(ESASM_Context* ctx, PICOCH_StringView identifier) {
    if (!PICOCH_symbol_table_set(&ctx->variable_table, identifier, ctx->binary_idx)) return false;
    if (!ESASM_binary_add_value(ctx, (ES_UWORD)(ctx->binary_idx + 1))) return false;
    return true;
}
static inline bool ESASM_binary_add_vaddress(ESASM_Context* ctx, PICOCH_StringView identifier, ES_UWORD value) {
    if (!PICOCH_symbol_table_set(&ctx->vaddress_table, identifier, ctx->binary_idx)) return false;
    if (!ESASM_binary_add_value(ctx, value)) return false;
    return true;
}
static inline bool ESASM_binary_add_laddress(ESASM_Context* ctx, PICOCH_StringView identifier, ES_UWORD value) {
    if (!PICOCH_symbol_table_set(&ctx->laddress_table, identifier, ctx->binary_idx)) return false;
    if (!ESASM_binary_add_value(ctx, value)) return false;
    return true;
}
static inline bool ESASM_binary_add_instruction(ESASM_Context* ctx, ES_UWORD a, ES_UWORD b, ES_UWORD c, ES_UWORD d) {
    return ESASM_binary_push(ctx, a) && ESASM_binary_push(ctx, b) && ESASM_binary_push(ctx, c) && ESASM_binary_push(ctx, d);
}

static inline bool ESASM_binary_add_header(ESASM_Context* ctx) {
    const ES_UWORD header[ESASM_HEADER_WORDS] = {
        ESASM_OPERAND_Z_ADDR, ESASM_OPERAND_Z_ADDR, ESASM_OPERAND_Z_ADDR, ESASM_HEADER_WORDS,
        0,             // Z
        (ES_UWORD)-1,  // M
        1,             // O
        0, 0, 0, 0,    // P, Q, R, S
    };
    for (size_t i = 0; i < ESASM_HEADER_WORDS; ++i) if (!ESASM_binary_push(ctx, header[i])) return false;
    return true;
}

static inline void ESASM_print_state(ESASM_Context* ctx) {
    printf("{ ");
    for (size_t i = 0; i < ctx->variable_table.count; ++i) printf(PICOCH_sv_FMT" : %zu, ", PICOCH_sv_ARG(ctx->variable_table.keys[i]), ctx->variable_table.values[i]);
    printf("}\n");
    printf("{ ");
    for (size_t i = 0; i < ctx->label_table.count; ++i) printf(PICOCH_sv_FMT" : %zu, ", PICOCH_sv_ARG(ctx->label_table.keys[i]), ctx->label_table.values[i]);
    printf("}\n");
    printf("{ ");
    for (size_t i = 0; i < ctx->vaddress_table.count; ++i) printf(PICOCH_sv_FMT" : %zu, ", PICOCH_sv_ARG(ctx->vaddress_table.keys[i]), ctx->vaddress_table.values[i]);
    printf("}\n");
    printf("{ ");
    for (size_t i = 0; i < ctx->laddress_table.count; ++i) printf(PICOCH_sv_FMT" : %zu, ", PICOCH_sv_ARG(ctx->laddress_table.keys[i]), ctx->laddress_table.values[i]);
    printf("}\n");
    for (size_t i = 0; i < ctx->binary_idx; ++i) printf("%d ", ctx->binary[i]);
    printf("\n");
}

static inline void ESASM_tokenize(ESASM_Context* ctx) {
    PICOCH_tokenize(&ctx->picoch_ctx);
    while (ctx->picoch_ctx.token.type == PICOCH_TOKEN_TYPE_MATCH && ctx->picoch_ctx.token.match == ESASM_TOKEN_SYM_SEMICOLON) {
        PICOCH_skip_until_newline(&ctx->picoch_ctx);
        PICOCH_skip_until_non_whitespace(&ctx->picoch_ctx);
        PICOCH_tokenize(&ctx->picoch_ctx);
    }
    if (ctx->picoch_ctx.token.type == PICOCH_TOKEN_TYPE_EOS) ctx->token = ESASM_TOKEN_EOS;
    else if (ctx->picoch_ctx.token.type == PICOCH_TOKEN_TYPE_IDENTIFIER) {
        ctx->token = ESASM_TOKEN_IDENTIFIER;
        ctx->token_number = 0;
        ctx->token_string_view = ctx->picoch_ctx.token.string_view;
    }
    else if (ctx->picoch_ctx.token.type == PICOCH_TOKEN_TYPE_NUMBER) {
        ctx->token = ESASM_TOKEN_NUMBER;
        ctx->token_number = (ES_UWORD)(ES_SWORD)(ctx->picoch_ctx.token.number);
        ctx->token_string_view = ctx->picoch_ctx.token.string_view;
    }
    else if (ctx->picoch_ctx.token.type == PICOCH_TOKEN_TYPE_MATCH && ctx->picoch_ctx.token.match == ESASM_TOKEN_SYM_HYPHEN) {
        PICOCH_StringView hyphen_sv = ctx->picoch_ctx.token.string_view;
        PICOCH_tokenize(&ctx->picoch_ctx);
        if (ctx->picoch_ctx.token.type != PICOCH_TOKEN_TYPE_NUMBER) { ctx->token = ESASM_TOKEN_UNKNOWN; return; }
        ctx->token = ESASM_TOKEN_NUMBER;
        ctx->token_number = (ES_UWORD)(ES_SWORD)(-(ES_SWORD)ctx->picoch_ctx.token.number);
        ctx->token_string_view = PICOCH_sv_join_sv(hyphen_sv, ctx->picoch_ctx.token.string_view);
    }
    else if (ctx->picoch_ctx.token.type == PICOCH_TOKEN_TYPE_MATCH && ctx->picoch_ctx.token.match == ESASM_TOKEN_SYM_DOLLAR) {
        PICOCH_tokenize(&ctx->picoch_ctx);
        if (ctx->picoch_ctx.token.type != PICOCH_TOKEN_TYPE_IDENTIFIER) { ctx->token = ESASM_TOKEN_UNKNOWN; return; }
        ctx->token = ESASM_TOKEN_LABEL_LOCATION;
        ctx->token_number = 0;
        ctx->token_string_view = ctx->picoch_ctx.token.string_view;
    }
    else if (ctx->picoch_ctx.token.type == PICOCH_TOKEN_TYPE_MATCH && ctx->picoch_ctx.token.match == ESASM_TOKEN_SYM_AT) {
        PICOCH_tokenize(&ctx->picoch_ctx);
        if (ctx->picoch_ctx.token.type != PICOCH_TOKEN_TYPE_IDENTIFIER) { ctx->token = ESASM_TOKEN_UNKNOWN; return; }
        ctx->token = ESASM_TOKEN_LABEL_USE;
        ctx->token_number = 0;
        ctx->token_string_view = ctx->picoch_ctx.token.string_view;
    }
    else if (ctx->picoch_ctx.token.type == PICOCH_TOKEN_TYPE_MATCH) {
        ctx->token = (ESASM_Token)ctx->picoch_ctx.token.match;
        ctx->token_number = 0;
        ctx->token_string_view = (PICOCH_StringView){0};
    }
    else {
        ctx->token = ESASM_TOKEN_UNKNOWN;
        ctx->token_number = 0;
        ctx->token_string_view = (PICOCH_StringView){0};
    }
}

static inline bool ESASM_valid_token(ESASM_Context* ctx) {
    if (ctx->token == ESASM_TOKEN_UNKNOWN || ctx->token == ESASM_TOKEN__BEGIN_INSTRUCTION || ctx->token == ESASM_TOKEN__END_INSTRUCTION) { PICOCH_error_printf(&ctx->picoch_ctx, "Unknown token type encountered"); return false; }
    return true;
}

static inline bool ESASM_expect_token_types(ESASM_Context* ctx, ESASM_Token* expected_token_types, size_t expected_token_types_count) {
    ESASM_valid_token(ctx);
    size_t expected[expected_token_types_count];
    for (size_t i = 0; i < expected_token_types_count; ++i) expected[i] = (size_t)expected_token_types[i];
    if (!PICOCH_expect_token(&ctx->picoch_ctx, (size_t)ctx->token, ESASM_token_type_names, expected, expected_token_types_count)) return false;
    return true;
}
#define ESASM_expect_token(ctx, ...) ESASM_expect_token_types((ctx), (ESASM_Token[]){__VA_ARGS__}, (sizeof((ESASM_Token[]){__VA_ARGS__})/sizeof(ESASM_Token)))

static inline bool ESASM_expect_number_non_negative(ESASM_Context* ctx, ES_UWORD token_number) {
    if ((ES_SWORD)token_number < 0) { PICOCH_error_printf(&ctx->picoch_ctx, "Cannot allocate a buffer of size of a negative number"); return false; }
    return true;
}

static inline bool ESASM_expect_symbol_exist(ESASM_Context* ctx, PICOCH_SymbolTable* table, PICOCH_StringView identifier, const char* kind) {
    if (!PICOCH_symbol_table_exists(table, identifier)) { PICOCH_error_printf(&ctx->picoch_ctx, "Undeclared %s \'"PICOCH_sv_FMT"\' encountered", kind, PICOCH_sv_ARG(identifier)); return false; }
    return true;
}
static inline bool ESASM_expect_symbol_not_exist(ESASM_Context* ctx, PICOCH_SymbolTable* table, PICOCH_StringView identifier, const char* kind) {
    if (PICOCH_symbol_table_exists(table, identifier)) { PICOCH_error_printf(&ctx->picoch_ctx, "Redeclaration of %s \'"PICOCH_sv_FMT"\'", kind, PICOCH_sv_ARG(identifier)); return false; }
    return true;
}

static inline bool ESASM_first_pass(ESASM_Context* ctx) {
    if (!ESASM_valid_token(ctx)) return false;
    if (ctx->token == ESASM_TOKEN_KEYWORD_DATA_SECTION) {
        if (ctx->debug_mode) printf("Exited text and entered data section %zu:%zu\n", ctx->picoch_ctx.previous_cursor.y + 1, ctx->picoch_ctx.previous_cursor.x + 1);
        ctx->in_data_section = true; ctx->in_text_section = false;
        ESASM_tokenize(ctx);
        return true;
    }
    else if (ctx->token == ESASM_TOKEN_KEYWORD_TEXT_SECTION) {
        if (ctx->debug_mode) printf("Exited data and entered text section %zu:%zu\n", ctx->picoch_ctx.previous_cursor.y + 1, ctx->picoch_ctx.previous_cursor.x + 1);
        ctx->in_data_section = false; ctx->in_text_section = true;
        ESASM_tokenize(ctx);
        return true;
    }
    if (ctx->in_data_section) {
        if (!ESASM_expect_token(ctx, ESASM_TOKEN_KEYWORD_DEFINE, ESASM_TOKEN_KEYWORD_ARRAY, ESASM_TOKEN_KEYWORD_ALLOCATE, ESASM_TOKEN_KEYWORD_DECLARE)) return false;
        if (ctx->token == ESASM_TOKEN_KEYWORD_DEFINE) {
            if (ctx->debug_mode) printf("DEFINE\n");
            ESASM_tokenize(ctx); if (!ESASM_expect_token(ctx, ESASM_TOKEN_IDENTIFIER)) return false;
            if (!ESASM_expect_symbol_not_exist(ctx, &ctx->variable_table, ctx->token_string_view, "identifier")) return false;
            if (ctx->debug_mode) printf("IDENTIFIER: "PICOCH_sv_FMT"\n", PICOCH_sv_ARG(ctx->token_string_view));
            PICOCH_StringView name = ctx->token_string_view;
            ESASM_tokenize(ctx); if (!ESASM_expect_token(ctx, ESASM_TOKEN_NUMBER)) return false;
            if (ctx->debug_mode) printf("NUMBER: %d (%d)\n", ctx->token_number, (ES_SWORD)ctx->token_number);
            if (!ESASM_binary_add_variable(ctx, name, ctx->token_number)) return false;
            ESASM_tokenize(ctx);
            return true;
        }
        if (ctx->token == ESASM_TOKEN_KEYWORD_ARRAY) {
            if (ctx->debug_mode) printf("ARRAY\n");
            ESASM_tokenize(ctx); if (!ESASM_expect_token(ctx, ESASM_TOKEN_IDENTIFIER)) return false;
            if (!ESASM_expect_symbol_not_exist(ctx, &ctx->variable_table, ctx->token_string_view, "identifier")) return false;
            if (ctx->debug_mode) printf("IDENTIFIER: "PICOCH_sv_FMT"\n", PICOCH_sv_ARG(ctx->token_string_view));
            if (!ESASM_binary_add_array(ctx, ctx->token_string_view)) return false;
            ESASM_tokenize(ctx); if (!ESASM_expect_token(ctx, ESASM_TOKEN_NUMBER)) return false;
            if (ctx->debug_mode) printf("NUMBER: %d (%d)\n", ctx->token_number, (ES_SWORD)ctx->token_number);
            if (!ESASM_binary_add_value(ctx, ctx->token_number)) return false;
            ESASM_tokenize(ctx);
            if (ctx->token == ESASM_TOKEN_SYM_COMMA) {
                while (true) {
                    if (ctx->token != ESASM_TOKEN_SYM_COMMA) break;
                    ESASM_tokenize(ctx); if (!ESASM_expect_token(ctx, ESASM_TOKEN_NUMBER)) return false;
                    if (ctx->debug_mode) printf("NUMBER: %d (%d)\n", ctx->token_number, (ES_SWORD)ctx->token_number);
                    if (!ESASM_binary_add_value(ctx, ctx->token_number)) return false;
                    ESASM_tokenize(ctx);
                }
            }
            else return true;
        }
        else if (ctx->token == ESASM_TOKEN_KEYWORD_ALLOCATE) {
            if (ctx->debug_mode) printf("ALLOCATE\n");
            ESASM_tokenize(ctx); if (!ESASM_expect_token(ctx, ESASM_TOKEN_IDENTIFIER)) return false;
            if (!ESASM_expect_symbol_not_exist(ctx, &ctx->variable_table, ctx->token_string_view, "identifier")) return false;
            if (ctx->debug_mode) printf("IDENTIFIER: "PICOCH_sv_FMT"\n", PICOCH_sv_ARG(ctx->token_string_view));
            if (!ESASM_binary_add_array(ctx, ctx->token_string_view)) return false;
            ESASM_tokenize(ctx); if (!ESASM_expect_token(ctx, ESASM_TOKEN_NUMBER)) return false;
            if (ctx->debug_mode) printf("NUMBER: %d (%d)\n", ctx->token_number, (ES_SWORD)ctx->token_number);
            if (!ESASM_expect_number_non_negative(ctx, ctx->token_number)) return false;
            for (size_t i = 0; i < (size_t)(ctx->token_number); ++i) { if (!ESASM_binary_add_value(ctx, 0)) return false; }
            ESASM_tokenize(ctx);
            return true;
        }
        else if (ctx->token == ESASM_TOKEN_KEYWORD_DECLARE) {
            if (ctx->debug_mode) printf("DECLARE\n");
            ESASM_tokenize(ctx); if (!ESASM_expect_token(ctx, ESASM_TOKEN_IDENTIFIER)) return false;
            if (!ESASM_expect_symbol_not_exist(ctx, &ctx->variable_table, ctx->token_string_view, "identifier")) return false;
            if (ctx->debug_mode) printf("IDENTIFIER: "PICOCH_sv_FMT"\n", PICOCH_sv_ARG(ctx->token_string_view));
            if (!ESASM_binary_add_variable(ctx, ctx->token_string_view, 0)) return false;
            ESASM_tokenize(ctx);
            if (ctx->token == ESASM_TOKEN_SYM_COMMA) {
                while (true) {
                    if (ctx->token != ESASM_TOKEN_SYM_COMMA) break;
                    ESASM_tokenize(ctx); if (!ESASM_expect_token(ctx, ESASM_TOKEN_IDENTIFIER)) return false;
                    if (ctx->debug_mode) printf("IDENTIFIER: "PICOCH_sv_FMT"\n", PICOCH_sv_ARG(ctx->token_string_view));
                    if (!ESASM_expect_symbol_not_exist(ctx, &ctx->variable_table, ctx->token_string_view, "identifier")) return false;
                    if (!ESASM_binary_add_variable(ctx, ctx->token_string_view, 0)) return false;
                    ESASM_tokenize(ctx);
                }
            }
            else return true;
        }
    }
    else if (ctx->in_text_section) {
        size_t temp_symbol_table_get_value = 0;
        if ((ctx->token > ESASM_TOKEN__BEGIN_INSTRUCTION && ctx->token < ESASM_TOKEN__END_INSTRUCTION) && ESASM_instruction_syntax_types[ctx->token] == ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_IMMEDIATE) {
            ESASM_tokenize(ctx);
            if (ctx->token == ESASM_TOKEN_NUMBER) {
                if (ctx->debug_mode) printf("NUMBER: %d (%d)\n", ctx->token_number, (ES_SWORD)ctx->token_number);
                if (!PICOCH_symbol_table_exists(&ctx->variable_table, ctx->token_string_view)) { if (!ESASM_binary_add_variable(ctx, ctx->token_string_view, ctx->token_number)) return false; }
            }
            ESASM_tokenize(ctx);
        }
        else if ((ctx->token > ESASM_TOKEN__BEGIN_INSTRUCTION && ctx->token < ESASM_TOKEN__END_INSTRUCTION) && ESASM_instruction_syntax_types[ctx->token] == ESASM_INSTRUCTION_SYNTAX_IMMEDIATE_VARIABLE) {
            ESASM_tokenize(ctx);
            ESASM_tokenize(ctx);
        }
        else if ((ctx->token > ESASM_TOKEN__BEGIN_INSTRUCTION && ctx->token < ESASM_TOKEN__END_INSTRUCTION) && ESASM_instruction_syntax_types[ctx->token] == ESASM_INSTRUCTION_SYNTAX_LADDRESS_VARIABLE) {
            ESASM_tokenize(ctx); if (!ESASM_expect_token(ctx, ESASM_TOKEN_LABEL_USE)) return false;
            if (ctx->debug_mode) printf("LADDRESS: "PICOCH_sv_FMT"\n", PICOCH_sv_ARG(ctx->token_string_view));
            if (!PICOCH_symbol_table_exists(&ctx->laddress_table, ctx->token_string_view)) { if (!ESASM_binary_add_laddress(ctx, ctx->token_string_view, 0)) return false; }
        }
        else if ((ctx->token > ESASM_TOKEN__BEGIN_INSTRUCTION && ctx->token < ESASM_TOKEN__END_INSTRUCTION) && ESASM_instruction_syntax_types[ctx->token] == ESASM_INSTRUCTION_SYNTAX_VADDRESS_VARIABLE) {
            ESASM_tokenize(ctx); if (!ESASM_expect_token(ctx, ESASM_TOKEN_IDENTIFIER)) return false;
            if (!ESASM_expect_symbol_exist(ctx, &ctx->variable_table, ctx->token_string_view, "identifier")) return false;
            if (!PICOCH_symbol_table_get(&ctx->variable_table, ctx->token_string_view, &temp_symbol_table_get_value)) return false;
            if (ctx->debug_mode) printf("VADDRESS: "PICOCH_sv_FMT"\n", PICOCH_sv_ARG(ctx->token_string_view));
            if (!PICOCH_symbol_table_exists(&ctx->vaddress_table, ctx->token_string_view)) { if (!ESASM_binary_add_vaddress(ctx, ctx->token_string_view, (ES_UWORD)temp_symbol_table_get_value)) return false; }
        }
        else if (ctx->token == ESASM_TOKEN_NUMBER) {
            if (ctx->debug_mode) printf("NUMBER: %d (%d)\n", ctx->token_number, (ES_SWORD)ctx->token_number);
            if (!PICOCH_symbol_table_exists(&ctx->variable_table, ctx->token_string_view)) { if (!ESASM_binary_add_variable(ctx, ctx->token_string_view, ctx->token_number)) return false; }
        }
        ESASM_tokenize(ctx);
    }
    else { PICOCH_error_printf(&ctx->picoch_ctx, "Expected to be in .data or .text section\n"); return false; }
    return true;
}

static inline bool ESASM_second_pass(ESASM_Context* ctx) {
    if (!ESASM_valid_token(ctx)) return false;
    if (ctx->token == ESASM_TOKEN_KEYWORD_DATA_SECTION) {
        if (ctx->debug_mode) printf("Exited text and entered data section %zu:%zu\n", ctx->picoch_ctx.previous_cursor.y + 1, ctx->picoch_ctx.previous_cursor.x + 1);
        ctx->in_data_section = true; ctx->in_text_section = false;
        ESASM_tokenize(ctx);
        return true;
    }
    else if (ctx->token == ESASM_TOKEN_KEYWORD_TEXT_SECTION) {
        if (ctx->debug_mode) printf("Exited data and entered text section %zu:%zu\n", ctx->picoch_ctx.previous_cursor.y + 1, ctx->picoch_ctx.previous_cursor.x + 1);
        ctx->in_data_section = false; ctx->in_text_section = true;
        ESASM_tokenize(ctx);
        return true;
    }
    if (ctx->in_text_section) {
        if ((ctx->token > ESASM_TOKEN__BEGIN_INSTRUCTION && ctx->token < ESASM_TOKEN__END_INSTRUCTION)) {
            if (ctx->debug_mode) printf("INSTRUCTION: %s\n", ESASM_token_type_names[ctx->token]);
            ctx->code_generation_offset += ESASM_instruction_code_generation_sizes[ctx->token] * ESASM_INSTRUCTION_WORDS;
        }
        else if (ctx->token == ESASM_TOKEN_LABEL_LOCATION) {
            if (ctx->debug_mode) printf("LABEL LOCATION: "PICOCH_sv_FMT" %zu\n", PICOCH_sv_ARG(ctx->token_string_view), ctx->binary_idx + ctx->code_generation_offset);
            if (!ESASM_expect_symbol_not_exist(ctx, &ctx->label_table, ctx->token_string_view, "label")) return false;
            if (!PICOCH_symbol_table_set(&ctx->label_table, ctx->token_string_view, ctx->binary_idx + ctx->code_generation_offset)) return false;
            size_t temp_symbol_table_get_value = 0;
            if (PICOCH_symbol_table_get(&ctx->laddress_table, ctx->token_string_view, &temp_symbol_table_get_value)) {
                if (ctx->debug_mode) printf("UPDATE LADDRESS: "PICOCH_sv_FMT" %zu %zu\n", PICOCH_sv_ARG(ctx->token_string_view), temp_symbol_table_get_value, ctx->binary_idx + ctx->code_generation_offset);
                ctx->binary[temp_symbol_table_get_value] = (ES_UWORD)(ctx->binary_idx + ctx->code_generation_offset);
            }
        }
    }
    else if (!ctx->in_data_section) { PICOCH_error_printf(&ctx->picoch_ctx, "Expected to be in .data or .text section\n"); return false; }
    ESASM_tokenize(ctx);
    return true;
}

static inline ES_UWORD ESASM_resolve_operand(ES_UWORD sel, ES_UWORD operand_a, ES_UWORD operand_b, ES_UWORD operand_c, size_t cisp) {
    switch (sel) {
    case ESASM_OPERAND_A: return operand_a;
    case ESASM_OPERAND_B: return operand_b;
    case ESASM_OPERAND_C: return operand_c;
    case ESASM_OPERAND_Z: return ESASM_OPERAND_Z_ADDR;
    case ESASM_OPERAND_M: return ESASM_OPERAND_M_ADDR;
    case ESASM_OPERAND_O: return ESASM_OPERAND_O_ADDR;
    case ESASM_OPERAND_P: return ESASM_OPERAND_P_ADDR;
    case ESASM_OPERAND_Q: return ESASM_OPERAND_Q_ADDR;
    case ESASM_OPERAND_R: return ESASM_OPERAND_R_ADDR;
    case ESASM_OPERAND_S: return ESASM_OPERAND_S_ADDR;
    case ESASM_OPERAND_N: return ESASM_OPERAND_N_ADDR;
    default:              return (ES_UWORD)(cisp + sel);
    }
}

static inline bool ESASM_third_pass(ESASM_Context* ctx) {
    if (!ESASM_valid_token(ctx)) return false;
    if (ctx->token == ESASM_TOKEN_KEYWORD_DATA_SECTION) {
        if (ctx->debug_mode) printf("Exited text and entered data section %zu:%zu\n", ctx->picoch_ctx.previous_cursor.y + 1, ctx->picoch_ctx.previous_cursor.x + 1);
        ctx->in_data_section = true; ctx->in_text_section = false;
        ESASM_tokenize(ctx);
        return true;
    }
    else if (ctx->token == ESASM_TOKEN_KEYWORD_TEXT_SECTION) {
        if (ctx->debug_mode) printf("Exited data and entered text section %zu:%zu\n", ctx->picoch_ctx.previous_cursor.y + 1, ctx->picoch_ctx.previous_cursor.x + 1);
        ctx->in_data_section = false; ctx->in_text_section = true;
        ESASM_tokenize(ctx);
        return true;
    }
    if (ctx->in_text_section) {
        if (ctx->token == ESASM_TOKEN_LABEL_LOCATION) {
            if (ctx->debug_mode) printf("LABEL LOCATION: "PICOCH_sv_FMT"\n", PICOCH_sv_ARG(ctx->token_string_view));
            ESASM_tokenize(ctx);
            return true;
        }
        if (ctx->token < ESASM_TOKEN__BEGIN_INSTRUCTION || ctx->token > ESASM_TOKEN__END_INSTRUCTION) { PICOCH_error_printf(&ctx->picoch_ctx, "Syntax: Unknown instruction keyword encountered"); return false; }
        if (ctx->debug_mode) printf("INSTRUCTION: %s\n", ESASM_token_type_names[ctx->token]);
        
        ESASM_Token instruction = ctx->token;
        ES_UWORD operand_a = 0, operand_b = 0, operand_c = 0;
        size_t temp_symbol_table_get_value = 0;

        if (ESASM_instruction_syntax_types[ctx->token] == ESASM_INSTRUCTION_SYNTAX_NONE) {}
        else if (ESASM_instruction_syntax_types[ctx->token] == ESASM_INSTRUCTION_SYNTAX_VARIABLE) {
            ESASM_tokenize(ctx); if (!ESASM_expect_token(ctx, ESASM_TOKEN_IDENTIFIER)) return false;
            if (!ESASM_expect_symbol_exist(ctx, &ctx->variable_table, ctx->token_string_view, "identifier")) return false;
            if (!PICOCH_symbol_table_get(&ctx->variable_table, ctx->token_string_view, &temp_symbol_table_get_value)) return false; 
            operand_a = (ES_UWORD)temp_symbol_table_get_value;
        }
        else if (ESASM_instruction_syntax_types[ctx->token] == ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_VARIABLE) {
            ESASM_tokenize(ctx); if (!ESASM_expect_token(ctx, ESASM_TOKEN_NUMBER, ESASM_TOKEN_IDENTIFIER)) return false;
            if (!ESASM_expect_symbol_exist(ctx, &ctx->variable_table, ctx->token_string_view, "identifier")) return false;
            if (!PICOCH_symbol_table_get(&ctx->variable_table, ctx->token_string_view, &temp_symbol_table_get_value)) return false; 
            operand_a = (ES_UWORD)temp_symbol_table_get_value;
            ESASM_tokenize(ctx); if (!ESASM_expect_token(ctx, ESASM_TOKEN_IDENTIFIER)) return false;
            if (!ESASM_expect_symbol_exist(ctx, &ctx->variable_table, ctx->token_string_view, "identifier")) return false;
            if (!PICOCH_symbol_table_get(&ctx->variable_table, ctx->token_string_view, &temp_symbol_table_get_value)) return false; 
            operand_b = (ES_UWORD)temp_symbol_table_get_value;
        }
        else if (ESASM_instruction_syntax_types[ctx->token] == ESASM_INSTRUCTION_SYNTAX_LABEL) {
            ESASM_tokenize(ctx); if (!ESASM_expect_token(ctx, ESASM_TOKEN_LABEL_USE)) return false;
            if (!ESASM_expect_symbol_exist(ctx, &ctx->label_table, ctx->token_string_view, "label")) return false;
            if (!PICOCH_symbol_table_get(&ctx->label_table, ctx->token_string_view, &temp_symbol_table_get_value)) return false; 
            operand_a = (ES_UWORD)temp_symbol_table_get_value;
        }
        else if (ESASM_instruction_syntax_types[ctx->token] == ESASM_INSTRUCTION_SYNTAX_VARIABLE_LABEL) {
            ESASM_tokenize(ctx); if (!ESASM_expect_token(ctx, ESASM_TOKEN_IDENTIFIER)) return false;
            if (!ESASM_expect_symbol_exist(ctx, &ctx->variable_table, ctx->token_string_view, "identifier")) return false;
            if (!PICOCH_symbol_table_get(&ctx->variable_table, ctx->token_string_view, &temp_symbol_table_get_value)) return false; 
            operand_a = (ES_UWORD)temp_symbol_table_get_value;
            ESASM_tokenize(ctx); if (!ESASM_expect_token(ctx, ESASM_TOKEN_LABEL_USE)) return false;
            if (!ESASM_expect_symbol_exist(ctx, &ctx->label_table, ctx->token_string_view, "label")) return false;
            if (!PICOCH_symbol_table_get(&ctx->label_table, ctx->token_string_view, &temp_symbol_table_get_value)) return false; 
            operand_b = (ES_UWORD)temp_symbol_table_get_value;
        }
        else if (ESASM_instruction_syntax_types[ctx->token] == ESASM_INSTRUCTION_SYNTAX_LADDRESS_VARIABLE) {
            ESASM_tokenize(ctx); if (!ESASM_expect_token(ctx, ESASM_TOKEN_LABEL_USE)) return false;
            if (!ESASM_expect_symbol_exist(ctx, &ctx->label_table, ctx->token_string_view, "label")) return false;
            if (!ESASM_expect_symbol_exist(ctx, &ctx->laddress_table, ctx->token_string_view, "laddress")) return false;
            if (!PICOCH_symbol_table_get(&ctx->laddress_table, ctx->token_string_view, &temp_symbol_table_get_value)) return false; 
            operand_a = (ES_UWORD)temp_symbol_table_get_value;
            ESASM_tokenize(ctx); if (!ESASM_expect_token(ctx, ESASM_TOKEN_IDENTIFIER)) return false;
            if (!ESASM_expect_symbol_exist(ctx, &ctx->variable_table, ctx->token_string_view, "identifier")) return false;
            if (!PICOCH_symbol_table_get(&ctx->variable_table, ctx->token_string_view, &temp_symbol_table_get_value)) return false; 
            operand_b = (ES_UWORD)temp_symbol_table_get_value;
        }
        else if (ESASM_instruction_syntax_types[ctx->token] == ESASM_INSTRUCTION_SYNTAX_VADDRESS_VARIABLE) {
            ESASM_tokenize(ctx); if (!ESASM_expect_token(ctx, ESASM_TOKEN_IDENTIFIER)) return false;
            if (!ESASM_expect_symbol_exist(ctx, &ctx->variable_table, ctx->token_string_view, "identifier")) return false;
            if (!ESASM_expect_symbol_exist(ctx, &ctx->vaddress_table, ctx->token_string_view, "vaddress")) return false;
            if (!PICOCH_symbol_table_get(&ctx->vaddress_table, ctx->token_string_view, &temp_symbol_table_get_value)) return false; 
            operand_a = (ES_UWORD)temp_symbol_table_get_value;
            ESASM_tokenize(ctx); if (!ESASM_expect_token(ctx, ESASM_TOKEN_IDENTIFIER)) return false;
            if (!ESASM_expect_symbol_exist(ctx, &ctx->variable_table, ctx->token_string_view, "identifier")) return false;
            if (!PICOCH_symbol_table_get(&ctx->variable_table, ctx->token_string_view, &temp_symbol_table_get_value)) return false; 
            operand_b = (ES_UWORD)temp_symbol_table_get_value;
        }
        else if (ESASM_instruction_syntax_types[ctx->token] == ESASM_INSTRUCTION_SYNTAX_IMMEDIATE_VARIABLE) {
            ESASM_tokenize(ctx); if (!ESASM_expect_token(ctx, ESASM_TOKEN_NUMBER)) return false;
            operand_a = ctx->token_number;
            ESASM_tokenize(ctx); if (!ESASM_expect_token(ctx, ESASM_TOKEN_IDENTIFIER)) return false;
            if (!ESASM_expect_symbol_exist(ctx, &ctx->variable_table, ctx->token_string_view, "identifier")) return false;
            if (!PICOCH_symbol_table_get(&ctx->variable_table, ctx->token_string_view, &temp_symbol_table_get_value)) return false; 
            operand_b = (ES_UWORD)temp_symbol_table_get_value;
        }
        else if (ESASM_instruction_syntax_types[ctx->token] == ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_IMMEDIATE) {
            ESASM_tokenize(ctx); if (!ESASM_expect_token(ctx, ESASM_TOKEN_NUMBER, ESASM_TOKEN_IDENTIFIER)) return false;
            if (!ESASM_expect_symbol_exist(ctx, &ctx->variable_table, ctx->token_string_view, "identifier")) return false;
            if (!PICOCH_symbol_table_get(&ctx->variable_table, ctx->token_string_view, &temp_symbol_table_get_value)) return false; 
            operand_a = (ES_UWORD)temp_symbol_table_get_value;
            ESASM_tokenize(ctx); if (!ESASM_expect_token(ctx, ESASM_TOKEN_NUMBER)) return false;
            operand_b = ctx->token_number;
        }
        else if (ESASM_instruction_syntax_types[ctx->token] == ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_NUMBERVARIABLE_VARIABLE) {
            ESASM_tokenize(ctx); if (!ESASM_expect_token(ctx, ESASM_TOKEN_NUMBER, ESASM_TOKEN_IDENTIFIER)) return false;
            if (!ESASM_expect_symbol_exist(ctx, &ctx->variable_table, ctx->token_string_view, "identifier")) return false;
            if (!PICOCH_symbol_table_get(&ctx->variable_table, ctx->token_string_view, &temp_symbol_table_get_value)) return false; 
            operand_a = (ES_UWORD)temp_symbol_table_get_value;
            ESASM_tokenize(ctx); if (!ESASM_expect_token(ctx, ESASM_TOKEN_NUMBER, ESASM_TOKEN_IDENTIFIER)) return false;
            if (!ESASM_expect_symbol_exist(ctx, &ctx->variable_table, ctx->token_string_view, "identifier")) return false;
            if (!PICOCH_symbol_table_get(&ctx->variable_table, ctx->token_string_view, &temp_symbol_table_get_value)) return false; 
            operand_b = (ES_UWORD)temp_symbol_table_get_value;
            ESASM_tokenize(ctx); if (!ESASM_expect_token(ctx, ESASM_TOKEN_IDENTIFIER)) return false;
            if (!ESASM_expect_symbol_exist(ctx, &ctx->variable_table, ctx->token_string_view, "identifier")) return false;
            if (!PICOCH_symbol_table_get(&ctx->variable_table, ctx->token_string_view, &temp_symbol_table_get_value)) return false; 
            operand_c = (ES_UWORD)temp_symbol_table_get_value;
        }
        else { PICOCH_error_printf(&ctx->picoch_ctx, "Syntax: Unknown instruction keyword encountered"); return false; }

        size_t cisp = ctx->binary_idx;
        size_t cicp = ctx->binary_idx;
        size_t n_instr = ESASM_instruction_code_generation_sizes[instruction];
        for (size_t i = 0; i < n_instr; ++i) {
            ESASM_CodeGeneration cg = ESASM_instruction_code_generation[instruction][i];
            cicp += ESASM_INSTRUCTION_WORDS;
            ES_UWORD ga = ESASM_resolve_operand(cg.a, operand_a, operand_b, operand_c, cisp);
            ES_UWORD gb = ESASM_resolve_operand(cg.b, operand_a, operand_b, operand_c, cisp);
            ES_UWORD gc = ESASM_resolve_operand(cg.c, operand_a, operand_b, operand_c, cisp);
            ES_UWORD gd; 
            switch (cg.d) {
            case ESASM_OPERAND_I: gd = (ES_UWORD)cicp; break; 
            case ESASM_OPERAND_E: gd = (ES_UWORD)(cisp + n_instr * ESASM_INSTRUCTION_WORDS); break; 
            case ESASM_OPERAND_A: gd = operand_a; break;
            case ESASM_OPERAND_B: gd = operand_b; break;
            case ESASM_OPERAND_N: gd = ESASM_OPERAND_N_ADDR; break;
            default: gd = (ES_UWORD)(cisp + cg.d * ESASM_INSTRUCTION_WORDS); break;
            }
            if (!ESASM_binary_add_instruction(ctx, ga, gb, gc, gd)) return false;
            if (ctx->debug_mode) printf("CODE GEN: %d, %d, %d, %d\n", ga, gb, gc, gd);
        }
    }
    else if (!ctx->in_data_section) { PICOCH_error_printf(&ctx->picoch_ctx, "Expected to be in .data or .text section\n"); return false; }
    ESASM_tokenize(ctx);
    return true;
}

static inline void ESASM_reset_scan_position(ESASM_Context* ctx) {
    ctx->picoch_ctx.current_cursor = (PICOCH_Cursor){0};
    ctx->picoch_ctx.previous_cursor = (PICOCH_Cursor){0};
    ctx->in_data_section = false;
    ctx->in_text_section = false;
}

ESASM_DEF bool ESASM_assemble(
    char* source_file_path, char* source, size_t source_length, 
    ESASM_Binary* binary, 
    bool debug_mode
) {
    binary->words = NULL;
    binary->count = 0;
    ESASM_Context ctx = {0};
    ctx.picoch_ctx.error_file                = stderr;
    ctx.picoch_ctx.source.file_path          = source_file_path;
    ctx.picoch_ctx.source.text               = source;
    ctx.picoch_ctx.source.length             = source_length;
    ctx.picoch_ctx.keyword_match_table       = ESASM_keyword_match_table;
    ctx.picoch_ctx.keyword_match_table_count = sizeof(ESASM_keyword_match_table) / sizeof(ESASM_keyword_match_table[0]);
    ctx.picoch_ctx.symbol_match_table        = ESASM_symbol_match_table;
    ctx.picoch_ctx.symbol_match_table_count  = sizeof(ESASM_symbol_match_table) / sizeof(ESASM_symbol_match_table[0]);
    ctx.debug_mode = debug_mode;

    bool ok = true;
    
    if (ctx.debug_mode) printf("%s\n", ctx.picoch_ctx.source.text);
    if (!ESASM_binary_add_header(&ctx)) { ok = false; goto cleanup; }

    if (ctx.debug_mode) printf("===========FIRST PASS (data section and number collection)===========\n");
    ESASM_reset_scan_position(&ctx);
    ESASM_tokenize(&ctx);
    while (ctx.token != ESASM_TOKEN_EOS) { if (!ESASM_first_pass(&ctx)) { ok = false; goto cleanup; } }

    if (ctx.debug_mode) printf("===========SECOND PASS (label collection)===========\n");
    ESASM_reset_scan_position(&ctx);
    ESASM_tokenize(&ctx);
    while (ctx.token != ESASM_TOKEN_EOS) { if (!ESASM_second_pass(&ctx)) { ok = false; goto cleanup; } }

    if (ctx.debug_mode) printf("===========THIRD PASS (syntax check and code gen)===========\n");
    ESASM_reset_scan_position(&ctx);
    ESASM_tokenize(&ctx);
    while (ctx.token != ESASM_TOKEN_EOS) { if (!ESASM_third_pass(&ctx)) { ok = false; goto cleanup; } }

    if (ctx.debug_mode) printf("==================================================\n");
    if (ctx.debug_mode) ESASM_print_state(&ctx);
    if (ctx.debug_mode) printf("%zu\n", ctx.binary_idx);

cleanup:
    PICOCH_symbol_table_free(&ctx.variable_table);
    PICOCH_symbol_table_free(&ctx.label_table);
    PICOCH_symbol_table_free(&ctx.vaddress_table);
    PICOCH_symbol_table_free(&ctx.laddress_table);
    if (ok) { binary->words = ctx.binary; binary->count = ctx.binary_idx; }
    else PICOCH_FREE(ctx.binary);
    return ok;
}

ESASM_DEF void ESASM_binary_free(ESASM_Binary* binary) {
    PICOCH_FREE(binary->words);
    binary->words = NULL;
    binary->count = 0;
}

#endif // ESASM_IMPLEMENTATION

#endif // ESASM_H_
