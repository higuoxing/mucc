#include "lexer.h"
#include "unicode.h"

static bool lexer_read_identifier(Lexer *l, Token *tok);
static bool lexer_read_pp_number(Lexer *l, Token *tok);
static bool lexer_read_punctuator(Lexer *l, Token *tok);

void lexer_init(Lexer *l, const char *prog, size_t len) {
  l->curr = prog;
  l->end = prog + len;
}

Token lexer_next_token(Lexer *l) {
  Token tok;

  while (isspace((unsigned char)l->curr[0]))
    l->curr++;

  if (lexer_read_identifier(l, &tok))
    return tok;

  if (lexer_read_pp_number(l, &tok))
    return tok;

  if (lexer_read_punctuator(l, &tok))
    return tok;

  switch (l->curr[0]) {
  case '\0':
    return (Token){.kind = TK_EOF, .start = l->curr, .len = 0};

  case ';':
    return (Token){.kind = TK_SEMICOLON, .start = l->curr++, .len = 1};

  default:
    return (Token){.kind = TK_UNKNOWN, .start = l->curr++, .len = 1};
  }
}

Token lexer_peek_token(Lexer *l) {
  Lexer tmp;

  /* Copy the lexer state. */
  tmp = *l;
  return lexer_next_token(&tmp);
}

#if 0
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
#endif

/*
 * C23: 6.4.2.1
 * identifier:
 *   identifier-start
 *   identifier identifier-continue
 *
 * identifier-start:
 *   nondigit
 *   XID_Start character
 *   universal character name of class XID_Start
 *
 * identifier-continue:
 *   digit
 *   nondigit
 *   XID_Continue character
 *   universal character name of class XID_Continue
 *
 * nondigit: one of
 *   _ a b c d e f g h i j k l m
 *     n o p q r s t u v w x y z
 *     A B C D E F G H I J K L M
 *     N O P Q R S T U V W X Y Z
 *
 * digit: one of
 *   0 1 2 3 4 5 6 7 8 9
 *
 * TODO: 6.4.2.1 normalization form C (NFC) validation
 */
static inline bool is_nondigit(u32 cp) {
  return cp == '_' || ((cp >= 'a' && cp <= 'z') || (cp >= 'A' && cp <= 'Z'));
}
static inline bool is_identifier_start(u32 cp) {
  return is_nondigit(cp) || is_xid_start(cp);
}
static inline bool is_identifier_continue(u32 cp) {
  return is_nondigit(cp) || isdigit(cp) || is_xid_continue(cp);
}
static bool lexer_read_identifier(Lexer *l, Token *tok) {
  const char *start, *end;
  u32 cp;
  size_t width;

  start = end = l->curr;

  if (end == l->end)
    return false;

  if (!decode_unicode(end, (size_t)(l->end - end), &cp, &width)) {
    fprintf(stderr, "error: invalid utf-8\n");
    exit(1);
  }

  if (!is_identifier_start(cp))
    return false;
  end += width;

  while (end < l->end) {
    if (!decode_unicode(end, (size_t)(l->end - end), &cp, &width)) {
      fprintf(stderr, "error: invalid utf-8\n");
      exit(1);
    }

    if (!is_identifier_continue(cp))
      break;

    end += width;
  }

  tok->kind = TK_IDENTIFIER;
  tok->start = start;
  tok->len = end - start;

  l->curr = end;
  return true;
}

/*
 * C23: 6.4.8
 * pp-number:
 *   digit
 *   . digit
 *   pp-number identifier-continue
 *   pp-number ' digit
 *   pp-number ' nondigit
 *   pp-number e sign
 *   pp-number E sign
 *   pp-number p sign
 *   pp-number P sign
 *   pp-number .
 */
static inline bool is_sign(unsigned char c) { return c == '+' || c == '-'; }
static inline bool is_exponent_marker(unsigned char c) {
  return c == 'E' || c == 'e' || c == 'P' || c == 'p';
}
static bool lexer_read_pp_number(Lexer *l, Token *tok) {
  const char *start, *end;

  start = end = l->curr;
  if (!isdigit((unsigned char)end[0]) &&
      !(end[0] == '.' && isdigit((unsigned char)end[1])))
    return false;

  ++end;

  for (;;) {
    if (is_exponent_marker((unsigned char)end[0]) && is_sign(end[1]))
      end += 2;
    else if (is_identifier_continue((unsigned char)end[0]) || end[0] == '.')
      ++end;
    else if (end[0] == '\'' && (isdigit((unsigned char)end[1]) ||
                                is_nondigit((unsigned char)end[1])))
      end += 2;
    else
      break;
  }

  tok->kind = TK_PP_NUMBER;
  tok->start = start;
  tok->len = end - start;
  l->curr = end;
  return true;
}

/*
 * C23: 6.4.6
 * punctuator: one of
 *   [  ]  (  )  {   }    .   ->
 *   ++ -- &  *  +   -    ~   !
 *   /  %  << >> <   >    <=  >=  == != ^  |  && ||
 *   ?  :  :: ;  ...
 *   =  *= /= %= +=  -=   <<= >>= &= ^= |=
 *   ,  #  ##
 *   <: :> <% %> %:  %:%:
 */
static bool lexer_read_punctuator(Lexer *l, Token *tok) {
  const char *start;

  start = l->curr;

  switch (start[0]) {
  case '[':
    tok->kind = TK_LBRACKET;
    tok->start = start;
    tok->len = 1;
    break;
  case ']':
    tok->kind = TK_RBRACKET;
    tok->start = start;
    tok->len = 1;
    break;
  case '(':
    tok->kind = TK_LPAREN;
    tok->start = start;
    tok->len = 1;
    break;
  case ')':
    tok->kind = TK_RPAREN;
    tok->start = start;
    tok->len = 1;
    break;
  case '{':
    tok->kind = TK_LBRACE;
    tok->start = start;
    tok->len = 1;
    break;
  case '}':
    tok->kind = TK_RBRACE;
    tok->start = start;
    tok->len = 1;
    break;
  case '.': /* '.' or '...' */
    tok->kind = TK_DOT;
    tok->len = 1;
    if ((size_t)(l->end - start) >= 3 && start[1] == '.' && start[2] == '.') {
      tok->kind = TK_ELLIPSIS;
      tok->len = 3;
    }
    tok->start = start;
    break;
  case '-': /* '->' or '--' or '-' or '-=' */
  case '+': /* '++' or '+' or '+=' */
  case '&': /* '&' or '&&' or '&=' */
  case '*': /* '*' or '*=' */
  case '~':
  case '!': /* '!' or '!=' */
  case '/': /* '/' or '/=' */
  case '%': /* '%' or '%=' or '%>' or '%:' or '%:%:' */
  case '<': /* '<<' or '<' or '<=' or '<<=' or '<:' or '<%' */
  case '>': /* '>>' or '>' or '>=' or '>>=' */
  case '=': /* '==' or '=' */
  case '^': /* '^' or '^=' */
  case '|': /* '|' or '||' or '|=' */
  case '?': /* '?' */
  case ':': /* ':' or '::' or ':>' */
  case ';':
  case ',':
  case '#': /* '#' or '##' */
    
  default:
    return false;
  }

  l->curr += tok->len;
  return true;
}
