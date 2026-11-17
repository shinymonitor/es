// Generalized lexer and parser helper library

#ifndef PICOCH_H_
#define PICOCH_H_

#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>
#include <stdarg.h>
#include <stdbool.h>

#ifndef PICOCH_DEF
#define PICOCH_DEF static inline
#endif

typedef struct {
    size_t i, x, y, l;
} PICOCH_Cursor;

typedef struct {
    PICOCH_Cursor current_cursor, previous_cursor;
} PICOCH_Mark;

typedef enum {
    PICOCH_TOKEN_TYPE_MATCH = 0,
    PICOCH_TOKEN_TYPE_IDENTIFIER,
    PICOCH_TOKEN_TYPE_NUMBER,
    PICOCH_TOKEN_TYPE_EOS,
    PICOCH_TOKEN_TYPE_UNKNOWN,
} PICOCH_TokenType;

typedef struct {
    char* str;
    size_t len;
} PICOCH_StringView;

typedef struct {
    PICOCH_TokenType type;
    size_t match;
    PICOCH_StringView string_view;
    size_t number;
} PICOCH_Token;

typedef struct {
    char* match_str;
    size_t match_type;
} PICOCH_Match;

typedef struct {
    PICOCH_StringView* keys;
    size_t* values;
    size_t* slots;
    size_t count;
    size_t capacity;
} PICOCH_SymbolTable;

typedef struct {
    char* file_path;
    char* text;
    size_t length;
} PICOCH_Source;

typedef struct {
    FILE* error_file;

    PICOCH_Source source;

    PICOCH_Match* keyword_match_table;
    size_t keyword_match_table_count;
    PICOCH_Match* symbol_match_table;
    size_t symbol_match_table_count;

    PICOCH_Cursor current_cursor;
    PICOCH_Cursor previous_cursor;

    PICOCH_Token token;
} PICOCH_Context;

#define PICOCH_sv_FMT "%.*s"
#define PICOCH_sv_ARG(sv) (int)(sv).len, (sv).str

#ifndef PICOCH_REALLOC 
#define PICOCH_REALLOC realloc
#endif
#ifndef PICOCH_FREE 
#define PICOCH_FREE free
#endif

#define PICOCH_SYMBOL_TABLE_MINIMUM_CAPACITY 16

PICOCH_DEF bool PICOCH_sv_equal_sv(PICOCH_StringView a, PICOCH_StringView b);
PICOCH_DEF bool PICOCH_sv_equal_cstr(PICOCH_StringView a, char* cstr);
PICOCH_DEF PICOCH_StringView PICOCH_sv_join_sv(PICOCH_StringView a, PICOCH_StringView b);
PICOCH_DEF bool PICOCH_sv_to_cstr(PICOCH_StringView sv, char* cstr_buffer, size_t cstr_buffer_len);

PICOCH_DEF bool PICOCH_symbol_table_set(PICOCH_SymbolTable* table, PICOCH_StringView identifier, size_t value);
PICOCH_DEF bool PICOCH_symbol_table_get(PICOCH_SymbolTable* table, PICOCH_StringView identifier, size_t* value);
PICOCH_DEF bool PICOCH_symbol_table_exists(PICOCH_SymbolTable* table, PICOCH_StringView identifier);
PICOCH_DEF void PICOCH_symbol_table_free(PICOCH_SymbolTable* table);

PICOCH_DEF void PICOCH_skip_until_non_whitespace(PICOCH_Context* ctx);
PICOCH_DEF void PICOCH_skip_until_newline(PICOCH_Context* ctx);
PICOCH_DEF void PICOCH_collect_until_symbol(PICOCH_Context* ctx, char* symbol_match_str);

PICOCH_DEF bool PICOCH_tokenize(PICOCH_Context* ctx);

PICOCH_DEF PICOCH_Mark PICOCH_mark_cursor(PICOCH_Context* ctx);
PICOCH_DEF void PICOCH_rewind_cursor(PICOCH_Context* ctx, PICOCH_Mark mark);
PICOCH_DEF PICOCH_Token PICOCH_peek_ahead(PICOCH_Context* ctx, size_t n);

