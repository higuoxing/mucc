#include <ctype.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum {
  TK_UNKNOWN = -1,
  TK_IDENTIFIER,
  TK_RETURN,
  TK_SEMICOLON,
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

static const Keyword builtin_keywords[] = {
    DECL_KW(TK_UNKNOWN, "auto"),           DECL_KW(TK_UNKNOWN, "break"),
    DECL_KW(TK_UNKNOWN, "case"),           DECL_KW(TK_UNKNOWN, "char"),
    DECL_KW(TK_UNKNOWN, "const"),          DECL_KW(TK_UNKNOWN, "continue"),
    DECL_KW(TK_UNKNOWN, "default"),        DECL_KW(TK_UNKNOWN, "do"),
    DECL_KW(TK_UNKNOWN, "double"),         DECL_KW(TK_UNKNOWN, "else"),
    DECL_KW(TK_UNKNOWN, "enum"),           DECL_KW(TK_UNKNOWN, "extern"),
    DECL_KW(TK_UNKNOWN, "float"),          DECL_KW(TK_UNKNOWN, "for"),
    DECL_KW(TK_UNKNOWN, "goto"),           DECL_KW(TK_UNKNOWN, "if"),
    DECL_KW(TK_UNKNOWN, "inline"),         DECL_KW(TK_UNKNOWN, "int"),
    DECL_KW(TK_UNKNOWN, "long"),           DECL_KW(TK_UNKNOWN, "register"),
    DECL_KW(TK_UNKNOWN, "restrict"),       DECL_KW(TK_RETURN, "return"),
    DECL_KW(TK_UNKNOWN, "short"),          DECL_KW(TK_UNKNOWN, "signed"),
    DECL_KW(TK_UNKNOWN, "sizeof"),         DECL_KW(TK_UNKNOWN, "static"),
    DECL_KW(TK_UNKNOWN, "struct"),         DECL_KW(TK_UNKNOWN, "switch"),
    DECL_KW(TK_UNKNOWN, "typedef"),        DECL_KW(TK_UNKNOWN, "union"),
    DECL_KW(TK_UNKNOWN, "unsigned"),       DECL_KW(TK_UNKNOWN, "void"),
    DECL_KW(TK_UNKNOWN, "volatile"),       DECL_KW(TK_UNKNOWN, "while"),
    DECL_KW(TK_UNKNOWN, "_Alignas"),       DECL_KW(TK_UNKNOWN, "_Alignof"),
    DECL_KW(TK_UNKNOWN, "_Atomic"),        DECL_KW(TK_UNKNOWN, "_Bool"),
    DECL_KW(TK_UNKNOWN, "_Complex"),       DECL_KW(TK_UNKNOWN, "_Generic"),
    DECL_KW(TK_UNKNOWN, "_Imaginary"),     DECL_KW(TK_UNKNOWN, "_Noreturn"),
    DECL_KW(TK_UNKNOWN, "_Static_assert"), DECL_KW(TK_UNKNOWN, "_Thread_local"),
};

typedef struct {
  const char *cursor;
} Lexer;

static void oom(void) {
  fprintf(stderr, "oom\n");
  exit(1);
}

void lexer_init(Lexer *l, const char *prog) { l->cursor = prog; }

/*
 * C11: 6.4.2.1
 * identifier:
 *   identifier-nondigit
 *   identifier identifier-nondigit
 *   identifier digit
 *
 * identifier-nondigit:
 *   nondigit
 *   universal-chracter-name (TODO)
 *   other implementation-defined characters (TODO)
 *
 * nondigit: one of
 *   _ a b c d e f g h i j k l m
 *   n o p q r s t u v w x y z
 *   A B C D E F G H I J K L M
 *   N O P Q R S T U V W X Y Z
 *
 * digit: one of
 *   0 1 2 3 4 5 6 7 8 9
 */
static inline bool is_nondigit(unsigned char c) {
  return c == '_' || ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'));
}
static inline bool is_digit(unsigned char c) { return c >= '0' && c <= '9'; }
bool lexer_read_identifier(Lexer *l, Token *tok) {
  const char *start, *end;

  start = end = l->cursor;

  if (!is_nondigit((unsigned char)*end))
    return false;
  ++end;

  while (is_digit((unsigned char)*end) || is_nondigit((unsigned char)*end))
    ++end;

  tok->kind = TK_IDENTIFIER;
  tok->start = start;
  tok->len = end - start;

  l->cursor = end;
  return true;
}

