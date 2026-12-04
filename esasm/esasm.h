#ifndef ESASM_H_
#define ESASM_H_

#ifndef ESASM_DEF
#define ESASM_DEF static inline
#endif

#ifdef ESASM_IMPLEMENTATION
#define PICOCH_IMPLEMENTATION
#endif

#ifndef ESASM_REALLOC 
#define ESASM_REALLOC realloc
#endif
#ifndef ESASM_FREE 
#define ESASM_FREE free
#endif

#define PICOCH_REALLOC ESASM_REALLOC
#define PICOCH_FREE ESASM_FREE

#include "picoch.h"
#include "../es.h"

typedef enum {
    ESASM_TOKEN__BEGIN_INSTRUCTION = 0,
    ESASM_TOKEN_INSTRUCTION_SBL,
    ESASM_TOKEN_INSTRUCTION_ZER, ESASM_TOKEN_INSTRUCTION_INC, ESASM_TOKEN_INSTRUCTION_DEC,
    ESASM_TOKEN_INSTRUCTION_NEG, ESASM_TOKEN_INSTRUCTION_ABS, ESASM_TOKEN_INSTRUCTION_ADD, ESASM_TOKEN_INSTRUCTION_SUB, ESASM_TOKEN_INSTRUCTION_MUL, ESASM_TOKEN_INSTRUCTION_DIV, ESASM_TOKEN_INSTRUCTION_MOD, ESASM_TOKEN_INSTRUCTION_MIN, ESASM_TOKEN_INSTRUCTION_MAX,
    ESASM_TOKEN_INSTRUCTION_NOT, ESASM_TOKEN_INSTRUCTION_AND, ESASM_TOKEN_INSTRUCTION_LOR, ESASM_TOKEN_INSTRUCTION_XOR, ESASM_TOKEN_INSTRUCTION_SHL, ESASM_TOKEN_INSTRUCTION_SHR,
    ESASM_TOKEN_INSTRUCTION_JMP, ESASM_TOKEN_INSTRUCTION_JLT, ESASM_TOKEN_INSTRUCTION_JLE, ESASM_TOKEN_INSTRUCTION_JEQ, ESASM_TOKEN_INSTRUCTION_JNE, ESASM_TOKEN_INSTRUCTION_JGE, ESASM_TOKEN_INSTRUCTION_JGT,
    ESASM_TOKEN_INSTRUCTION_LTZ, ESASM_TOKEN_INSTRUCTION_LEZ, ESASM_TOKEN_INSTRUCTION_EQZ, ESASM_TOKEN_INSTRUCTION_GEZ, ESASM_TOKEN_INSTRUCTION_GTZ,
    ESASM_TOKEN_INSTRUCTION_SJP, ESASM_TOKEN_INSTRUCTION_LJP, ESASM_TOKEN_INSTRUCTION_CAL, ESASM_TOKEN_INSTRUCTION_MOV, ESASM_TOKEN_INSTRUCTION_SWP, ESASM_TOKEN_INSTRUCTION_ADR, ESASM_TOKEN_INSTRUCTION_DRD, ESASM_TOKEN_INSTRUCTION_DWT, ESASM_TOKEN_INSTRUCTION_LDX, ESASM_TOKEN_INSTRUCTION_STX,
    ESASM_TOKEN_INSTRUCTION_ISP, ESASM_TOKEN_INSTRUCTION_OSP, ESASM_TOKEN_INSTRUCTION_IVP, ESASM_TOKEN_INSTRUCTION_OVP, ESASM_TOKEN_INSTRUCTION_HLT,
    ESASM_TOKEN__END_INSTRUCTION,
    ESASM_TOKEN_KEYWORD_DATA_SECTION,
    ESASM_TOKEN_KEYWORD_VARIABLE, ESASM_TOKEN_KEYWORD_ARRAY, ESASM_TOKEN_KEYWORD_ALLOCATE, ESASM_TOKEN_KEYWORD_DECLARE, ESASM_TOKEN_KEYWORD_PORT,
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
    ESASM_INSTRUCTION_SYNTAX_LABEL_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_LADDRESS_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_VADDRESS_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_IMMEDIATEPORT_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_IMMEDIATEPORT,
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_NUMBERVARIABLE_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_NUMBERVARIABLE_LABEL,
    ESASM_INSTRUCTION_SYNTAX_VARIABLE_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_VARIABLE_NUMBERVARIABLE_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_VARIABLE_NUMBERVARIABLE,
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_NUMBERVARIABLE_VARIABLE_LABEL,
} ESASM_InstructionSyntax;

typedef enum {
    ESASM_OPERAND_I = 256, ESASM_OPERAND_E, 
    ESASM_OPERAND_A, ESASM_OPERAND_B, ESASM_OPERAND_C, ESASM_OPERAND_D, 
    ESASM_OPERAND_Z, ESASM_OPERAND_M, ESASM_OPERAND_O, ESASM_OPERAND_W,
    ESASM_OPERAND_P, ESASM_OPERAND_Q, ESASM_OPERAND_R, ESASM_OPERAND_S, ESASM_OPERAND_T, ESASM_OPERAND_U, 
    ESASM_OPERAND_N, 
} ESASM_Operand;

typedef struct {
    ES_UWORD a, b, c, d;
} ESASM_CodeGeneration;

typedef struct {
    ES_UWORD* words;
    size_t count;
    size_t capacity;
} ESASM_Binary;

typedef struct {
    PICOCH_Context picoch_ctx;

    PICOCH_SymbolTable variable_table;
    PICOCH_SymbolTable label_table;
    PICOCH_SymbolTable vaddress_table;
    PICOCH_SymbolTable laddress_table;
    PICOCH_SymbolTable port_table;

    ESASM_Binary binary;

    ESASM_Token token;
    PICOCH_StringView token_string_view;
    bool token_number_signed;
    size_t token_number;

    bool debug_mode;
    bool in_data_section;
    bool in_text_section;

    size_t code_generation_offset;
} ESASM_Context;

#define ESASM_INSTRUCTION_WORDS 4
#define ESASM_HEADER_WORDS 14
#define ESASM_ENTRY_WORD 3 
#define ESASM_OPERAND_Z_ADDR 4
#define ESASM_OPERAND_M_ADDR 5
#define ESASM_OPERAND_O_ADDR 6
#define ESASM_OPERAND_W_ADDR 7
#define ESASM_OPERAND_P_ADDR 8
#define ESASM_OPERAND_Q_ADDR 9
#define ESASM_OPERAND_R_ADDR 10
#define ESASM_OPERAND_S_ADDR 11
#define ESASM_OPERAND_T_ADDR 12
#define ESASM_OPERAND_U_ADDR 13
#define ESASM_OPERAND_N_ADDR ES_SENTINEL

ESASM_DEF bool ESASM_assemble(char* source_file_path, char* source, size_t source_length, ESASM_Binary* binary, bool debug_mode);
ESASM_DEF void ESASM_binary_free(ESASM_Binary* binary);

#ifdef ESASM_IMPLEMENTATION

static char** ESASM_token_type_names = (char*[]) {
    "",
    "\'sbl\'",
    "\'zer\'", "\'inc\'", "\'dec\'",
    "\'neg\'", "\'abs\'", "\'add\'", "\'sub\'", "\'mul\'", "\'div\'", "\'mod\'", "\'min\'", "\'max\'",
    "\'not\'", "\'and\'", "\'lor\'", "\'xor\'", "\'shl\'", "\'shr\'",
    "\'jmp\'", "\'jlt\'", "\'jle\'", "\'jeq\'", "\'jne\'", "\'jge\'", "\'jgt\'",
    "\'ltz\'", "\'lez\'", "\'eqz\'", "\'gez\'", "\'gtz\'",
    "\'sjp\'", "\'ljp\'", "\'cal\'", "\'mov\'", "\'swp\'", "\'adr\'", "\'drd\'", "\'dwt\'", "\'ldx\'", "\'stx\'",
    "\'isp\'", "\'osp\'", "\'ivp\'", "\'ovp\'", "\'hlt\'",
    "",
    "\'.data\'",
    "\'var\'", "\'arr\'", "\'alloc\'", "\'decl\'", "\'port\'",
    "\',\'", "\'-\'", "\'@\'", "\'$\'", "\';\'",
    "\'.text\'",
    "label declaration \'$\'", "label usage \'@\'",
    "identifier", "number", "UNKNOWN", "END OF SOURCE",
};

