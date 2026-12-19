#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <unicode/uchar.h>
#include <unicode/umachine.h>
#include <string.h>

typedef struct {
    char* text;
    size_t size;
} source_t;

typedef struct {
    source_t  source;
    size_t start;
    size_t end;
} span_t;
#define span_text(span_ptr) ( (span_ptr)->source.text + (span_ptr)->start )
#define span_len(span_ptr) ( (span_ptr)->end - (span_ptr)->start )

typedef struct {
    source_t source;
    size_t pos;
    size_t line;
    size_t col;
} lexer_t;

typedef enum {
    T_EOF,
    T_ERROR,
    T_FN,
    T_IDENT,
    T_LPAREN,
    T_RPAREN,
    T_ARROW,
    T_I32,
    T_RETURN,
    T_INT,
    T_LBRACE,
    T_RBRACE,
} token_type_t;

char* tokentypes[] = {
    [T_EOF] = "T_EOF",
    [T_ERROR] = "T_ERROR",
    [T_FN] = "T_FN",
    [T_IDENT] = "T_IDENT",
    [T_LPAREN] = "T_LPAREN",
    [T_RPAREN] = "T_RPAREN",
    [T_ARROW] = "T_ARROW",
    [T_I32] = "T_I32",
    [T_RETURN] = "T_RETURN",
    [T_INT] = "T_INT",
    [T_LBRACE] = "T_LBRACE",
    [T_RBRACE] = "T_RBRACE",
};

typedef struct {
    token_type_t type;
    span_t span;
    size_t line;
    size_t col;
    long long value;
} token_t;

static int lexer_get_codepoint(source_t* s, size_t* cursor, UChar32* cp) {
    if (*cursor >= s->size)
        return 0;

    int32_t i = (int32_t)*cursor;

    U8_NEXT(s->text, i, (int32_t)s->size, *cp);

    if (*cp < 0)
        return -1; // Invalid UTF-8

    *cursor = (size_t)i;
    return 1;
}

static int lexer_read_codepoint(lexer_t* l, UChar32* cp) {
    int r = lexer_get_codepoint(&l->source, &l->pos, cp);
    if (r > 0) {
        if (*cp == '\n') { l->line++; l->col = 0; }
        else             { l->col++; }
    }
    return r;
}

static int lexer_peek_codepoint(lexer_t* l, UChar32* cp) {
    size_t cursor = l->pos;
    return lexer_get_codepoint(&l->source, &cursor, cp);
}

void lexer_skip_whitespaces(lexer_t* l) {
    UChar32 c;
    while (lexer_peek_codepoint(l, &c) > 0 && u_isWhitespace(c)) {
        lexer_read_codepoint(l, &c);
    }
}

token_t lexer_next_token(lexer_t* l) {
    lexer_skip_whitespaces(l);

    size_t start = l->pos;
    size_t line = l->line;
    size_t col = l->col;

    #define TOKEN(k) ((token_t) {.type = (k), .span = (span_t){.source = l->source, .start = start, .end = l->pos}, .line = line, .col = col })
    #define CMP(s) (strncmp(l->source.text+start, (s), l->pos - start) == 0)

    UChar32 c;
    if (lexer_read_codepoint(l, &c) <= 0) {
        return TOKEN(T_EOF);
    }

    if (u_hasBinaryProperty(c, UCHAR_XID_START) || c == '_') {
        while (lexer_peek_codepoint(l, &c) > 0 &&
               (u_hasBinaryProperty(c, UCHAR_XID_CONTINUE) || c == '_'))
            lexer_read_codepoint(l, &c);

        if      (CMP("fn"))     return TOKEN(T_FN);
        else if (CMP("return")) return TOKEN(T_RETURN);
        else if (CMP("i32"))    return TOKEN(T_I32);
        else                    return TOKEN(T_IDENT);
    }

    if (u_isdigit(c)) {
        while (lexer_peek_codepoint(l, &c) > 0 && u_isdigit(c))
            lexer_read_codepoint(l, &c);

        token_t t = TOKEN(T_INT);
        char* v = strndup((char*)(l->source.text + start), t.span.end - t.span.start);
        if (!v) return TOKEN(T_ERROR);
        t.value = strtoll(v, NULL, 10);
        free(v);
        return t;
    }

    switch (c) {
        // case '"': {
        //     size_t string_start = l->pos;
        //     while (lexer_read_codepoint(l, &c) > 0) {
        //         if (c == '"') {
        //             token_t t = TOK(T_STRING, (l->cursor - string_start) - 1);
        //             t.start = string_start;   // contents without the opening quote
        //             return t;
        //         }
        //     }
        //     error("unterminated string literal\n", line, col);
        //     return TOK(T_NONE, 0);
        // }
        // case '=': return TOKEN(T_EQ);
        // case ';': return TOKEN(T_SEMICOLON);
        // case ':': return TOKEN(T_COLON);
        case '-': {
            lexer_read_codepoint(l, &c);
            if (c == '>') {
                lexer_read_codepoint(l, &c);
                return TOKEN(T_ARROW);
            }
            return TOKEN(T_ERROR);
        }
        case '(': return TOKEN(T_LPAREN);
        case ')': return TOKEN(T_RPAREN);
        case '{': return TOKEN(T_LBRACE);
        case '}': return TOKEN(T_RBRACE);
        default:  return TOKEN(T_ERROR);
    }

    #undef CMP
    #undef TOKEN
}

int main(int argc, char** argv) {
    if (argc < 2) return 1;

    // open file
    FILE* fin = fopen(argv[1], "r");
    if (!fin) return 1;

    // find its size
    fseek(fin, 0, SEEK_END);
    size_t finsize = ftell(fin);
    fseek(fin, 0, SEEK_SET);

    // create source buffer
    char* source = malloc(finsize+1);
    if (!source) {
        fclose(fin);
        return 1;
    }

    // read file contents
    if (fread(source, 1, finsize, fin) != finsize) {
        free(source);
        fclose(fin);
        return 1;
    }
    fclose(fin); // close file
    source[finsize] = '\0';

    source_t sourcefile = {.text = source, .size = finsize };
    lexer_t lexer = {0};
    lexer.source = sourcefile;

    token_t tok = lexer_next_token(&lexer);
    while (tok.type != T_EOF) {
        printf("%10s | `%.*s`\n", tokentypes[tok.type], (int)span_len(&tok.span), span_text(&tok.span));
        tok = lexer_next_token(&lexer);
    }

    // cleanup
    free(source);
    return 0;
}
