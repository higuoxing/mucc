#include "common.h"

#include "lexer.h"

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
  size_t input_len;
  Lexer lexer;

  input = read_stdin(/*read_len=*/&input_len);
  if (!input) {
    oom();
  }

  lexer_init(&lexer, input, input_len);

  free(input);
  return 0;
}