static PICOCH_Match ESASM_keyword_match_table[] = {
    {"sbl", ESASM_TOKEN_INSTRUCTION_SBL},
    {"zer", ESASM_TOKEN_INSTRUCTION_ZER}, {"inc", ESASM_TOKEN_INSTRUCTION_INC}, {"dec", ESASM_TOKEN_INSTRUCTION_DEC},
    {"neg", ESASM_TOKEN_INSTRUCTION_NEG}, {"abs", ESASM_TOKEN_INSTRUCTION_ABS}, {"add", ESASM_TOKEN_INSTRUCTION_ADD}, {"sub", ESASM_TOKEN_INSTRUCTION_SUB}, {"mul", ESASM_TOKEN_INSTRUCTION_MUL}, {"div", ESASM_TOKEN_INSTRUCTION_DIV}, {"mod", ESASM_TOKEN_INSTRUCTION_MOD}, {"min", ESASM_TOKEN_INSTRUCTION_MIN}, {"max", ESASM_TOKEN_INSTRUCTION_MAX},
    {"not", ESASM_TOKEN_INSTRUCTION_NOT}, {"and", ESASM_TOKEN_INSTRUCTION_AND}, {"lor", ESASM_TOKEN_INSTRUCTION_LOR}, {"xor", ESASM_TOKEN_INSTRUCTION_XOR}, {"shl", ESASM_TOKEN_INSTRUCTION_SHL}, {"shr", ESASM_TOKEN_INSTRUCTION_SHR},
    {"jmp", ESASM_TOKEN_INSTRUCTION_JMP}, {"jlt", ESASM_TOKEN_INSTRUCTION_JLT}, {"jle", ESASM_TOKEN_INSTRUCTION_JLE}, {"jeq", ESASM_TOKEN_INSTRUCTION_JEQ}, {"jne", ESASM_TOKEN_INSTRUCTION_JNE}, {"jge", ESASM_TOKEN_INSTRUCTION_JGE}, {"jgt", ESASM_TOKEN_INSTRUCTION_JGT},
    {"ltz", ESASM_TOKEN_INSTRUCTION_LTZ}, {"lez", ESASM_TOKEN_INSTRUCTION_LEZ}, {"eqz", ESASM_TOKEN_INSTRUCTION_EQZ}, {"gez", ESASM_TOKEN_INSTRUCTION_GEZ}, {"gtz", ESASM_TOKEN_INSTRUCTION_GTZ},
    {"sjp", ESASM_TOKEN_INSTRUCTION_SJP}, {"ljp", ESASM_TOKEN_INSTRUCTION_LJP}, {"cal", ESASM_TOKEN_INSTRUCTION_CAL}, {"mov", ESASM_TOKEN_INSTRUCTION_MOV}, {"swp", ESASM_TOKEN_INSTRUCTION_SWP}, {"adr", ESASM_TOKEN_INSTRUCTION_ADR}, {"drd", ESASM_TOKEN_INSTRUCTION_DRD}, {"dwt", ESASM_TOKEN_INSTRUCTION_DWT}, {"ldx", ESASM_TOKEN_INSTRUCTION_LDX}, {"stx", ESASM_TOKEN_INSTRUCTION_STX},
    {"isp", ESASM_TOKEN_INSTRUCTION_ISP}, {"osp", ESASM_TOKEN_INSTRUCTION_OSP}, {"ivp", ESASM_TOKEN_INSTRUCTION_IVP}, {"ovp", ESASM_TOKEN_INSTRUCTION_OVP}, {"hlt", ESASM_TOKEN_INSTRUCTION_HLT}, 
    {".data", ESASM_TOKEN_KEYWORD_DATA_SECTION},
    {"var", ESASM_TOKEN_KEYWORD_VARIABLE}, {"arr", ESASM_TOKEN_KEYWORD_ARRAY}, {"alloc", ESASM_TOKEN_KEYWORD_ALLOCATE}, {"decl", ESASM_TOKEN_KEYWORD_DECLARE}, {"port", ESASM_TOKEN_KEYWORD_PORT},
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
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_NUMBERVARIABLE_VARIABLE_LABEL,
    ESASM_INSTRUCTION_SYNTAX_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_NUMBERVARIABLE_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_NUMBERVARIABLE_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_NUMBERVARIABLE_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_NUMBERVARIABLE_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_NUMBERVARIABLE_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_NUMBERVARIABLE_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_NUMBERVARIABLE_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_NUMBERVARIABLE_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_NUMBERVARIABLE_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_NUMBERVARIABLE_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_NUMBERVARIABLE_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_NUMBERVARIABLE_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_LABEL,
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_NUMBERVARIABLE_LABEL,
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_NUMBERVARIABLE_LABEL,
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_NUMBERVARIABLE_LABEL,
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_NUMBERVARIABLE_LABEL,
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_NUMBERVARIABLE_LABEL,
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_NUMBERVARIABLE_LABEL,
    ESASM_INSTRUCTION_SYNTAX_VARIABLE_LABEL,
    ESASM_INSTRUCTION_SYNTAX_VARIABLE_LABEL,
    ESASM_INSTRUCTION_SYNTAX_VARIABLE_LABEL,
    ESASM_INSTRUCTION_SYNTAX_VARIABLE_LABEL,
    ESASM_INSTRUCTION_SYNTAX_VARIABLE_LABEL,
    ESASM_INSTRUCTION_SYNTAX_LADDRESS_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_LABEL_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_VARIABLE_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_VADDRESS_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_VARIABLE_NUMBERVARIABLE_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_VARIABLE_NUMBERVARIABLE,
    ESASM_INSTRUCTION_SYNTAX_IMMEDIATEPORT_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_IMMEDIATEPORT,
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_VARIABLE,
    ESASM_INSTRUCTION_SYNTAX_NONE,
    0,
};

#define XA ESASM_OPERAND_A
#define XB ESASM_OPERAND_B
#define XC ESASM_OPERAND_C
#define XD ESASM_OPERAND_D
#define XZ ESASM_OPERAND_Z
#define XM ESASM_OPERAND_M
#define XO ESASM_OPERAND_O
#define XW ESASM_OPERAND_W
#define XP ESASM_OPERAND_P
#define XQ ESASM_OPERAND_Q
#define XR ESASM_OPERAND_R
#define XS ESASM_OPERAND_S
#define XT ESASM_OPERAND_T
#define XU ESASM_OPERAND_U
#define XN ESASM_OPERAND_N
#define XI ESASM_OPERAND_I
#define XE ESASM_OPERAND_E


static ESASM_CodeGeneration ESASM_sbl_code_generation[] = {{XA, XB, XC, XD}};   // the ES instruction itself: c = a - b ; if c <= 0 goto d
static ESASM_CodeGeneration ESASM_zer_code_generation[] = {{XZ, XZ, XA, XI}};      // a = 0
static ESASM_CodeGeneration ESASM_inc_code_generation[] = {{XA, XM, XA, XI}};      // a = a + 1
static ESASM_CodeGeneration ESASM_dec_code_generation[] = {{XA, XO, XA, XI}};      // a = a - 1
static ESASM_CodeGeneration ESASM_neg_code_generation[] = {{XZ, XA, XB, XI}};      // b = -a
static ESASM_CodeGeneration ESASM_abs_code_generation[] = {
    {XA, XZ, XB, 2},    //  0 b = a ; if a <= 0 goto 2
    {XZ, XZ, XZ, XE},   //  1 (a > 0) goto END
    {XZ, XB, XB, XI},   //  2 b = -b  (the most negative value stays itself)
};
static ESASM_CodeGeneration ESASM_add_code_generation[] = {{XZ, XB, XP, XI}, {XA, XP, XC, XI}};   // p = -b ; c = a - p
static ESASM_CodeGeneration ESASM_sub_code_generation[] = {{XA, XB, XC, XI}};      // c = a - b
static ESASM_CodeGeneration ESASM_mul_code_generation[] = {
    {XA, XZ, XQ, XI},       //  0 u = a
    {XZ, XB, XR, XI},       //  1 nb = -b
    {XZ, XZ, XC, XI},       //  2 c = 0
    {XW, XZ, XS, XI},       //  3 cnt = 1 - W
    {XQ, XZ, XP, 9},        //  4 if u <= 0 goto b1   (u > 0 : leading zero bits to skip)
    {XZ, XQ, XP, XI},       //  5 p = -u
    {XQ, XP, XQ, 8},        //  6 u = u + u ; if u <= 0 goto ex   (u <= 0 now : top bit of u is set)
    {XS, XM, XS, 5},        //  7 cnt++ ; always taken : goto sk   (one pass less for every leading zero bit of u)
    {XS, XM, XS, XI},       //  8 cnt++            (u <= 0 now)
    {XQ, XM, XP, 11},       //  9 u + 1 <= 0 (u <= 0 here) : top bit of u is set
    {XZ, XZ, XZ, 16},       // 10 top bit is clear
    {XC, XR, XC, XI},       // 11 c = c + b
    {XZ, XZ, XZ, 16},       // 12 goto sh
    {XZ, XC, XP, XI},       // 13 p = -c
    {XC, XP, XC, XI},       // 14 c = c + c
    {XQ, XZ, XP, 9},        // 15 if u <= 0 goto b1 (u > 0 : top bit is clear)
    {XZ, XQ, XP, XI},       // 16 p = -u
    {XQ, XP, XQ, XI},       // 17 u = u + u
    {XS, XM, XS, 13},       // 18 cnt++ ; if cnt <= 0 goto top
};
static ESASM_CodeGeneration ESASM_div_code_generation[] = {
    {XZ, XZ, XU, XI},       //  0 f = 0                 (f = 1 : the quotient is negative)
    {XB, XZ, XQ, 3},        //  1 dm = b ; if b <= 0 goto negb
    {XZ, XZ, XZ, 5},        //  2 b > 0
    {XZ, XQ, XQ, XI},       //  3 dm = -dm = |b|    (the most negative value stays itself)
    {XO, XZ, XU, XI},       //  4 f = 1
    {XA, XZ, XC, 7},        //  5 c = a ; if a <= 0 goto aneg
    {XZ, XZ, XZ, 9},        //  6 a > 0
    {XZ, XC, XC, XI},       //  7 c = -c = |a|      (the most negative value stays itself, as a bit pattern it is 2^(W-1))
    {XO, XU, XU, XI},       //  8 f = 1 - f
    {XM, XQ, XS, 14},       //  9 -1 - dm <= 0 : dm >= -1, b is not the most negative value : goto norm
    {XM, XC, XS, 13},       // 10 -1 - c <= 0 : a is not the most negative value : goto s2
    {XO, XZ, XC, XI},       // 11 c = 1
    {XZ, XZ, XZ, XE},       // 12 goto END
    {XZ, XZ, XC, XE},       // 13 c = 0 ; goto END
    {XZ, XQ, XR, XI},       // 14 ndm = -dm
    {XZ, XZ, XP, XI},       // 15 rn = 0             (rn = -remainder)
    {XW, XZ, XT, XI},       // 16 cnt = 1 - W
    {XC, XZ, XS, 22},       // 17 if u <= 0 goto b1   (u > 0 : leading zero bits to skip)
    {XZ, XC, XS, XI},       // 18 t = -u
    {XC, XS, XC, 21},       // 19 u = u + u ; if u <= 0 goto ex   (u <= 0 now : top bit of u is set)
    {XT, XM, XT, 18},       // 20 cnt++ ; always taken : goto sk   (one pass less for every leading zero bit of u)
    {XT, XM, XT, XI},       // 21 cnt++
    {XC, XM, XS, 24},       // 22 u + 1 <= 0 (u <= 0 here) : top bit of u is set
    {XZ, XZ, XZ, 29},       // 23 top bit is clear
    {XP, XO, XP, XI},       // 24 rn = rn - 1       (the bit goes into the remainder)
    {XZ, XZ, XZ, 29},       // 25 goto sh
    {XZ, XP, XS, XI},       // 26 t = -rn
    {XP, XS, XP, XI},       // 27 rn = rn + rn
    {XC, XZ, XS, 22},       // 28 if u <= 0 goto b1 (u > 0 : top bit is clear)
    {XZ, XC, XS, XI},       // 29 t = -u
    {XC, XS, XC, XI},       // 30 u = u + u
    {XP, XR, XP, 33},       // 31 rn = rn + dm ; if rn <= 0 goto sub   (exact because dm < 2^(W-1))
    {XP, XQ, XP, 34},       // 32 rn = rn - dm : undo, always taken since rn <= 0
    {XC, XM, XC, XI},       // 33 u = u + 1       (quotient bit)
    {XT, XM, XT, 26},       // 34 cnt++ ; if cnt <= 0 goto top
    {XU, XZ, XS, XE},       // 35 if f <= 0 goto END
    {XZ, XC, XC, XI},       // 36 c = -c
};
static ESASM_CodeGeneration ESASM_mod_code_generation[] = {
    {XZ, XZ, XU, XI},       //  0 f = 0                 (f = 1 : a is negative)
    {XB, XZ, XQ, 3},        //  1 dm = b ; if b <= 0 goto negb
    {XZ, XZ, XZ, 4},        //  2 b > 0
    {XZ, XQ, XQ, XI},       //  3 dm = -dm = |b|    (the most negative value stays itself)
    {XA, XZ, XC, 6},        //  4 c = a ; if a <= 0 goto aneg
    {XZ, XZ, XZ, 8},        //  5 a > 0
    {XZ, XC, XC, XI},       //  6 c = -c = |a|      (the most negative value stays itself, as a bit pattern it is 2^(W-1))
    {XO, XZ, XU, XI},       //  7 f = 1
    {XM, XQ, XS, 13},       //  8 -1 - dm <= 0 : dm >= -1, b is not the most negative value : goto norm
    {XM, XC, XS, 11},       //  9 -1 - c <= 0 : a is not the most negative value : goto s2
    {XZ, XZ, XC, XE},       // 10 c = 0 ; goto END
    {XU, XZ, XS, XE},       // 11 if f <= 0 goto END (c = a)
    {XZ, XC, XC, XE},       // 12 c = -c ; goto END
    {XZ, XQ, XR, XI},       // 13 ndm = -dm
    {XZ, XZ, XP, XI},       // 14 rn = 0             (rn = -remainder)
    {XW, XZ, XT, XI},       // 15 cnt = 1 - W
    {XC, XZ, XS, 21},       // 16 if u <= 0 goto b1   (u > 0 : leading zero bits to skip)
    {XZ, XC, XS, XI},       // 17 t = -u
    {XC, XS, XC, 20},       // 18 u = u + u ; if u <= 0 goto ex   (u <= 0 now : top bit of u is set)
    {XT, XM, XT, 17},       // 19 cnt++ ; always taken : goto sk   (one pass less for every leading zero bit of u)
    {XT, XM, XT, XI},       // 20 cnt++
    {XC, XM, XS, 23},       // 21 u + 1 <= 0 (u <= 0 here) : top bit of u is set
    {XZ, XZ, XZ, 28},       // 22 top bit is clear
    {XP, XO, XP, XI},       // 23 rn = rn - 1       (the bit goes into the remainder)
    {XZ, XZ, XZ, 28},       // 24 goto sh
    {XZ, XP, XS, XI},       // 25 t = -rn
    {XP, XS, XP, XI},       // 26 rn = rn + rn
    {XC, XZ, XS, 21},       // 27 if u <= 0 goto b1 (u > 0 : top bit is clear)
    {XZ, XC, XS, XI},       // 28 t = -u
    {XC, XS, XC, XI},       // 29 u = u + u
    {XP, XR, XP, 32},       // 30 rn = rn + dm ; if rn <= 0 goto cnt   (exact because dm < 2^(W-1))
    {XP, XQ, XP, XI},       // 31 rn = rn - dm : undo
    {XT, XM, XT, 25},       // 32 cnt++ ; if cnt <= 0 goto top
    {XU, XZ, XS, 35},       // 33 if f <= 0 goto pos
    {XP, XZ, XC, XE},       // 34 c = rn ; goto END
    {XZ, XP, XC, XI},       // 35 c = -rn
};
#define ESASM_LE_ROWS(X, Y, T, F) \
    {XM, X,  XQ, 8},    /*  0 q = -1 - x ; if x >= -1 goto 8                             */ \
    {XM, Y,  XQ, T},    /*  1 q = -1 - y ; if y >= -1 : x <= -2 < y                      */ \
    {X,  Y,  XQ, T},    /*  2 both <= -2 : x - y cannot overflow                         */ \
    {XZ, XZ, XZ, F},    /*  3 x > y                                                      */ \
    {XO, X,  XQ, F},    /*  4 q = 1 - x ; if x >= 1 : x > y because y <= 0               */ \
    {Y,  XM, XQ, XI},   /*  5 q = y + 1                                                  */ \
    {XQ, X,  XR, F},    /*  6 r = (y + 1) - x ; x is -1 or 0 here, no overflow : x > y   */ \
    {XZ, XZ, XZ, T},    /*  7 x <= y                                                     */ \
    {Y,  XZ, XQ, 4},    /*  8 q = y ; if y <= 0 goto 4                                   */ \
    {X,  Y,  XQ, T},    /*  9 x >= -1 and y >= 1 : x - y cannot overflow                 */