static TokenKind lookup_keyword(const char *start, size_t len) {
  size_t num_keywords, kw_idx;

  num_keywords = sizeof(builtin_keywords) / sizeof(Keyword);
  for (kw_idx = 0; kw_idx < num_keywords; ++kw_idx) {
    const Keyword *kw;
    kw = &builtin_keywords[kw_idx];
    if (len == kw->len && strncmp(start, kw->literal, kw->len) == 0) {
      return kw->kind;
    }
  }

  return TK_IDENTIFIER;
}

Token lexer_next_token(Lexer *l) {
  Token tok;

  while (isspace((unsigned char)*l->cursor))
    l->cursor++;

  if (lexer_read_identifier(l, &tok)) {
    tok.kind = lookup_keyword(tok.start, tok.len);
    return tok;
  }

  switch (*(l->cursor)) {
  case '\0':
    return (Token){.kind = TK_EOF, .start = l->cursor, .len = 0};

  case ';':
    return (Token){.kind = TK_SEMICOLON, .start = l->cursor++, .len = 1};

  default:
    return (Token){.kind = TK_UNKNOWN, .start = l->cursor, .len = 1};
  }
}

typedef enum {
  TREE_RETURN,
} TreeKind;

typedef struct {
  TreeKind kind;
} Tree;

typedef struct {
  Lexer l;
} Parser;

void parser_init(Parser *p, const char *prog) { lexer_init(&p->l, prog); }

void expect_token(Parser *p, TokenKind k) {
  Token tok;

  tok = lexer_next_token(&p->l);
  if (tok.kind != k) {
    fprintf(stderr, "unexpected token: %d (%d expected)\n", tok.kind, k);
    exit(1);
  }
}

Tree *parse_return(Parser *p) {
  Tree *tree;

  expect_token(p, TK_RETURN);
  expect_token(p, TK_SEMICOLON);
  tree = (Tree *)malloc(sizeof(Tree));
  if (!tree)
    oom();
  tree->kind = TREE_RETURN;

  return tree;
}

void tree_free(Tree *tree) { free(tree); }

static void emit(const char *fmt, ...) {
  va_list ap;

  va_start(ap, fmt);
  vprintf(fmt, ap);
  va_end(ap);

  putchar('\n');
}

void codegen(const Tree *tree) {
  emit(".text");
  emit(".globl main");
  emit(".type main, @function");
  emit("main:");

  switch (tree->kind) {
  case TREE_RETURN:
    emit("\tmovl $0, %%eax");
    emit("\tret");
    break;
  default:
    fprintf(stderr, "unrecognized tree: %d\n", tree->kind);
    exit(1);
  }

  emit(".size main, .-main");
  emit(".section .note.GNU-stack, \"\", @progbits");
}

void compile(const char *prog) {
  Parser p;
  Tree *tree;

  parser_init(&p, prog);

  tree = parse_return(&p);
  expect_token(&p, TK_EOF);
  codegen(tree);
  tree_free(tree);
}

static char *read_stdin(size_t *read_len) {
  size_t cap, len, n;
  char *buf;

  cap = 4096;
  len = 0;
  buf = (char *)malloc(cap);
  if (!buf)
    oom();

  while ((n = fread(buf + len, 1, cap - len - 1, stdin)) > 0) {
    len += n;
    if (cap - len - 1 == 0) {
      char *tmp;
      cap *= 2;
      tmp = realloc(buf, cap);
      if (!tmp) {
        free(buf);
        return NULL;
      }

      buf = tmp;
    }
  }

  if (ferror(stdin)) {
    free(buf);
    return NULL;
  }

  buf[len] = '\0';
  if (read_len)
    *read_len = len;
  return buf;
}

int main(void) {
  char *input;

  input = read_stdin(/*read_len=*/NULL);
  if (!input) {
    oom();
  }
  compile(input);
  free(input);

  return 0;
}
