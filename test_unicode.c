#include "unicode.c"

#include <assert.h>

static void check_unicode_decoding(const char *input, size_t available,
                                   bool expected, u32 expected_cp,
                                   size_t expected_len) {
  u32 cp;
  cp = 0xffffffff;
  size_t len = 0xffffffff;

  assert(decode_unicode(input, available, &cp, &len) == expected);

  if (expected) {
    assert(cp == expected_cp);
    assert(len == expected_len);
  } else {
    assert(cp == 0xffffffff);
    assert(len == 0xffffffff);
  }
}

int main() {
  /* utf-8 decoding */
  check_unicode_decoding("", 0, false, 0, 0);
  check_unicode_decoding("\0", 1, true, 0, 1);
  check_unicode_decoding("H\0", 2, true, (u32)'H', 1);
  check_unicode_decoding("\xcf\x80", 2, true, 0x03c0, 2);     /* 'π' */
  check_unicode_decoding("\xe4\xbd\xa0", 3, true, 0x4f60, 3); /* '你' */
  check_unicode_decoding("\xe5\xa5\xbd", 3, true, 0x597d, 3); /* '好' */

  /* Largest scalar value. */
  check_unicode_decoding("\xf4\x8f\xbf\xbf", 4, true, 0x10ffff, 4);

  /* Invalid leading and continuation bytes. */
  check_unicode_decoding("\x80", 1, false, 0, 0);
  check_unicode_decoding("\xff", 1, false, 0, 0);
  check_unicode_decoding("\xe2\x28\xa1", 3, false, 0, 0);

  /* Overlong encodings */
  check_unicode_decoding("\xc0\xaf", 2, false, 0, 0);
  check_unicode_decoding("\xe0\x80\xaf", 3, false, 0, 0);
  check_unicode_decoding("\xf0\x80\x80\xaf", 4, false, 0, 0);

  /* Surrogate and value above U+10ffff. */
  check_unicode_decoding("\xed\xa0\x80", 3, false, 0, 0);
  check_unicode_decoding("\xf4\x90\x80\x80", 4, false, 0, 0);

  /* Truncated input. */
  check_unicode_decoding("\xcf", 1, false, 0, 0);
  check_unicode_decoding("\xf0\x9f\x98", 3, false, 0, 0);

  /* xid_start / xid_continue */
  assert(is_xid_start('A'));
  assert(is_xid_start('z'));
  assert(is_xid_start(0x03c0));
  assert(!is_xid_start('0'));
  assert(!is_xid_start('_'));
  assert(!is_xid_start('+'));
  assert(is_xid_continue('A'));
  assert(is_xid_continue('z'));
  assert(is_xid_continue(0x03c0));
  assert(is_xid_continue('0'));
  assert(is_xid_continue('_'));

  printf("All unicode tests passed\n");
}