static ESASM_CodeGeneration ESASM_min_code_generation[] = {
    ESASM_LE_ROWS(XA, XB, 12, 10)
    {XB, XZ, XC, XI},   // 10 c = b              (a > b, also reached by falling off the end of the rows above)
    {XZ, XZ, XZ, XE},   // 11 goto END
    {XA, XZ, XC, XI},   // 12 c = a
};
static ESASM_CodeGeneration ESASM_max_code_generation[] = {
    ESASM_LE_ROWS(XA, XB, 12, 10)
    {XA, XZ, XC, XI},   // 10 c = a              (a > b, also reached by falling off the end of the rows above)
    {XZ, XZ, XZ, XE},   // 11 goto END
    {XB, XZ, XC, XI},   // 12 c = b
};
static ESASM_CodeGeneration ESASM_not_code_generation[] = {{XM, XA, XB, XI}};      // b = -1 - a
static ESASM_CodeGeneration ESASM_and_code_generation[] = {
    {XA, XZ, XQ, XI},       //  0 u = a
    {XB, XZ, XR, XI},       //  1 v = b
    {XZ, XZ, XC, XI},       //  2 c = 0
    {XW, XZ, XS, 12},       //  3 cnt = 1 - W ; always taken : goto top
    {XQ, XM, XP, 6},        //  4 u + 1 <= 0 (u <= 0 here) : top bit of u is set
    {XZ, XZ, XZ, 15},       //  5 u == 0 : top bit of u is clear
    {XR, XZ, XP, 8},        //  6 if v <= 0 goto b1 (v > 0 : top bit of v is clear)
    {XZ, XZ, XZ, 15},       //  7 goto sh
    {XR, XM, XP, 10},       //  8 v + 1 <= 0 (v <= 0 here) : top bit of v is set
    {XZ, XZ, XZ, 15},       //  9 v == 0 : top bit of v is clear
    {XC, XM, XC, XI},       // 10 c = c + 1       (both top bits are set)
    {XZ, XZ, XZ, 15},       // 11 goto sh
    {XZ, XC, XP, XI},       // 12 p = -c
    {XC, XP, XC, XI},       // 13 c = c + c
    {XQ, XZ, XP, 4},        // 14 if u <= 0 goto a1 (u > 0 : top bit of u is clear)
    {XZ, XQ, XP, XI},       // 15 p = -u
    {XQ, XP, XQ, XI},       // 16 u = u + u
    {XZ, XR, XP, XI},       // 17 p = -v
    {XR, XP, XR, XI},       // 18 v = v + v
    {XS, XM, XS, 12},       // 19 cnt++ ; if cnt <= 0 goto top
};
static ESASM_CodeGeneration ESASM_lor_code_generation[] = {
    {XA, XZ, XQ, XI},       //  0 u = a
    {XB, XZ, XR, XI},       //  1 v = b
    {XZ, XZ, XC, XI},       //  2 c = 0
    {XW, XZ, XS, XI},       //  3 cnt = 1 - W
    {XZ, XC, XP, XI},       //  4 p = -c
    {XC, XP, XC, XI},       //  5 c = c + c
    {XQ, XZ, XP, 11},       //  6 if u <= 0 goto a1 (u > 0 : top bit of u is clear)
    {XR, XZ, XP, 9},        //  7 if v <= 0 goto b1 (v > 0 : top bit of v is clear too)
    {XZ, XZ, XZ, 14},       //  8 goto sh
    {XR, XM, XP, 13},       //  9 v + 1 <= 0 (v <= 0 here) : top bit of v is set
    {XZ, XZ, XZ, 14},       // 10 v == 0 : top bit of v is clear too
    {XQ, XM, XP, 13},       // 11 u + 1 <= 0 (u <= 0 here) : top bit of u is set
    {XZ, XZ, XZ, 7},        // 12 u == 0 : top bit of u is clear
    {XC, XM, XC, XI},       // 13 c = c + 1
    {XZ, XQ, XP, XI},       // 14 p = -u
    {XQ, XP, XQ, XI},       // 15 u = u + u
    {XZ, XR, XP, XI},       // 16 p = -v
    {XR, XP, XR, XI},       // 17 v = v + v
    {XS, XM, XS, 4},        // 18 cnt++ ; if cnt <= 0 goto top
};
static ESASM_CodeGeneration ESASM_xor_code_generation[] = {
    {XA, XZ, XQ, XI},       //  0 u = a
    {XB, XZ, XR, XI},       //  1 v = b
    {XZ, XZ, XC, XI},       //  2 c = 0
    {XW, XZ, XS, XI},       //  3 cnt = 1 - W
    {XZ, XC, XP, XI},       //  4 p = -c
    {XC, XP, XC, XI},       //  5 c = c + c
    {XQ, XZ, XP, 11},       //  6 if u <= 0 goto a1 (u > 0 : top bit of u is clear)
    {XR, XZ, XP, 9},        //  7 if v <= 0 goto b1 (v > 0 : top bit of v is clear too)
    {XZ, XZ, XZ, 17},       //  8 goto sh
    {XR, XM, XP, 16},       //  9 v + 1 <= 0 (v <= 0 here) : only the top bit of v is set
    {XZ, XZ, XZ, 17},       // 10 v == 0 : top bit of v is clear too
    {XQ, XM, XP, 13},       // 11 u + 1 <= 0 (u <= 0 here) : top bit of u is set
    {XZ, XZ, XZ, 7},        // 12 u == 0 : top bit of u is clear
    {XR, XZ, XP, 15},       // 13 if v <= 0 goto as1 (v > 0 : top bit of v is clear)
    {XZ, XZ, XZ, 16},       // 14 only the top bit of u is set
    {XR, XM, XP, 17},       // 15 v + 1 <= 0 (v <= 0 here) : both top bits are set
    {XC, XM, XC, XI},       // 16 c = c + 1
    {XZ, XQ, XP, XI},       // 17 p = -u
    {XQ, XP, XQ, XI},       // 18 u = u + u
    {XZ, XR, XP, XI},       // 19 p = -v
    {XR, XP, XR, XI},       // 20 v = v + v
    {XS, XM, XS, 4},        // 21 cnt++ ; if cnt <= 0 goto top
};
static ESASM_CodeGeneration ESASM_shl_code_generation[] = {
    {XZ, XB, XT, XI},       //  0 t = -n
    {XA, XZ, XC, XI},       //  1 c = a
    {XZ, XT, XP, XE},       //  2 p = n ; if n <= 0 goto END   (c = a)
    {XW, XT, XP, 5},        //  3 p = 1 - W + n ; if n < W goto prep
    {XZ, XZ, XC, XE},       //  4 c = 0 ; goto END   (n >= W : every bit is shifted out)
    {XT, XM, XT, XI},       //  5 cnt = 1 - n
    {XZ, XC, XP, XI},       //  6 p = -c
    {XC, XP, XC, XI},       //  7 c = c + c
    {XT, XM, XT, 6},        //  8 cnt++ ; if cnt <= 0 goto top
};
static ESASM_CodeGeneration ESASM_shr_code_generation[] = {
    {XZ, XB, XT, XI},       //  0 t = -n
    {XA, XZ, XC, XI},       //  1 c = a
    {XZ, XT, XP, XE},       //  2 p = n ; if n <= 0 goto END   (c = a)
    {XW, XT, XT, 5},        //  3 cnt = 1 - W + n ; if n < W goto L
    {XZ, XZ, XC, XE},       //  4 c = 0 ; goto END   (n >= W : every bit is shifted out)
    {XA, XZ, XQ, XI},       //  5 u = a
    {XZ, XZ, XR, 10},       //  6 nc = 0 ; always taken : goto top      (nc = -c, the W - n top bits of a)
    {XQ, XM, XP, 9},        //  7 u + 1 <= 0 (u <= 0 here) : top bit of u is set
    {XZ, XZ, XZ, 13},       //  8 u == 0 : top bit of u is clear
    {XR, XO, XR, 13},       //  9 nc = nc - 1 ; always taken : goto sh
    {XZ, XR, XP, XI},       // 10 p = -nc
    {XR, XP, XR, XI},       // 11 nc = nc + nc
    {XQ, XZ, XP, 7},        // 12 if u <= 0 goto b1 (u > 0 : top bit of u is clear)
    {XZ, XQ, XP, XI},       // 13 p = -u
    {XQ, XP, XQ, XI},       // 14 u = u + u
    {XT, XM, XT, 10},       // 15 cnt++ ; if cnt <= 0 goto top
    {XZ, XR, XC, XI},       // 16 c = -nc
};
static ESASM_CodeGeneration ESASM_jmp_code_generation[] = {{XZ, XZ, XZ, XA}};   // z = 0 - 0 : always taken, z stays 0
static ESASM_CodeGeneration ESASM_jlt_code_generation[] = {ESASM_LE_ROWS(XB, XA, XE, XC) {XZ, XZ, XZ, XC}};   // a < b  : not (b <= a)
static ESASM_CodeGeneration ESASM_jle_code_generation[] = {ESASM_LE_ROWS(XA, XB, XC, XE)};                    // a <= b
static ESASM_CodeGeneration ESASM_jeq_code_generation[] = {
    {XA, XB, XP, XI},   //  0 p = a - b          (a - b wraps to 0 only when a == b)
    {XO, XP, XQ, XE},   //  1 1 - p <= 0 : p >= 1 or p wrapped from a large difference : a != b
    {XZ, XP, XQ, XC},   //  2 -p <= 0 : p == 0 here, everything else was filtered out above
};
static ESASM_CodeGeneration ESASM_jne_code_generation[] = {
    {XA, XB, XP, 2},    //  0 p = a - b ; if p <= 0 goto 2
    {XZ, XZ, XZ, XC},   //  1 p > 0 : a != b
    {XP, XM, XQ, XC},   //  2 p + 1 <= 0 (exact because p <= 0) : p < 0 : a != b
};
static ESASM_CodeGeneration ESASM_jge_code_generation[] = {ESASM_LE_ROWS(XB, XA, XC, XE)};                    // a >= b : b <= a
static ESASM_CodeGeneration ESASM_jgt_code_generation[] = {ESASM_LE_ROWS(XA, XB, XE, XC) {XZ, XZ, XZ, XC}};   // a > b  : not (a <= b)