PICOCH_DEF void PICOCH_print_cursor_pre(PICOCH_Context* ctx);
PICOCH_DEF void PICOCH_print_cursor_post(PICOCH_Context* ctx);
PICOCH_DEF void PICOCH_error_printf(PICOCH_Context* ctx, const char* fmt, ...);
PICOCH_DEF bool PICOCH_expect_token(PICOCH_Context* ctx, size_t token, char** token_type_names, size_t* expected_token_types, size_t expected_token_types_count);

#ifdef PICOCH_IMPLEMENTATION

PICOCH_DEF bool PICOCH_sv_equal_sv(PICOCH_StringView a, PICOCH_StringView b) {
    if (a.len != b.len) return false;
    return memcmp(a.str, b.str, a.len) == 0;
}
PICOCH_DEF bool PICOCH_sv_equal_cstr(PICOCH_StringView a, char* cstr) {
    if (a.len != strlen(cstr)) return false;
    return memcmp(a.str, cstr, a.len) == 0;
}
PICOCH_DEF PICOCH_StringView PICOCH_sv_join_sv(PICOCH_StringView a, PICOCH_StringView b) {
    if (a.str < b.str) return (PICOCH_StringView) { .str = a.str, .len = (size_t)(b.str - a.str) + b.len };
    else if (a.str > b.str) return (PICOCH_StringView) { .str = b.str, .len = (size_t)(a.str - b.str) + a.len };
    else return (PICOCH_StringView) { .str = a.str, .len = a.len > b.len ? a.len : b.len };
}
PICOCH_DEF bool PICOCH_sv_to_cstr(PICOCH_StringView sv, char* cstr_buffer, size_t cstr_buffer_len) {
    if (cstr_buffer_len < sv.len + 1) return false;
    memcpy(cstr_buffer, sv.str, sv.len);
    cstr_buffer[sv.len] = '\0';
    return true;
}

// FNV-1a
static inline size_t PICOCH_sv_hash(PICOCH_StringView sv) {
    size_t hash = 2166136261u;
    for (size_t i = 0; i < sv.len; ++i) hash = (hash ^ (unsigned char)sv.str[i]) * 16777619u;
    return hash;
}
static inline size_t PICOCH_symbol_table_slot(PICOCH_SymbolTable* table, PICOCH_StringView identifier) {
    size_t mask = table->capacity * 2 - 1;
    size_t slot = PICOCH_sv_hash(identifier) & mask;
    while (table->slots[slot] && !PICOCH_sv_equal_sv(table->keys[table->slots[slot] - 1], identifier)) slot = (slot + 1) & mask;
    return slot;
}
static inline bool PICOCH_symbol_table_grow(PICOCH_SymbolTable* table) {
    size_t capacity = table->capacity ? table->capacity * 2 : PICOCH_SYMBOL_TABLE_MINIMUM_CAPACITY;
    PICOCH_StringView* keys = (PICOCH_StringView*)PICOCH_REALLOC(table->keys, capacity * sizeof(PICOCH_StringView));
    if (!keys) return false;
    table->keys = keys;
    size_t* values = (size_t*)PICOCH_REALLOC(table->values, capacity * sizeof(size_t));
    if (!values) return false;
    table->values = values;
    size_t* slots = (size_t*)PICOCH_REALLOC(NULL, capacity * 2 * sizeof(size_t));
    if (!slots) return false;
    memset(slots, 0, capacity * 2 * sizeof(size_t));
    PICOCH_FREE(table->slots);
    table->slots = slots;
    table->capacity = capacity;
    for (size_t i = 0; i < table->count; ++i) table->slots[PICOCH_symbol_table_slot(table, table->keys[i])] = i + 1;
    return true;
}
PICOCH_DEF bool PICOCH_symbol_table_set(PICOCH_SymbolTable* table, PICOCH_StringView identifier, size_t value) {
    if (table->capacity) {
        size_t slot = PICOCH_symbol_table_slot(table, identifier);
        if (table->slots[slot]) { table->values[table->slots[slot] - 1] = value; return true; }
    }
    if (table->count >= table->capacity && !PICOCH_symbol_table_grow(table)) return false;
    size_t slot = PICOCH_symbol_table_slot(table, identifier);
    table->keys[table->count] = identifier;
    table->values[table->count] = value;
    table->slots[slot] = ++table->count;
    return true;
}
PICOCH_DEF bool PICOCH_symbol_table_get(PICOCH_SymbolTable* table, PICOCH_StringView identifier, size_t* value) {
    if (!table->capacity) return false;
    size_t index = table->slots[PICOCH_symbol_table_slot(table, identifier)];
    if (!index) return false;
    *value = table->values[index - 1];
    return true;
}
PICOCH_DEF bool PICOCH_symbol_table_exists(PICOCH_SymbolTable* table, PICOCH_StringView identifier) {
    return table->capacity && table->slots[PICOCH_symbol_table_slot(table, identifier)];
}
PICOCH_DEF void PICOCH_symbol_table_free(PICOCH_SymbolTable* table) {
    PICOCH_FREE(table->keys);
    PICOCH_FREE(table->values);
    PICOCH_FREE(table->slots);
    *table = (PICOCH_SymbolTable){0};
}

