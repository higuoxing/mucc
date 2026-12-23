#ifndef MUCC_LEXER_H
#define MUCC_LEXER_H

#include "common.h"

typedef enum {
  TK_UNKNOWN = -1,
  TK_AMP,        /* '&' */
  TK_AMP_AMP,    /* '&&' */
  TK_AMP_ASSIGN, /* &= */
  TK_ARROW,      /* '->' */
  TK_DOT,        /* '.' */
  TK_ELLIPSIS,   /* '...' */
  TK_IDENTIFIER,
  TK_LBRACE,       /* '{' */
  TK_LBRACKET,     /* '[' */
  TK_LPAREN,       /* '(' */
  TK_MINUS,        /* '-' */
  TK_MINUS_ASSIGN, /* '-=' */
  TK_MINUS_MINUS,  /* '--' */
  TK_PLUS,         /* '+' */
  TK_PLUS_ASSIGN,  /* '+=' */
  TK_PLUS_PLUS,    /* '++' */
  TK_PP_NUMBER,
  TK_RBRACE,         /* '}' */
  TK_RBRACKET,       /* ']' */
  TK_RPAREN,         /* ')' */
  TK_STAR,           /* '*' */
  TK_STAR_ASSIGN,    /* '*=' */
  TK_TILDE,          /* '~' */
  TK_BANG,           /* '!' */
  TK_BANG_EQUAL,     /* '!=' */
  TK_SLASH,          /* '/' */
  TK_SLASH_ASSIGN,   /* '/=' */
  TK_PERCENT,        /* '%' */
  TK_PERCENT_ASSIGN, /* '%=' */

  TK_LESS_LESS,        /* '<<' */
  TK_LESS,             /* '<' */
  TK_LESS_EQUAL,       /* '<=' */
  TK_LESS_LESS_ASSIGN, /* <<= */

  TK_GREATER_GREATER, /* '>>' */
  TK_GREATER, /* '>' */
  TK_SEMICOLON, /* ';' */
  TK_EOF
} TokenKind;

typedef struct {
  TokenKind kind;
  const char *start;
  int len;
} Token;

#define LITERAL_LEN(s) (sizeof("" s) - 1)

typedef struct {
  TokenKind kind;
  const char *literal;
  size_t len;
} Keyword;

#define DECL_KW(k, kw) {.kind = (k), .literal = (kw), .len = LITERAL_LEN(kw)}

/* C23: 6.4.1 Keywords */
static const Keyword builtin_keywords[] = {
    DECL_KW(TK_UNKNOWN, "alignas"),
    DECL_KW(TK_UNKNOWN, "alignof"),
    DECL_KW(TK_UNKNOWN, "auto"),
    DECL_KW(TK_UNKNOWN, "bool"),
    DECL_KW(TK_UNKNOWN, "break"),
    DECL_KW(TK_UNKNOWN, "case"),
    DECL_KW(TK_UNKNOWN, "char"),
    DECL_KW(TK_UNKNOWN, "const"),
    DECL_KW(TK_UNKNOWN, "constexpr"),
    DECL_KW(TK_UNKNOWN, "continue"),
    DECL_KW(TK_UNKNOWN, "default"),
    DECL_KW(TK_UNKNOWN, "do"),
    DECL_KW(TK_UNKNOWN, "double"),
    DECL_KW(TK_UNKNOWN, "else"),
    DECL_KW(TK_UNKNOWN, "enum"),
    DECL_KW(TK_UNKNOWN, "extern"),
    DECL_KW(TK_UNKNOWN, "false"),
    DECL_KW(TK_UNKNOWN, "float"),
    DECL_KW(TK_UNKNOWN, "for"),
    DECL_KW(TK_UNKNOWN, "goto"),
    DECL_KW(TK_UNKNOWN, "if"),
    DECL_KW(TK_UNKNOWN, "inline"),
    DECL_KW(TK_UNKNOWN, "int"),
    DECL_KW(TK_UNKNOWN, "long"),
    DECL_KW(TK_UNKNOWN, "nullptr"),
    DECL_KW(TK_UNKNOWN, "register"),
    DECL_KW(TK_UNKNOWN, "restrict"),
    DECL_KW(TK_UNKNOWN, "return"),
    DECL_KW(TK_UNKNOWN, "short"),
    DECL_KW(TK_UNKNOWN, "signed"),
    DECL_KW(TK_UNKNOWN, "sizeof"),
    DECL_KW(TK_UNKNOWN, "static"),
    DECL_KW(TK_UNKNOWN, "static_assert"),
    DECL_KW(TK_UNKNOWN, "struct"),
    DECL_KW(TK_UNKNOWN, "switch"),
    DECL_KW(TK_UNKNOWN, "thread_local"),
    DECL_KW(TK_UNKNOWN, "true"),
    DECL_KW(TK_UNKNOWN, "typedef"),
    DECL_KW(TK_UNKNOWN, "typeof"),
    DECL_KW(TK_UNKNOWN, "typeof_unqual"),
    DECL_KW(TK_UNKNOWN, "union"),
    DECL_KW(TK_UNKNOWN, "unsigned"),
    DECL_KW(TK_UNKNOWN, "void"),
    DECL_KW(TK_UNKNOWN, "volatile"),
    DECL_KW(TK_UNKNOWN, "while"),
    DECL_KW(TK_UNKNOWN, "_Alignas"),
    DECL_KW(TK_UNKNOWN, "_Alignof"),
    DECL_KW(TK_UNKNOWN, "_Atomic"),
    DECL_KW(TK_UNKNOWN, "_BitInt"),
    DECL_KW(TK_UNKNOWN, "_Bool"),
    DECL_KW(TK_UNKNOWN, "_Complex"),
    DECL_KW(TK_UNKNOWN, "_Decimal128"),
    DECL_KW(TK_UNKNOWN, "_Decimal32"),
    DECL_KW(TK_UNKNOWN, "_Decimal64"),
    DECL_KW(TK_UNKNOWN, "_Generic"),
    DECL_KW(TK_UNKNOWN, "_Imaginary"),
    DECL_KW(TK_UNKNOWN, "_Noreturn"),
    DECL_KW(TK_UNKNOWN, "_Static_assert"),
    DECL_KW(TK_UNKNOWN, "_Thread_local"),
};

typedef struct {
  const char *curr;
  const char *end;
} Lexer;

extern void lexer_init(Lexer *l, const char *prog, size_t len);

extern Token lexer_next_token(Lexer *l);
extern Token lexer_peek_token(Lexer *l);

#endif