static ESASM_CodeGeneration ESASM_lez_code_generation[] = {{XA, XZ, XP, XB}};
static ESASM_CodeGeneration ESASM_ltz_code_generation[] = {
    {XA, XZ, XP, 2},    // a <= 0 : test further
    {XZ, XZ, XZ, XE},   // a > 0  : skip
    {XA, XM, XP, XB},   // a + 1 <= 0 (exact because a <= 0 here)
};
static ESASM_CodeGeneration ESASM_eqz_code_generation[] = {
    {XO, XA, XP, XE},   // 1-a <= 0 (a > 0): skip
    {XZ, XA, XP, XB},   // -a <= 0 (a >= 0), and a <= 0 already known -> a == 0 -> jump. Otherwise falls through to the end.
};
static ESASM_CodeGeneration ESASM_gez_code_generation[] = {
    {XM, XA, XP, 2},    // -1 - a <= 0 (a >= -1, never overflows) : test further
    {XZ, XZ, XZ, XE},   // a <= -2 : skip
    {XZ, XA, XP, XB},   // -a <= 0 (exact because a >= -1 here)
};
static ESASM_CodeGeneration ESASM_gtz_code_generation[] = {
    {XA, XZ, XP, XE},   // a <= 0 : skip
    {XZ, XZ, XZ, XB},   // a > 0  : jump
};
static ESASM_CodeGeneration ESASM_sjp_code_generation[] = {{XA, XZ, XB, XI}};
static ESASM_CodeGeneration ESASM_ljp_code_generation[] = {{XA, XZ, 7, XI}, {XZ, XZ, XZ, 0}};   // patch d of instr 1
static ESASM_CodeGeneration ESASM_cal_code_generation[] = {   // cal @f r : r = the end of the macro (the return address) ; goto f
    {4,  XZ, XB, XI},   //  0 r = mem[word 4] = E (a of instr 1); either way on to instr 1
    {XE, XE, XZ, XA},   //  1 z = mem[E] - mem[E] = 0: always taken
};
static ESASM_CodeGeneration ESASM_mov_code_generation[] = {{XA, XZ, XB, XI}};
static ESASM_CodeGeneration ESASM_swp_code_generation[] = {{XA, XZ, XP, XI}, {XB, XZ, XA, XI}, {XP, XZ, XB, XI}};   // p = a ; a = b ; b = p
static ESASM_CodeGeneration ESASM_adr_code_generation[] = {{XA, XZ, XB, XI}};
static ESASM_CodeGeneration ESASM_drd_code_generation[] = {{XA, XZ, 4, XI}, {0, XZ, XB, XI}};   // patch a of instr 1
static ESASM_CodeGeneration ESASM_dwt_code_generation[] = {{XB, XZ, 6, XI}, {XA, XZ, 0, XI}};   // patch c of instr 1
static ESASM_CodeGeneration ESASM_ldx_code_generation[] = {                       // ldx base index dst : dst = mem[mem[base] + index]
    {XZ, XB, XP, XI},   //  0 p = -index
    {XA, XP, XQ, XI},   //  1 q = base - p = base + index
    {XQ, XZ, 12, XI},   //  2 patch a of instr 3
    {0,  XZ, XC, XI},   //  3 dst = mem[q]
};
static ESASM_CodeGeneration ESASM_stx_code_generation[] = {                       // stx src base index : mem[mem[base] + index] = src
    {XZ, XC, XP, XI},   //  0 p = -index
    {XB, XP, XQ, XI},   //  1 q = base - p = base + index
    {XQ, XZ, 14, XI},   //  2 patch c of instr 3
    {XA, XZ, 0,  XI},   //  3 mem[q] = src
};
static ESASM_CodeGeneration ESASM_isp_code_generation[] = {{XN, XA, XB, XI}};   // isp port dst     : dst = in(port)         port is a literal
static ESASM_CodeGeneration ESASM_osp_code_generation[] = {{XA, XN, XB, XI}};   // osp src port     : out(port, src)         port is a literal
static ESASM_CodeGeneration ESASM_ivp_code_generation[] = {{XA, XZ, 5, XI}, {XN, 0, XB, XI}};   // ivp portvar dst : patch b of instr 1 with the port
static ESASM_CodeGeneration ESASM_ovp_code_generation[] = {{XB, XZ, 6, XI}, {XA, XN, 0, XI}};   // ovp src portvar : patch c of instr 1 with the port
static ESASM_CodeGeneration ESASM_hlt_code_generation[] = {{XZ, XZ, XZ, XN}};   // d == SENTINEL: halt

#undef XA
#undef XB
#undef XC
#undef XD
#undef XZ
#undef XM
#undef XO
#undef XW
#undef XP
#undef XQ
#undef XR
#undef XS
#undef XT
#undef XU
#undef XN
#undef XI
#undef XE
#undef ESASM_LE_ROWS

static ESASM_CodeGeneration* ESASM_instruction_code_generation[] = {
    0,
    ESASM_sbl_code_generation,
    ESASM_zer_code_generation,
    ESASM_inc_code_generation,
    ESASM_dec_code_generation,
    ESASM_neg_code_generation,
    ESASM_abs_code_generation,
    ESASM_add_code_generation,
    ESASM_sub_code_generation,
    ESASM_mul_code_generation,
    ESASM_div_code_generation,
    ESASM_mod_code_generation,
    ESASM_min_code_generation,
    ESASM_max_code_generation,
    ESASM_not_code_generation,
    ESASM_and_code_generation,
    ESASM_lor_code_generation,
    ESASM_xor_code_generation,
    ESASM_shl_code_generation,
    ESASM_shr_code_generation,
    ESASM_jmp_code_generation,
    ESASM_jlt_code_generation,
    ESASM_jle_code_generation,
    ESASM_jeq_code_generation,
    ESASM_jne_code_generation,
    ESASM_jge_code_generation,
    ESASM_jgt_code_generation,
    ESASM_ltz_code_generation,
    ESASM_lez_code_generation,
    ESASM_eqz_code_generation,
    ESASM_gez_code_generation,
    ESASM_gtz_code_generation,
    ESASM_sjp_code_generation,
    ESASM_ljp_code_generation,
    ESASM_cal_code_generation,
    ESASM_mov_code_generation,
    ESASM_swp_code_generation,
    ESASM_adr_code_generation,
    ESASM_drd_code_generation,
    ESASM_dwt_code_generation,
    ESASM_ldx_code_generation,
    ESASM_stx_code_generation,
    ESASM_isp_code_generation,
    ESASM_osp_code_generation,
    ESASM_ivp_code_generation,
    ESASM_ovp_code_generation,
    ESASM_hlt_code_generation,
    0,
};

static size_t ESASM_instruction_code_generation_sizes[] = {
    0,
    (sizeof(ESASM_sbl_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_zer_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_inc_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_dec_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_neg_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_abs_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_add_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_sub_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_mul_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_div_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_mod_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_min_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_max_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_not_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_and_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_lor_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_xor_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_shl_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_shr_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_jmp_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_jlt_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_jle_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_jeq_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_jne_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_jge_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_jgt_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_ltz_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_lez_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_eqz_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_gez_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_gtz_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_sjp_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_ljp_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_cal_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_mov_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_swp_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_adr_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_drd_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_dwt_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_ldx_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_stx_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_isp_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_osp_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_ivp_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_ovp_code_generation) / sizeof(ESASM_CodeGeneration)),
    (sizeof(ESASM_hlt_code_generation) / sizeof(ESASM_CodeGeneration)),
    0,
};

static inline bool ESASM_binary_push(ESASM_Context* ctx, ES_UWORD val) {
    if (ctx->binary.count >= ES_UWORD_MAX) { PICOCH_error_printf(&ctx->picoch_ctx, "Program does not fit in the address space"); return false; }
    if (ctx->binary.count >= ctx->binary.capacity) {
        size_t binary_capacity = ctx->binary.capacity ? ctx->binary.capacity * 2 : 1024;
        ES_UWORD* binary_words = (ES_UWORD*)ESASM_REALLOC(ctx->binary.words, binary_capacity * sizeof(ES_UWORD));
        if (!binary_words) { PICOCH_error_printf(&ctx->picoch_ctx, "Out of memory"); return false; }
        ctx->binary.words = binary_words;
        ctx->binary.capacity = binary_capacity;
    }
    ctx->binary.words[ctx->binary.count++] = val;
    return true;
}
static inline bool ESASM_binary_add_value(ESASM_Context* ctx, ES_UWORD value) {
    if (!ESASM_binary_push(ctx, value)) return false;
    ++ctx->binary.words[ESASM_ENTRY_WORD];
    return true;
}