static inline void PICOCH_new_token(PICOCH_Context* ctx) {
    ctx->token.string_view = (PICOCH_StringView){0};
    ctx->token.number = 0;
    ctx->previous_cursor = ctx->current_cursor;
}

static inline void PICOCH_advance_cursor(PICOCH_Context* ctx, size_t n) {
    for (size_t i = 0; i < n; i++) {
        if (ctx->current_cursor.i >= ctx->source.length) return;
        if (ctx->source.text[ctx->current_cursor.i] == '\n') {
            ctx->current_cursor.x = 0;
            ++ctx->current_cursor.y;
            ctx->current_cursor.l = ctx->current_cursor.i + 1;
        }
        else ++ctx->current_cursor.x;
        ++ctx->current_cursor.i;
    }
}
PICOCH_DEF void PICOCH_skip_until_non_whitespace(PICOCH_Context* ctx) {
    while (ctx->current_cursor.i < ctx->source.length && isspace(ctx->source.text[ctx->current_cursor.i])) PICOCH_advance_cursor(ctx, 1);
}
PICOCH_DEF void PICOCH_skip_until_newline(PICOCH_Context* ctx) {
    while (ctx->current_cursor.i < ctx->source.length && ctx->source.text[ctx->current_cursor.i] != '\n') PICOCH_advance_cursor(ctx, 1);
}

static inline bool PICOCH_is_keyword(PICOCH_Context* ctx, char* keyword_str) {
    size_t len = strlen(keyword_str);
    if (ctx->current_cursor.i + len > ctx->source.length) return false;
    if (memcmp(ctx->source.text + ctx->current_cursor.i, keyword_str, len) == 0) {
        if (ctx->current_cursor.i + len < ctx->source.length && (isalnum(ctx->source.text[ctx->current_cursor.i + len]) || ctx->source.text[ctx->current_cursor.i + len] == '_')) return false;
        PICOCH_advance_cursor(ctx, len);
        PICOCH_skip_until_non_whitespace(ctx);
        return true;
    }
    return false;
}
static inline bool PICOCH_is_symbol(PICOCH_Context* ctx, char* symbol_str) {
    size_t len = strlen(symbol_str);
    if (ctx->current_cursor.i + len > ctx->source.length) return false;
    if (memcmp(ctx->source.text + ctx->current_cursor.i, symbol_str, len) == 0) {
        PICOCH_advance_cursor(ctx, len);
        PICOCH_skip_until_non_whitespace(ctx);
        return true;
    }
    return false;
}

PICOCH_DEF void PICOCH_collect_until_symbol(PICOCH_Context* ctx, char* symbol_match_str) {
    ctx->token.string_view.str = ctx->source.text + ctx->current_cursor.i;
    while (ctx->current_cursor.i < ctx->source.length && !PICOCH_is_symbol(ctx, symbol_match_str)) {
        ++ctx->token.string_view.len;
        PICOCH_advance_cursor(ctx, 1);
    }
}

