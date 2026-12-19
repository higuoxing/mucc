#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum { TK_UNKNOWN = -1, TK_RETURN, TK_SEMICOLON, TK_EOF } TokenKind;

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
    DECL_KW(TK_RETURN, "return"),
};

typedef struct {
  const char *cursor;
} Lexer;

static void oom(void) {
  fprintf(stderr, "oom\n");
  exit(1);
}

void lexer_init(Lexer *l, const char *prog) { l->cursor = prog; }

Token lexer_next_token(Lexer *l) {
  while (isspace((unsigned char)*l->cursor))
    l->cursor++;

  switch (*(l->cursor)) {
  case '\0':
    return (Token){.kind = TK_EOF, .start = l->cursor, .len = -1};

  case ';': {
    Token tok;
    tok.kind = TK_SEMICOLON;
    tok.start = l->cursor;
    tok.len = 1;
    l->cursor += 1;
    return tok;
  }

  default: {
    size_t kw_idx;
    size_t keywords_num;

    keywords_num = sizeof(builtin_keywords) / sizeof(Keyword);

    for (kw_idx = 0; kw_idx < keywords_num; ++kw_idx) {
      Keyword kw;
      kw = builtin_keywords[kw_idx];
      if (strncmp(l->cursor, kw.literal, kw.len) == 0) {
        Token tok;
        tok.kind = kw.kind;
        tok.start = l->cursor;
        tok.len = kw.len;
        l->cursor += kw.len;
        return tok;
      }
    }

    return (Token){.kind = TK_UNKNOWN, .start = l->cursor, .len = 1};
  }
  }

  return (Token){.kind = TK_UNKNOWN, .start = l->cursor, .len = 1};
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

  return 0;
}