static inline bool ESASM_symbol_set(ESASM_Context* ctx, PICOCH_SymbolTable* table, PICOCH_StringView identifier, size_t value) {
    if (!PICOCH_symbol_table_set(table, identifier, value)) { PICOCH_error_printf(&ctx->picoch_ctx, "Symbol table set failed"); return false; }
    return true;
}
static inline bool ESASM_binary_add_variable(ESASM_Context* ctx, PICOCH_StringView identifier, ES_UWORD value) {
    if (!ESASM_symbol_set(ctx, &ctx->variable_table, identifier, ctx->binary.count)) return false;
    if (!ESASM_binary_add_value(ctx, value)) return false;
    return true;
}
static inline bool ESASM_binary_add_array(ESASM_Context* ctx, PICOCH_StringView identifier) {
    if (!ESASM_symbol_set(ctx, &ctx->variable_table, identifier, ctx->binary.count)) return false;
    if (!ESASM_binary_add_value(ctx, (ES_UWORD)(ctx->binary.count + 1))) return false;
    return true;
}
static inline bool ESASM_binary_add_vaddress(ESASM_Context* ctx, PICOCH_StringView identifier, ES_UWORD value) {
    if (!ESASM_symbol_set(ctx, &ctx->vaddress_table, identifier, ctx->binary.count)) return false;
    if (!ESASM_binary_add_value(ctx, value)) return false;
    return true;
}
static inline bool ESASM_binary_add_laddress(ESASM_Context* ctx, PICOCH_StringView identifier, ES_UWORD value) {
    if (!ESASM_symbol_set(ctx, &ctx->laddress_table, identifier, ctx->binary.count)) return false;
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
        (ES_UWORD)(1 - ES_WORD_SIZE),   // W
        0, 0, 0, 0,    // P, Q, R, S
        0, 0,          // T, U
    };
    for (size_t i = 0; i < ESASM_HEADER_WORDS; ++i) if (!ESASM_binary_push(ctx, header[i])) return false;
    return true;
}

static inline void ESASM_print_state(ESASM_Context* ctx) {
    printf("variable_table: %zu\n{ ", ctx->variable_table.count);
    for (size_t i = 0; i < ctx->variable_table.count; ++i) printf(PICOCH_sv_FMT" : %zu, ", PICOCH_sv_ARG(ctx->variable_table.keys[i]), ctx->variable_table.values[i]);
    printf("}\n");
    printf("label_table: %zu\n{ ", ctx->label_table.count);
    for (size_t i = 0; i < ctx->label_table.count; ++i) printf(PICOCH_sv_FMT" : %zu, ", PICOCH_sv_ARG(ctx->label_table.keys[i]), ctx->label_table.values[i]);
    printf("}\n");
    printf("vaddress_table: %zu\n{ ", ctx->vaddress_table.count);
    for (size_t i = 0; i < ctx->vaddress_table.count; ++i) printf(PICOCH_sv_FMT" : %zu, ", PICOCH_sv_ARG(ctx->vaddress_table.keys[i]), ctx->vaddress_table.values[i]);
    printf("}\n");
    printf("laddress_table: %zu\n{ ", ctx->laddress_table.count);
    for (size_t i = 0; i < ctx->laddress_table.count; ++i) printf(PICOCH_sv_FMT" : %zu, ", PICOCH_sv_ARG(ctx->laddress_table.keys[i]), ctx->laddress_table.values[i]);
    printf("}\n");
    size_t i = 0;
    size_t same_counter = 0;
    size_t operand_counter = 0;
    size_t text_section_start = ctx->binary.words[3];
    printf("binary: \n{\n");
    if (ctx->binary.count >= ESASM_HEADER_WORDS) while (i < ESASM_HEADER_WORDS) { printf("[%zu] %"ES_UWORD_FMT", ", i, ctx->binary.words[i]); ++i; }
    printf("\n");
    while (i < ctx->binary.count && i < text_section_start) {
        if (i != 0 && ctx->binary.words[i] == ctx->binary.words[i - 1]) { ++same_counter; ++i; continue; }
        else if (same_counter > 0) { printf("...(%zu), ", same_counter); same_counter = 0; }
        printf("[%zu] %"ES_UWORD_FMT", ", i, ctx->binary.words[i]);
        ++i;
    }
    if (same_counter > 0) printf("...(%zu), ", same_counter);
    while (i < ctx->binary.count) {
        if (operand_counter == 0) { printf("\n[%zu] ", i); }
        printf("%"ES_UWORD_FMT", ", ctx->binary.words[i]);
        ++i; ++operand_counter; operand_counter %= 4;
    }
    printf("\n}\nbinary words: %zu (header: %d, data: %zu, instructions: %zu)\n", ctx->binary.count, ESASM_HEADER_WORDS, text_section_start - ESASM_HEADER_WORDS, ctx->binary.count - text_section_start);
}

static inline bool ESASM_tokenize(ESASM_Context* ctx) {
    while (true) {
        PICOCH_skip_until_non_whitespace(&ctx->picoch_ctx);
        PICOCH_Mark token_start = PICOCH_mark_cursor(&ctx->picoch_ctx);
        if (!PICOCH_tokenize(&ctx->picoch_ctx)) {
            ctx->token = ESASM_TOKEN_UNKNOWN;
            ctx->token_number_signed = false;
            ctx->token_number = 0;
            ctx->token_string_view = (PICOCH_StringView){0};
            PICOCH_error_printf(&ctx->picoch_ctx, "Unknown token \'"PICOCH_sv_FMT"\'", PICOCH_sv_ARG(ctx->picoch_ctx.token.string_view));
            return false;
        }
        if (!(ctx->picoch_ctx.token.type == PICOCH_TOKEN_TYPE_MATCH && ctx->picoch_ctx.token.match == ESASM_TOKEN_SYM_SEMICOLON)) break;
        PICOCH_rewind_cursor(&ctx->picoch_ctx, token_start);
        PICOCH_skip_until_newline(&ctx->picoch_ctx);
    }
    if (ctx->picoch_ctx.token.type == PICOCH_TOKEN_TYPE_EOS) ctx->token = ESASM_TOKEN_EOS;
    else if (ctx->picoch_ctx.token.type == PICOCH_TOKEN_TYPE_IDENTIFIER) {
        ctx->token = ESASM_TOKEN_IDENTIFIER;
        ctx->token_number_signed = false;
        ctx->token_number = 0;
        ctx->token_string_view = ctx->picoch_ctx.token.string_view;
    }
    else if (ctx->picoch_ctx.token.type == PICOCH_TOKEN_TYPE_NUMBER) {
        ctx->token = ESASM_TOKEN_NUMBER;
        ctx->token_number_signed = false;
        ctx->token_number = ctx->picoch_ctx.token.number;
        ctx->token_string_view = ctx->picoch_ctx.token.string_view;
    }
    else if (ctx->picoch_ctx.token.type == PICOCH_TOKEN_TYPE_MATCH && ctx->picoch_ctx.token.match == ESASM_TOKEN_SYM_HYPHEN) {
        PICOCH_StringView hyphen_sv = ctx->picoch_ctx.token.string_view;
        if (!PICOCH_tokenize(&ctx->picoch_ctx) || ctx->picoch_ctx.token.type != PICOCH_TOKEN_TYPE_NUMBER) { ctx->token = ESASM_TOKEN_UNKNOWN; PICOCH_error_printf(&ctx->picoch_ctx, "Expected a number"); return false; }
        ctx->token = ESASM_TOKEN_NUMBER;
        ctx->token_number_signed = true;
        ctx->token_number = ctx->picoch_ctx.token.number;
        ctx->token_string_view = PICOCH_sv_join_sv(hyphen_sv, ctx->picoch_ctx.token.string_view);
    }
    else if (ctx->picoch_ctx.token.type == PICOCH_TOKEN_TYPE_MATCH && ctx->picoch_ctx.token.match == ESASM_TOKEN_SYM_DOLLAR) {
        if (!PICOCH_tokenize(&ctx->picoch_ctx) || ctx->picoch_ctx.token.type != PICOCH_TOKEN_TYPE_IDENTIFIER) { ctx->token = ESASM_TOKEN_UNKNOWN; PICOCH_error_printf(&ctx->picoch_ctx, "Label name must be a valid identifier and cannot be a reserved keyword"); return false; }
        ctx->token = ESASM_TOKEN_LABEL_LOCATION;
        ctx->token_number_signed = false;
        ctx->token_number = 0;
        ctx->token_string_view = ctx->picoch_ctx.token.string_view;
    }
    else if (ctx->picoch_ctx.token.type == PICOCH_TOKEN_TYPE_MATCH && ctx->picoch_ctx.token.match == ESASM_TOKEN_SYM_AT) {
        if (!PICOCH_tokenize(&ctx->picoch_ctx) || ctx->picoch_ctx.token.type != PICOCH_TOKEN_TYPE_IDENTIFIER) { ctx->token = ESASM_TOKEN_UNKNOWN; PICOCH_error_printf(&ctx->picoch_ctx, "Label name must be a valid identifier and cannot be a reserved keyword"); return false; }
        ctx->token = ESASM_TOKEN_LABEL_USE;
        ctx->token_number_signed = false;
        ctx->token_number = 0;
        ctx->token_string_view = ctx->picoch_ctx.token.string_view;
    }
    else if (ctx->picoch_ctx.token.type == PICOCH_TOKEN_TYPE_MATCH) {
        ctx->token = (ESASM_Token)ctx->picoch_ctx.token.match;
        ctx->token_number_signed = false;
        ctx->token_number = 0;
        ctx->token_string_view = (PICOCH_StringView){0};
    }
    else {
        ctx->token = ESASM_TOKEN_UNKNOWN;
        ctx->token_number_signed = false;
        ctx->token_number = 0;
        ctx->token_string_view = (PICOCH_StringView){0};
        PICOCH_error_printf(&ctx->picoch_ctx, "Unknown token \'"PICOCH_sv_FMT"\'", PICOCH_sv_ARG(ctx->picoch_ctx.token.string_view));
        return false;
    }
    return true;
}

static inline bool ESASM_valid_token(ESASM_Context* ctx) {
    if (ctx->token == ESASM_TOKEN_UNKNOWN || ctx->token == ESASM_TOKEN__BEGIN_INSTRUCTION || ctx->token == ESASM_TOKEN__END_INSTRUCTION) { PICOCH_error_printf(&ctx->picoch_ctx, "Unknown token type encountered"); return false; }
    return true;
}