static inline bool PICOCH_sv_to_number(PICOCH_StringView sv, size_t* number) {
    size_t acc = 0;
    size_t i = 0;
    size_t base = 10;
    if (sv.len == 0 || sv.str[0] < '0' || sv.str[0] > '9') return false;
    if (sv.len >= 2 && sv.str[0] == '0') {
        if (sv.str[1] == 'x' || sv.str[1] == 'X')      { base = 16; i = 2; }
        else if (sv.str[1] == 'b' || sv.str[1] == 'B') { base = 2;  i = 2; }
    }
    bool any_digit = false;
    for (; i < sv.len; ++i) {
        size_t d = 0;
        if (sv.str[i] == '_') continue;
        if (sv.str[i] >= '0' && sv.str[i] <= '9')      d = (size_t)(sv.str[i] - '0');
        else if (sv.str[i] >= 'a' && sv.str[i] <= 'f') d = (size_t)(sv.str[i] - 'a' + 10);
        else if (sv.str[i] >= 'A' && sv.str[i] <= 'F') d = (size_t)(sv.str[i] - 'A' + 10);
        else return false;
        if (d >= base) return false;
        if (acc > ((size_t)-1 - d) / base) return false;
        acc = acc * base + d;
        any_digit = true;
    }
    if (!any_digit) return false;
    *number = acc;
    return true;
}

PICOCH_DEF bool PICOCH_tokenize(PICOCH_Context* ctx) {
    PICOCH_skip_until_non_whitespace(ctx); PICOCH_new_token(ctx); 
    if (ctx->current_cursor.i >= ctx->source.length) { ctx->token.type = PICOCH_TOKEN_TYPE_EOS; return true; }
    for (size_t i = 0; i < ctx->symbol_match_table_count; ++i) {
        if (PICOCH_is_symbol(ctx, ctx->symbol_match_table[i].match_str)) {
            ctx->token.type = PICOCH_TOKEN_TYPE_MATCH;
            ctx->token.match = ctx->symbol_match_table[i].match_type;
            ctx->token.number = 0;
            ctx->token.string_view.str = ctx->source.text + ctx->previous_cursor.i;
            ctx->token.string_view.len = strlen(ctx->symbol_match_table[i].match_str);
            return true;
        }
    }
    if (ctx->current_cursor.i >= ctx->source.length) { ctx->token.type = PICOCH_TOKEN_TYPE_EOS; return true; }
    for (size_t i = 0; i < ctx->keyword_match_table_count; ++i) {
        if (PICOCH_is_keyword(ctx, ctx->keyword_match_table[i].match_str)) {
            ctx->token.type = PICOCH_TOKEN_TYPE_MATCH;
            ctx->token.match = ctx->keyword_match_table[i].match_type;
            ctx->token.number = 0;
            ctx->token.string_view.str = ctx->source.text + ctx->previous_cursor.i;
            ctx->token.string_view.len = strlen(ctx->keyword_match_table[i].match_str);
            return true;
        }
    }
    if (isalpha(ctx->source.text[ctx->current_cursor.i]) || ctx->source.text[ctx->current_cursor.i] == '_') {
        ctx->token.string_view.str = ctx->source.text + ctx->current_cursor.i;
        while (ctx->current_cursor.i < ctx->source.length && (isalnum(ctx->source.text[ctx->current_cursor.i]) || ctx->source.text[ctx->current_cursor.i] == '_')) {
            ++ctx->token.string_view.len;
            PICOCH_advance_cursor(ctx, 1);
        }
        PICOCH_skip_until_non_whitespace(ctx);
        ctx->token.type = PICOCH_TOKEN_TYPE_IDENTIFIER;
        ctx->token.match = 0;
        ctx->token.number = 0;
        return true;
    }
    else if (isdigit(ctx->source.text[ctx->current_cursor.i])) {
        ctx->token.string_view.str = ctx->source.text + ctx->current_cursor.i;
        while (ctx->current_cursor.i < ctx->source.length && (isalnum(ctx->source.text[ctx->current_cursor.i]) || ctx->source.text[ctx->current_cursor.i] == '_')) {
            ++ctx->token.string_view.len;
            PICOCH_advance_cursor(ctx, 1);
        }
        PICOCH_skip_until_non_whitespace(ctx);
        ctx->token.type = PICOCH_TOKEN_TYPE_NUMBER;
        ctx->token.match = 0;
        if (!PICOCH_sv_to_number(ctx->token.string_view, &ctx->token.number)) { ctx->token.type = PICOCH_TOKEN_TYPE_UNKNOWN; ctx->token.match = 0; ctx->token.number = 0; return false; };
        return true;
    }
    else { 
        ctx->token.string_view.str = ctx->source.text + ctx->current_cursor.i;
        while (ctx->current_cursor.i < ctx->source.length && !isspace(ctx->source.text[ctx->current_cursor.i])) {
            ++ctx->token.string_view.len;
            PICOCH_advance_cursor(ctx, 1);
        }
        PICOCH_skip_until_non_whitespace(ctx);
        ctx->token.type = PICOCH_TOKEN_TYPE_UNKNOWN;
        ctx->token.match = 0;
        ctx->token.number = 0;
        return false;
    }
    return false;
}

