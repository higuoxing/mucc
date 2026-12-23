#include "lexer.c"
#include "lexer.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static Token toks[128];
static size_t tok_len;

void check_tokens(const char *src, size_t src_len, const Token *expected_toks,
                  size_t expected_tok_len) {
  Lexer l;

  lexer_init(&l, src, src_len);
  memset(&toks, 0, sizeof(Token) * 128);
  tok_len = 0;

  for (size_t i = 0; i < expected_tok_len; ++i) {
    Token actual;

    actual = lexer_next_token(&l);
    assert(actual.kind == expected_toks[i].kind);
    assert(actual.len == expected_toks[i].len);

    if (actual.len > 0)
      assert(memcmp(actual.start, expected_toks[i].start, actual.len) == 0);

    assert(actual.kind != TK_EOF || i + 1 == expected_tok_len);
  }

  assert(expected_tok_len > 0);
  assert(expected_toks[expected_tok_len - 1].kind == TK_EOF);
}

int main() {
  const char *prog;
  Token expected[128];

  prog = "return;";
  expected[0] = (Token){.kind = TK_IDENTIFIER, .start = "return", .len = 6};
  expected[1] = (Token){.kind = TK_SEMICOLON, .start = ";", .len = 1};
  expected[2] = (Token){.kind = TK_EOF, .start = "", .len = 0};
  check_tokens(prog, strlen(prog), (const Token *)&expected, 3);

  prog = "abc;";
  expected[0] = (Token){.kind = TK_IDENTIFIER, .start = "abc", .len = 3};
  expected[1] = (Token){.kind = TK_SEMICOLON, .start = ";", .len = 1};
  expected[2] = (Token){.kind = TK_EOF, .start = "", .len = 0};
  check_tokens(prog, strlen(prog), (const Token *)&expected, 3);

  prog = "π;";
  expected[0] = (Token){.kind = TK_IDENTIFIER, .start = "π", .len = 2};
  expected[1] = (Token){.kind = TK_SEMICOLON, .start = ";", .len = 1};
  expected[2] = (Token){.kind = TK_EOF, .start = "", .len = 0};
  check_tokens(prog, strlen(prog), (const Token *)&expected, 3);

  prog = "您好;";
  expected[0] = (Token){.kind = TK_IDENTIFIER, .start = "您好", .len = 6};
  expected[1] = (Token){.kind = TK_SEMICOLON, .start = ";", .len = 1};
  expected[2] = (Token){.kind = TK_EOF, .start = "", .len = 0};
  check_tokens(prog, strlen(prog), (const Token *)&expected, 3);

  prog = "\\U000003c0;";
  expected[0] =
      (Token){.kind = TK_IDENTIFIER, .start = "\\U000003c0", .len = 10};
  expected[1] = (Token){.kind = TK_SEMICOLON, .start = ";", .len = 1};
  expected[2] = (Token){.kind = TK_EOF, .start = "", .len = 0};
  check_tokens(prog, strlen(prog), (const Token *)&expected, 3);

  prog = "\\u03c0;";
  expected[0] = (Token){.kind = TK_IDENTIFIER, .start = "\\u03c0", .len = 6};
  expected[1] = (Token){.kind = TK_SEMICOLON, .start = ";", .len = 1};
  expected[2] = (Token){.kind = TK_EOF, .start = "", .len = 0};
  check_tokens(prog, strlen(prog), (const Token *)&expected, 3);

  prog = "return .5;";
  expected[0] = (Token){.kind = TK_IDENTIFIER, .start = "return", .len = 6};
  expected[1] = (Token){.kind = TK_PP_NUMBER, .start = ".5", .len = 2};
  expected[2] = (Token){.kind = TK_SEMICOLON, .start = ";", .len = 1};
  expected[3] = (Token){.kind = TK_EOF, .start = "", .len = 0};
  check_tokens(prog, strlen(prog), (const Token *)&expected, 4);

  prog = ".5'321'123";
  expected[0] = (Token){.kind = TK_PP_NUMBER, .start = ".5'321'123", .len = 10};
  expected[1] = (Token){.kind = TK_EOF, .start = "", .len = 0};
  check_tokens(prog, strlen(prog), (const Token *)&expected, 2);

  prog = ".";
  expected[0] = (Token){.kind = TK_DOT, .start = ".", .len = 1};
  expected[1] = (Token){.kind = TK_EOF, .start = "", .len = 0};
  check_tokens(prog, strlen(prog), (const Token *)&expected, 2);

  prog = "....";
  expected[0] = (Token){.kind = TK_ELLIPSIS, .start = "...", .len = 3};
  expected[1] = (Token){.kind = TK_DOT, .start = ".", .len = 1};
  expected[2] = (Token){.kind = TK_EOF, .start = "", .len = 0};
  check_tokens(prog, strlen(prog), (const Token *)&expected, 3);
  printf("All lexer tests passed\n");
}