static inline bool ESASM_expect_token_types(ESASM_Context* ctx, ESASM_Token* expected_token_types, size_t expected_token_types_count) {
    if (!ESASM_valid_token(ctx)) return false;
    size_t expected[expected_token_types_count];
    for (size_t i = 0; i < expected_token_types_count; ++i) expected[i] = (size_t)expected_token_types[i];
    if (!PICOCH_expect_token(&ctx->picoch_ctx, (size_t)ctx->token, ESASM_token_type_names, expected, expected_token_types_count)) return false;
    return true;
}
#define ESASM_expect_token(ctx, ...) ESASM_expect_token_types((ctx), (ESASM_Token[]){__VA_ARGS__}, (sizeof((ESASM_Token[]){__VA_ARGS__})/sizeof(ESASM_Token)))


static inline ES_UWORD ESASM_word_number(ESASM_Context* ctx) {
    return (ctx->token_number_signed ? (ES_UWORD)-ctx->token_number : (ES_UWORD)ctx->token_number);
}
static inline bool ESASM_expect_number_signed(ESASM_Context* ctx) {
    if ((!ctx->token_number_signed && ctx->token_number > (size_t)(ES_UWORD_MAX / 2)) || (ctx->token_number_signed && ctx->token_number > (size_t)(ES_UWORD_MAX / 2) + 1)) { 
        PICOCH_error_printf(&ctx->picoch_ctx, "Number out of signed range and not representable in word size %d", ES_WORD_SIZE); 
        return false; 
    }
    return true;
}
static inline bool ESASM_expect_number_unsigned(ESASM_Context* ctx) {
    if (ctx->token_number_signed) { PICOCH_error_printf(&ctx->picoch_ctx, "Expected unsigned number"); return false; }
    if (ctx->token_number > ES_UWORD_MAX) { PICOCH_error_printf(&ctx->picoch_ctx, "Number out of unsigned range and not representable in word size %d", ES_WORD_SIZE); return false; }
    return true;
}
static inline bool ESASM_expect_data_value(ESASM_Context* ctx) {
    if (!ESASM_expect_token(ctx, ESASM_TOKEN_NUMBER, ESASM_TOKEN_LABEL_USE)) return false;
    if (ctx->token == ESASM_TOKEN_NUMBER) {
        if (!ESASM_expect_number_signed(ctx)) return false;
        if (ctx->debug_mode) printf("NUMBER: %s%zu\n", ctx->token_number_signed ? "-" : " ", ctx->token_number);
    }
    if (ctx->debug_mode && ctx->token == ESASM_TOKEN_LABEL_USE) printf("LABEL: "PICOCH_sv_FMT"\n", PICOCH_sv_ARG(ctx->token_string_view));
    return true;
}

static inline bool ESASM_expect_symbol_exist(ESASM_Context* ctx, PICOCH_SymbolTable* table, PICOCH_StringView identifier) {
    char* kind = NULL;
    if (!PICOCH_symbol_table_exists(table, identifier)) { 
        if (table == &ctx->variable_table || table == &ctx->vaddress_table) kind = "variable";
        if (table == &ctx->label_table || table == &ctx->laddress_table) kind = "label";
        if (table == &ctx->port_table) kind = "port";
        PICOCH_error_printf(&ctx->picoch_ctx, "Undeclared %s \'"PICOCH_sv_FMT"\' encountered", kind, PICOCH_sv_ARG(identifier)); 
        return false; 
    }
    return true;
}
static inline bool ESASM_expect_symbol_not_exist(ESASM_Context* ctx, PICOCH_SymbolTable* table, PICOCH_StringView identifier) {
    char* kind = NULL;
    if (PICOCH_symbol_table_exists(table, identifier)) { 
        if (table == &ctx->variable_table || table == &ctx->vaddress_table) kind = "variable";
        if (table == &ctx->label_table || table == &ctx->laddress_table) kind = "label";
        if (table == &ctx->port_table) kind = "port";
        PICOCH_error_printf(&ctx->picoch_ctx, "Redeclaration of %s \'"PICOCH_sv_FMT"\'", kind, PICOCH_sv_ARG(identifier)); 
        return false; 
    }
    return true;
}

static inline bool ESASM_first_pass(ESASM_Context* ctx) {
    if (!ESASM_valid_token(ctx)) return false;
    if (ctx->token == ESASM_TOKEN_KEYWORD_DATA_SECTION) {
        if (ctx->debug_mode) printf("DATA SECTION %zu:%zu\n", ctx->picoch_ctx.previous_cursor.y + 1, ctx->picoch_ctx.previous_cursor.x + 1);
        ctx->in_data_section = true; ctx->in_text_section = false;
        if (!ESASM_tokenize(ctx)) return false;
        return true;
    }
    else if (ctx->token == ESASM_TOKEN_KEYWORD_TEXT_SECTION) {
        if (ctx->debug_mode) printf("TEXT SECTION %zu:%zu\n", ctx->picoch_ctx.previous_cursor.y + 1, ctx->picoch_ctx.previous_cursor.x + 1);
        ctx->in_data_section = false; ctx->in_text_section = true;
        if (!ESASM_tokenize(ctx)) return false;
        return true;
    }
    if (ctx->in_data_section) {
        if (!ESASM_expect_token(ctx, ESASM_TOKEN_KEYWORD_VARIABLE, ESASM_TOKEN_KEYWORD_ARRAY, ESASM_TOKEN_KEYWORD_ALLOCATE, ESASM_TOKEN_KEYWORD_DECLARE, ESASM_TOKEN_KEYWORD_PORT)) return false;
        if (ctx->token == ESASM_TOKEN_KEYWORD_VARIABLE) {
            if (ctx->debug_mode) printf("VARIABLE\n");
            if (!ESASM_tokenize(ctx)) return false; 
            if (!ESASM_expect_token(ctx, ESASM_TOKEN_IDENTIFIER)) return false;
            if (!ESASM_expect_symbol_not_exist(ctx, &ctx->variable_table, ctx->token_string_view)) return false;
            if (ctx->debug_mode) printf("IDENTIFIER: "PICOCH_sv_FMT"\n", PICOCH_sv_ARG(ctx->token_string_view));
            PICOCH_StringView name = ctx->token_string_view;
            if (!ESASM_tokenize(ctx)) return false; 
            if (!ESASM_expect_data_value(ctx)) return false;
            if (ctx->token == ESASM_TOKEN_NUMBER) { if (!ESASM_binary_add_variable(ctx, name, ESASM_word_number(ctx))) return false; }
            else { if (!ESASM_binary_add_variable(ctx, name, 0)) return false; }
            if (!ESASM_tokenize(ctx)) return false;
            return true;
        }
        if (ctx->token == ESASM_TOKEN_KEYWORD_ARRAY) {
            if (ctx->debug_mode) printf("ARRAY\n");
            if (!ESASM_tokenize(ctx)) return false; 
            if (!ESASM_expect_token(ctx, ESASM_TOKEN_IDENTIFIER)) return false;
            if (!ESASM_expect_symbol_not_exist(ctx, &ctx->variable_table, ctx->token_string_view)) return false;
            if (ctx->debug_mode) printf("IDENTIFIER: "PICOCH_sv_FMT"\n", PICOCH_sv_ARG(ctx->token_string_view));
            if (!ESASM_binary_add_array(ctx, ctx->token_string_view)) return false;
            if (!ESASM_tokenize(ctx)) return false; 
            if (!ESASM_expect_data_value(ctx)) return false;
            if (ctx->token == ESASM_TOKEN_NUMBER) { if (!ESASM_binary_add_value(ctx, ESASM_word_number(ctx))) return false; }
            else { if (!ESASM_binary_add_value(ctx, 0)) return false; }
            if (!ESASM_tokenize(ctx)) return false;
            if (ctx->token == ESASM_TOKEN_SYM_COMMA) {
                while (true) {
                    if (ctx->token != ESASM_TOKEN_SYM_COMMA) break;
                    if (!ESASM_tokenize(ctx)) return false; 
                    if (!ESASM_expect_data_value(ctx)) return false;
                    if (ctx->token == ESASM_TOKEN_NUMBER) { if (!ESASM_binary_add_value(ctx, ESASM_word_number(ctx))) return false; }
                    else { if (!ESASM_binary_add_value(ctx, 0)) return false; }
                    if (!ESASM_tokenize(ctx)) return false;
                }
            }
            else return true;
        }
        else if (ctx->token == ESASM_TOKEN_KEYWORD_ALLOCATE) {
            if (ctx->debug_mode) printf("ALLOCATE\n");
            if (!ESASM_tokenize(ctx)) return false; 
            if (!ESASM_expect_token(ctx, ESASM_TOKEN_IDENTIFIER)) return false;
            if (!ESASM_expect_symbol_not_exist(ctx, &ctx->variable_table, ctx->token_string_view)) return false;
            if (ctx->debug_mode) printf("IDENTIFIER: "PICOCH_sv_FMT"\n", PICOCH_sv_ARG(ctx->token_string_view));
            if (!ESASM_binary_add_array(ctx, ctx->token_string_view)) return false;
            if (!ESASM_tokenize(ctx)) return false; 
            if (!ESASM_expect_token(ctx, ESASM_TOKEN_NUMBER)) return false;
            if (!ESASM_expect_number_unsigned(ctx)) return false;
            if (ctx->debug_mode) printf("NUMBER: %zu\n", ctx->token_number);
            for (size_t i = 0; i < (size_t)(ctx->token_number); ++i) { if (!ESASM_binary_add_value(ctx, 0)) return false; }
            if (!ESASM_tokenize(ctx)) return false;
            return true;
        }
        else if (ctx->token == ESASM_TOKEN_KEYWORD_DECLARE) {
            if (ctx->debug_mode) printf("DECLARE\n");
            if (!ESASM_tokenize(ctx)) return false; 
            if (!ESASM_expect_token(ctx, ESASM_TOKEN_IDENTIFIER)) return false;
            if (!ESASM_expect_symbol_not_exist(ctx, &ctx->variable_table, ctx->token_string_view)) return false;
            if (ctx->debug_mode) printf("IDENTIFIER: "PICOCH_sv_FMT"\n", PICOCH_sv_ARG(ctx->token_string_view));
            if (!ESASM_binary_add_variable(ctx, ctx->token_string_view, 0)) return false;
            if (!ESASM_tokenize(ctx)) return false;
            if (ctx->token == ESASM_TOKEN_SYM_COMMA) {
                while (true) {
                    if (ctx->token != ESASM_TOKEN_SYM_COMMA) break;
                    if (!ESASM_tokenize(ctx)) return false; 
                    if (!ESASM_expect_token(ctx, ESASM_TOKEN_IDENTIFIER)) return false;
                    if (ctx->debug_mode) printf("IDENTIFIER: "PICOCH_sv_FMT"\n", PICOCH_sv_ARG(ctx->token_string_view));
                    if (!ESASM_expect_symbol_not_exist(ctx, &ctx->variable_table, ctx->token_string_view)) return false;
                    if (!ESASM_binary_add_variable(ctx, ctx->token_string_view, 0)) return false;
                    if (!ESASM_tokenize(ctx)) return false;
                }
            }
            else return true;
        }
        else if (ctx->token == ESASM_TOKEN_KEYWORD_PORT) {
            if (ctx->debug_mode) printf("PORT\n");
            if (!ESASM_tokenize(ctx)) return false; 
            if (!ESASM_expect_token(ctx, ESASM_TOKEN_IDENTIFIER)) return false;
            if (!ESASM_expect_symbol_not_exist(ctx, &ctx->port_table, ctx->token_string_view)) return false;
            if (ctx->debug_mode) printf("IDENTIFIER: "PICOCH_sv_FMT"\n", PICOCH_sv_ARG(ctx->token_string_view));
            PICOCH_StringView name = ctx->token_string_view;
            if (!ESASM_tokenize(ctx)) return false; 
            if (!ESASM_expect_token(ctx, ESASM_TOKEN_NUMBER)) return false;
            if (!ESASM_expect_number_unsigned(ctx)) return false;
            if (!ESASM_symbol_set(ctx, &ctx->port_table, name, ctx->token_number)) return false;
            if (!ESASM_tokenize(ctx)) return false;
            return true;
        }
    }
    else if (ctx->in_text_section) {
        ESASM_InstructionSyntax syntax = ESASM_INSTRUCTION_SYNTAX_NONE;
        if (ctx->token > ESASM_TOKEN__BEGIN_INSTRUCTION && ctx->token < ESASM_TOKEN__END_INSTRUCTION) {
            if (ctx->debug_mode) printf("INSTRUCTION: %s\n", ESASM_token_type_names[ctx->token]);
            syntax = ESASM_instruction_syntax_types[ctx->token];
            ctx->code_generation_offset += ESASM_instruction_code_generation_sizes[ctx->token] * ESASM_INSTRUCTION_WORDS;
        }
        else if (ctx->token == ESASM_TOKEN_LABEL_LOCATION) {
            if (ctx->debug_mode) printf("LABEL LOCATION: "PICOCH_sv_FMT" +%zu\n", PICOCH_sv_ARG(ctx->token_string_view), ctx->code_generation_offset);
            if (!ESASM_expect_symbol_not_exist(ctx, &ctx->label_table, ctx->token_string_view)) return false;
            if (!ESASM_symbol_set(ctx, &ctx->label_table, ctx->token_string_view, ctx->code_generation_offset)) return false;
        }
        switch (syntax) {
        case ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_IMMEDIATEPORT:
            if (!ESASM_tokenize(ctx)) return false;
            if (ctx->token == ESASM_TOKEN_NUMBER) {
                if (!ESASM_expect_number_signed(ctx)) return false;
                if (ctx->debug_mode) printf("NUMBER: %s%zu\n", ctx->token_number_signed ? "-" : " ", ctx->token_number);
                if (!PICOCH_symbol_table_exists(&ctx->variable_table, ctx->token_string_view)) { if (!ESASM_binary_add_variable(ctx, ctx->token_string_view, ESASM_word_number(ctx))) return false; }
            }
            if (!ESASM_tokenize(ctx)) return false;
            break;
        case ESASM_INSTRUCTION_SYNTAX_IMMEDIATEPORT_VARIABLE:
            if (!ESASM_tokenize(ctx)) return false;
            if (!ESASM_tokenize(ctx)) return false;
            break;
        case ESASM_INSTRUCTION_SYNTAX_LADDRESS_VARIABLE:
            if (!ESASM_tokenize(ctx)) return false; 
            if (!ESASM_expect_token(ctx, ESASM_TOKEN_LABEL_USE)) return false;
            if (ctx->debug_mode) printf("LADDRESS: "PICOCH_sv_FMT"\n", PICOCH_sv_ARG(ctx->token_string_view));
            if (!PICOCH_symbol_table_exists(&ctx->laddress_table, ctx->token_string_view)) { if (!ESASM_binary_add_laddress(ctx, ctx->token_string_view, 0)) return false; }
            break;
        case ESASM_INSTRUCTION_SYNTAX_VADDRESS_VARIABLE:
            if (!ESASM_tokenize(ctx)) return false; 
            if (!ESASM_expect_token(ctx, ESASM_TOKEN_IDENTIFIER)) return false;
            if (ctx->debug_mode) printf("VADDRESS: "PICOCH_sv_FMT"\n", PICOCH_sv_ARG(ctx->token_string_view));
            if (!PICOCH_symbol_table_exists(&ctx->vaddress_table, ctx->token_string_view)) { if (!ESASM_binary_add_vaddress(ctx, ctx->token_string_view, 0)) return false; }
            break;
        default:
            if (ctx->token == ESASM_TOKEN_NUMBER) {
                if (!ESASM_expect_number_signed(ctx)) return false;
                if (ctx->debug_mode) printf("NUMBER: %s%zu\n", ctx->token_number_signed ? "-" : " ", ctx->token_number);
                if (!PICOCH_symbol_table_exists(&ctx->variable_table, ctx->token_string_view)) { if (!ESASM_binary_add_variable(ctx, ctx->token_string_view, ESASM_word_number(ctx))) return false; }
            }
            break;
        }
        if (!ESASM_tokenize(ctx)) return false;
    }
    else { PICOCH_error_printf(&ctx->picoch_ctx, "Expected to be in .data or .text section"); return false; }
    return true;
}