PICOCH_DEF PICOCH_Mark PICOCH_mark_cursor(PICOCH_Context* ctx) {
    PICOCH_Mark mark = (PICOCH_Mark){ctx->current_cursor, ctx->previous_cursor};
    return mark;
}
PICOCH_DEF void PICOCH_rewind_cursor(PICOCH_Context* ctx, PICOCH_Mark mark) {
    ctx->current_cursor = mark.current_cursor;
    ctx->previous_cursor = mark.previous_cursor;
}

PICOCH_DEF PICOCH_Token PICOCH_peek_ahead(PICOCH_Context* ctx, size_t n) {
    PICOCH_Token return_token = (PICOCH_Token){0};
    PICOCH_Token saved_token = ctx->token;
    PICOCH_Mark mark = PICOCH_mark_cursor(ctx);
    for (size_t i = 0; i < n; ++i) PICOCH_tokenize(ctx);
    return_token = ctx->token;
    PICOCH_rewind_cursor(ctx, mark);
    ctx->token = saved_token;
    return return_token;
}

PICOCH_DEF void PICOCH_print_cursor_pre(PICOCH_Context* ctx) {
    fprintf(ctx->error_file, "\n%s:%zu:%zu: \n", ctx->source.file_path, ctx->previous_cursor.y + 1, ctx->previous_cursor.x + 1);
}
PICOCH_DEF void PICOCH_print_cursor_post(PICOCH_Context* ctx) {
    fprintf(ctx->error_file, "\n ");
    size_t la = 0;
    size_t cnt = 0;
    while (ctx->previous_cursor.l + la < ctx->source.length && ctx->source.text[ctx->previous_cursor.l + la] != '\n') {
        if (ctx->source.text[ctx->previous_cursor.l + la] == '\t') fprintf(ctx->error_file, " ");
        else fprintf(ctx->error_file, "%c", ctx->source.text[ctx->previous_cursor.l + la]);
        if (cnt < ctx->previous_cursor.x) cnt += 1;
        ++la;
    }
    fprintf(ctx->error_file, "\n ");
    for (size_t i = 0; i < cnt; ++i) fprintf(ctx->error_file, " ");
    fprintf(ctx->error_file, "^\n");
}

PICOCH_DEF void PICOCH_error_printf(PICOCH_Context* ctx, const char* fmt, ...) {
    PICOCH_print_cursor_pre(ctx);
    va_list args;
    va_start(args, fmt);
    vfprintf(ctx->error_file, fmt, args);
    va_end(args);
    PICOCH_print_cursor_post(ctx);
}

PICOCH_DEF bool PICOCH_expect_token(PICOCH_Context* ctx, size_t token, char** token_type_names, size_t* expected_token_types, size_t expected_token_types_count) {
    if (expected_token_types_count == 0) return true;
    for (size_t i = 0; i < expected_token_types_count; ++i) if (token == expected_token_types[i]) return true;
    PICOCH_print_cursor_pre(ctx);
    fprintf(ctx->error_file, "Expected ");
    for (size_t i = 0; i < expected_token_types_count - 1; ++i) fprintf(ctx->error_file, "%s, ", token_type_names[expected_token_types[i]]);
    if (expected_token_types_count > 1) fprintf(ctx->error_file, "or ");
    fprintf(ctx->error_file, "%s but got %s\n", token_type_names[expected_token_types[expected_token_types_count - 1]], token_type_names[token]);
    PICOCH_print_cursor_post(ctx);
    return false;
}

#endif // PICOCH_IMPLEMENTATION

#endif // PICOCH_H_