static inline ES_UWORD ESASM_resolve_operand(ES_UWORD sel, bool jump, ES_UWORD operand_a, ES_UWORD operand_b, ES_UWORD operand_c, ES_UWORD operand_d, size_t cisp, size_t i, size_t n_instr) {
    switch (sel) {
    case ESASM_OPERAND_I: return (ES_UWORD)(cisp + (i + 1) * ESASM_INSTRUCTION_WORDS);
    case ESASM_OPERAND_E: return (ES_UWORD)(cisp + n_instr * ESASM_INSTRUCTION_WORDS);
    case ESASM_OPERAND_A: return operand_a;
    case ESASM_OPERAND_B: return operand_b;
    case ESASM_OPERAND_C: return operand_c;
    case ESASM_OPERAND_D: return operand_d;
    case ESASM_OPERAND_Z: return ESASM_OPERAND_Z_ADDR;
    case ESASM_OPERAND_M: return ESASM_OPERAND_M_ADDR;
    case ESASM_OPERAND_O: return ESASM_OPERAND_O_ADDR;
    case ESASM_OPERAND_W: return ESASM_OPERAND_W_ADDR;
    case ESASM_OPERAND_P: return ESASM_OPERAND_P_ADDR;
    case ESASM_OPERAND_Q: return ESASM_OPERAND_Q_ADDR;
    case ESASM_OPERAND_R: return ESASM_OPERAND_R_ADDR;
    case ESASM_OPERAND_S: return ESASM_OPERAND_S_ADDR;
    case ESASM_OPERAND_T: return ESASM_OPERAND_T_ADDR;
    case ESASM_OPERAND_U: return ESASM_OPERAND_U_ADDR;
    case ESASM_OPERAND_N: return ESASM_OPERAND_N_ADDR;
    default:              return (ES_UWORD)(cisp + (jump ? sel * ESASM_INSTRUCTION_WORDS : sel));
    }
}

static inline bool ESASM_parse_variable(ESASM_Context* ctx, ES_UWORD* operand) {
    size_t value = 0;
    if (!ESASM_tokenize(ctx)) return false;
    if (!ESASM_expect_token(ctx, ESASM_TOKEN_IDENTIFIER)) return false;
    if (!ESASM_expect_symbol_exist(ctx, &ctx->variable_table, ctx->token_string_view)) return false;
    if (!PICOCH_symbol_table_get(&ctx->variable_table, ctx->token_string_view, &value)) return false;
    *operand = (ES_UWORD)value;
    return true;
}
static inline bool ESASM_parse_numbervariable(ESASM_Context* ctx, ES_UWORD* operand) {
    size_t value = 0;
    if (!ESASM_tokenize(ctx)) return false;
    if (!ESASM_expect_token(ctx, ESASM_TOKEN_NUMBER, ESASM_TOKEN_IDENTIFIER)) return false;
    if (!ESASM_expect_symbol_exist(ctx, &ctx->variable_table, ctx->token_string_view)) return false;
    if (!PICOCH_symbol_table_get(&ctx->variable_table, ctx->token_string_view, &value)) return false;
    *operand = (ES_UWORD)value;
    return true;
}
static inline bool ESASM_parse_label(ESASM_Context* ctx, ES_UWORD* operand) {
    size_t value = 0;
    if (!ESASM_tokenize(ctx)) return false;
    if (!ESASM_expect_token(ctx, ESASM_TOKEN_LABEL_USE)) return false;
    if (!ESASM_expect_symbol_exist(ctx, &ctx->label_table, ctx->token_string_view)) return false;
    if (!PICOCH_symbol_table_get(&ctx->label_table, ctx->token_string_view, &value)) return false;
    *operand = (ES_UWORD)value;
    return true;
}
static inline bool ESASM_parse_laddress(ESASM_Context* ctx, ES_UWORD* operand) {
    size_t value = 0, label = 0;
    if (!ESASM_tokenize(ctx)) return false;
    if (!ESASM_expect_token(ctx, ESASM_TOKEN_LABEL_USE)) return false;
    if (!ESASM_expect_symbol_exist(ctx, &ctx->label_table, ctx->token_string_view)) return false;
    if (!ESASM_expect_symbol_exist(ctx, &ctx->laddress_table, ctx->token_string_view)) return false;
    if (!PICOCH_symbol_table_get(&ctx->label_table, ctx->token_string_view, &label)) return false;
    if (!PICOCH_symbol_table_get(&ctx->laddress_table, ctx->token_string_view, &value)) return false;
    ctx->binary.words[value] = (ES_UWORD)label;
    *operand = (ES_UWORD)value;
    return true;
}
static inline bool ESASM_parse_vaddress(ESASM_Context* ctx, ES_UWORD* operand) {
    size_t variable_cell = 0;
    size_t value = 0;
    if (!ESASM_tokenize(ctx)) return false;
    if (!ESASM_expect_token(ctx, ESASM_TOKEN_IDENTIFIER)) return false;
    if (!ESASM_expect_symbol_exist(ctx, &ctx->variable_table, ctx->token_string_view)) return false;
    if (!ESASM_expect_symbol_exist(ctx, &ctx->vaddress_table, ctx->token_string_view)) return false;
    if (!PICOCH_symbol_table_get(&ctx->variable_table, ctx->token_string_view, &variable_cell)) return false;
    if (!PICOCH_symbol_table_get(&ctx->vaddress_table, ctx->token_string_view, &value)) return false;
    ctx->binary.words[value] = (ES_UWORD)variable_cell;
    *operand = (ES_UWORD)value;
    return true;
}
static inline bool ESASM_parse_immediateport(ESASM_Context* ctx, ES_UWORD* operand) {
    size_t value = 0;
    if (!ESASM_tokenize(ctx)) return false;
    if (!ESASM_expect_token(ctx, ESASM_TOKEN_NUMBER, ESASM_TOKEN_IDENTIFIER)) return false;
    if (ctx->token == ESASM_TOKEN_NUMBER) {
        if (!ESASM_expect_number_unsigned(ctx)) return false;
        *operand = ESASM_word_number(ctx);
        return true;
    }
    if (!ESASM_expect_symbol_exist(ctx, &ctx->port_table, ctx->token_string_view)) return false;
    if (!PICOCH_symbol_table_get(&ctx->port_table, ctx->token_string_view, &value)) return false;
    *operand = (ES_UWORD)value;
    return true;
}

static inline bool ESASM_second_pass(ESASM_Context* ctx) {
    if (!ESASM_valid_token(ctx)) return false;
    if (ctx->token == ESASM_TOKEN_KEYWORD_DATA_SECTION) {
        if (ctx->debug_mode) printf("DATA SECTION %zu:%zu\n", ctx->picoch_ctx.previous_cursor.y + 1, ctx->picoch_ctx.previous_cursor.x + 1);
        ctx->in_data_section = true; ctx->in_text_section = false;
        if (!ESASM_tokenize(ctx)) return false;
        return true;
    }
    else if (ctx->token == ESASM_TOKEN_KEYWORD_TEXT_SECTION) {
        if (ctx->debug_mode) printf("TEXT SECTION %zu:%zu\n", ctx->picoch_ctx.previous_cursor.y + 1, ctx->picoch_ctx.previous_cursor.x + 1);
        ctx->in_data_section = false; ctx->in_text_section = true;
        if (!ESASM_tokenize(ctx)) return false;
        return true;
    }
    if (ctx->in_data_section) {
        if (ctx->token != ESASM_TOKEN_KEYWORD_VARIABLE && ctx->token != ESASM_TOKEN_KEYWORD_ARRAY) return ESASM_tokenize(ctx);
        size_t cell = 0;
        bool is_array = ctx->token == ESASM_TOKEN_KEYWORD_ARRAY;
        if (!ESASM_tokenize(ctx)) return false;
        if (!PICOCH_symbol_table_get(&ctx->variable_table, ctx->token_string_view, &cell)) return false;
        if (is_array) ++cell;
        do {
            if (!ESASM_tokenize(ctx)) return false;
            if (ctx->token == ESASM_TOKEN_LABEL_USE) {
                size_t address = 0;
                if (!ESASM_expect_symbol_exist(ctx, &ctx->label_table, ctx->token_string_view)) return false;
                if (!PICOCH_symbol_table_get(&ctx->label_table, ctx->token_string_view, &address)) return false;
                ctx->binary.words[cell] = (ES_UWORD)address;
            }
            ++cell;
            if (!ESASM_tokenize(ctx)) return false;
        } while (is_array && ctx->token == ESASM_TOKEN_SYM_COMMA);
        return true;
    }
    else if (ctx->in_text_section) {
        if (ctx->token == ESASM_TOKEN_LABEL_LOCATION) {
            if (ctx->debug_mode) printf("LABEL LOCATION: "PICOCH_sv_FMT"\n", PICOCH_sv_ARG(ctx->token_string_view));
            if (!ESASM_tokenize(ctx)) return false;
            return true;
        }
        if (ctx->token < ESASM_TOKEN__BEGIN_INSTRUCTION || ctx->token > ESASM_TOKEN__END_INSTRUCTION) { PICOCH_error_printf(&ctx->picoch_ctx, "Syntax: Unknown instruction keyword encountered"); return false; }
        if (ctx->debug_mode) printf("INSTRUCTION: %s\n", ESASM_token_type_names[ctx->token]);
        
        ESASM_Token instruction = ctx->token;
        ES_UWORD operand_a = 0, operand_b = 0, operand_c = 0, operand_d = 0;

        switch (ESASM_instruction_syntax_types[instruction]) {
        case ESASM_INSTRUCTION_SYNTAX_NONE:
            break;
        case ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_NUMBERVARIABLE_VARIABLE_LABEL:
            if (!ESASM_parse_numbervariable(ctx, &operand_a)) return false;
            if (!ESASM_parse_numbervariable(ctx, &operand_b)) return false;
            if (!ESASM_parse_variable(ctx, &operand_c)) return false;
            if (!ESASM_parse_label(ctx, &operand_d)) return false;
            break;
        case ESASM_INSTRUCTION_SYNTAX_VARIABLE:
            if (!ESASM_parse_variable(ctx, &operand_a)) return false;
            break;
        case ESASM_INSTRUCTION_SYNTAX_LABEL:
            if (!ESASM_parse_label(ctx, &operand_a)) return false;
            break;
        case ESASM_INSTRUCTION_SYNTAX_VARIABLE_VARIABLE:
            if (!ESASM_parse_variable(ctx, &operand_a)) return false;
            if (!ESASM_parse_variable(ctx, &operand_b)) return false;
            break;
        case ESASM_INSTRUCTION_SYNTAX_VARIABLE_LABEL:
            if (!ESASM_parse_variable(ctx, &operand_a)) return false;
            if (!ESASM_parse_label(ctx, &operand_b)) return false;
            break;
        case ESASM_INSTRUCTION_SYNTAX_LABEL_VARIABLE:
            if (!ESASM_parse_label(ctx, &operand_a)) return false;
            if (!ESASM_parse_variable(ctx, &operand_b)) return false;
            break;
        case ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_VARIABLE:
            if (!ESASM_parse_numbervariable(ctx, &operand_a)) return false;
            if (!ESASM_parse_variable(ctx, &operand_b)) return false;
            break;
        case ESASM_INSTRUCTION_SYNTAX_LADDRESS_VARIABLE:
            if (!ESASM_parse_laddress(ctx, &operand_a)) return false;
            if (!ESASM_parse_variable(ctx, &operand_b)) return false;
            break;
        case ESASM_INSTRUCTION_SYNTAX_VADDRESS_VARIABLE:
            if (!ESASM_parse_vaddress(ctx, &operand_a)) return false;
            if (!ESASM_parse_variable(ctx, &operand_b)) return false;
            break;
        case ESASM_INSTRUCTION_SYNTAX_IMMEDIATEPORT_VARIABLE:
            if (!ESASM_parse_immediateport(ctx, &operand_a)) return false;
            if (!ESASM_parse_variable(ctx, &operand_b)) return false;
            break;
        case ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_IMMEDIATEPORT:
            if (!ESASM_parse_numbervariable(ctx, &operand_a)) return false;
            if (!ESASM_parse_immediateport(ctx, &operand_b)) return false;
            break;
        case ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_NUMBERVARIABLE_VARIABLE:
            if (!ESASM_parse_numbervariable(ctx, &operand_a)) return false;
            if (!ESASM_parse_numbervariable(ctx, &operand_b)) return false;
            if (!ESASM_parse_variable(ctx, &operand_c)) return false;
            break;
        case ESASM_INSTRUCTION_SYNTAX_VARIABLE_NUMBERVARIABLE_VARIABLE:
            if (!ESASM_parse_variable(ctx, &operand_a)) return false;
            if (!ESASM_parse_numbervariable(ctx, &operand_b)) return false;
            if (!ESASM_parse_variable(ctx, &operand_c)) return false;
            break;
        case ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_VARIABLE_NUMBERVARIABLE:
            if (!ESASM_parse_numbervariable(ctx, &operand_a)) return false;
            if (!ESASM_parse_variable(ctx, &operand_b)) return false;
            if (!ESASM_parse_numbervariable(ctx, &operand_c)) return false;
            break;
        case ESASM_INSTRUCTION_SYNTAX_NUMBERVARIABLE_NUMBERVARIABLE_LABEL:
            if (!ESASM_parse_numbervariable(ctx, &operand_a)) return false;
            if (!ESASM_parse_numbervariable(ctx, &operand_b)) return false;
            if (!ESASM_parse_label(ctx, &operand_c)) return false;
            break;
        default:
            PICOCH_error_printf(&ctx->picoch_ctx, "Syntax: Unknown instruction keyword encountered");
            return false;
        }
        size_t cisp = ctx->binary.count;
        size_t n_instr = ESASM_instruction_code_generation_sizes[instruction];
        for (size_t i = 0; i < n_instr; ++i) {
            ESASM_CodeGeneration cg = ESASM_instruction_code_generation[instruction][i];
            ES_UWORD ga = ESASM_resolve_operand(cg.a, false, operand_a, operand_b, operand_c, operand_d, cisp, i, n_instr);
            ES_UWORD gb = ESASM_resolve_operand(cg.b, false, operand_a, operand_b, operand_c, operand_d, cisp, i, n_instr);
            ES_UWORD gc = ESASM_resolve_operand(cg.c, false, operand_a, operand_b, operand_c, operand_d, cisp, i, n_instr);
            ES_UWORD gd = ESASM_resolve_operand(cg.d, true,  operand_a, operand_b, operand_c, operand_d, cisp, i, n_instr);
            if (!ESASM_binary_add_instruction(ctx, ga, gb, gc, gd)) return false;
            if (ctx->debug_mode) printf("CODE GEN: %"ES_UWORD_FMT", %"ES_UWORD_FMT", %"ES_UWORD_FMT", %"ES_UWORD_FMT"\n", ga, gb, gc, gd);
        }
    }
    else { PICOCH_error_printf(&ctx->picoch_ctx, "Expected to be in .data or .text section"); return false; }
    if (!ESASM_tokenize(ctx)) return false;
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
    *binary = (ESASM_Binary){0};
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
    
    if (!ESASM_binary_add_header(&ctx)) { ok = false; goto cleanup; }

    if (ctx.debug_mode) printf("===========FIRST PASS (data, numbers and labels)===========\n");
    ESASM_reset_scan_position(&ctx);
    if (!ESASM_tokenize(&ctx)) { ok = false; goto cleanup; }
    while (ctx.token != ESASM_TOKEN_EOS) { if (!ESASM_first_pass(&ctx)) { ok = false; goto cleanup; } }

    for (size_t i = 0; i < ctx.label_table.count; ++i) ctx.label_table.values[i] += ctx.binary.count;

    if (ctx.debug_mode) printf("===========SECOND PASS (syntax check and code gen)===========\n");
    ESASM_reset_scan_position(&ctx);
    if (!ESASM_tokenize(&ctx)) { ok = false; goto cleanup; }
    while (ctx.token != ESASM_TOKEN_EOS) { if (!ESASM_second_pass(&ctx)) { ok = false; goto cleanup; } }

    if (ctx.debug_mode) printf("==================================================\n");
    if (ctx.debug_mode) ESASM_print_state(&ctx);

cleanup:
    PICOCH_symbol_table_free(&ctx.variable_table);
    PICOCH_symbol_table_free(&ctx.label_table);
    PICOCH_symbol_table_free(&ctx.vaddress_table);
    PICOCH_symbol_table_free(&ctx.laddress_table);
    PICOCH_symbol_table_free(&ctx.port_table);
    if (ok) { *binary = ctx.binary; }
    else ESASM_FREE(ctx.binary.words);
    return ok;
}

ESASM_DEF void ESASM_binary_free(ESASM_Binary* binary) {
    ESASM_FREE(binary->words);
    *binary = (ESASM_Binary){0};
}

#endif // ESASM_IMPLEMENTATION

#endif // ESASM_H_
