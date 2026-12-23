#include "unicode.h"
#include "unicode_tables.h"

static bool decode_ucn(const char *input, size_t available, u32 *cp,
                       size_t *len);
static bool decode_utf8(const char *input, size_t available, u32 *cp,
                        size_t *len);

bool decode_unicode(const char *input, size_t available, u32 *cp, size_t *len) {
  if (available < 1)
    return false;

  if (input[0] == '\\')
    return decode_ucn(input, available, cp, len);
  return decode_utf8(input, available, cp, len);
}

static inline int hex_digit_val(unsigned char c) {
  if (c >= '0' && c <= '9')
    return c - '0';
  if (c >= 'a' && c <= 'f')
    return c - 'a' + 10;
  if (c >= 'A' && c <= 'F')
    return c - 'A' + 10;
  return -1;
}

static bool decode_ucn(const char *input, size_t available, u32 *cp,
                       size_t *len) {
  const unsigned char *p;
  u32 val;
  size_t digits;

  p = (const unsigned char *)input;
  /* \uXXXX or \UXXXXXXXX requires at least 6 or 10 bytes. */
  if (available < 2 || p[0] != '\\')
    return false;

  if (p[1] == 'u')
    digits = 4;
  else if (p[1] == 'U')
    digits = 8;
  else
    return false;

  if (available < digits + 2)
    return false;

  val = 0;

  for (size_t i = 0; i < digits; ++i) {
    int digit;

    digit = hex_digit_val(p[i + 2]);
    if (digit < 0)
      return false;

    val = (val << 4) | (u32)digit;
  }

  if ((val >= 0xd800 && val <= 0xdfff) || val > 0x10ffff)
    return false;

  *cp = val;
  *len = digits + 2;
  return true;
}

static bool decode_utf8(const char *input, size_t available, u32 *cp,
                        size_t *len) {
  const unsigned char *p;
  u32 val, minimum;
  size_t width;

  if (available == 0)
    return false;

  p = (const unsigned char *)input;
  /*
   * U+0000 ~ U+007F
   * pattern: 0xxxxxxx
   */
  if (p[0] <= 0x7f) {
    *cp = p[0];
    *len = 1;
    return true;
  }

  if (p[0] >= 0xc0 && p[0] <= 0xdf) {
    /*
     * U+0080  ~ U+07FF
     * pattern: 110xxxxx 10xxxxxx
     */
    width = 2;
    val = p[0] & 0x1f;
    minimum = 0x80;
  } else if (p[0] >= 0xe0 && p[0] <= 0xef) {
    /*
     * U+0800  ~ U+FFFF, excluding surrogates
     * pattern: 1110xxxx 10xxxxxx 10xxxxxx
     */
    width = 3;
    val = p[0] & 0x0f;
    minimum = 0x0800;
  } else if (p[0] >= 0xf0 && p[0] <= 0xf7) {
    /*
     * U+10000 ~ U+10FFFF
     * pattern: 11110xxx 10xxxxxx 10xxxxxx 10xxxxxx
     */
    width = 4;
    val = p[0] & 0x07;
    minimum = 0x010000;
  } else {
    return false;
  }

  if (available < width)
    return false;

  for (size_t i = 1; i < width; ++i) {
    if ((p[i] & 0xc0) != 0x80)
      return false;

    val = (val << 6) | (p[i] & 0x3f);
  }

  /* Reject invalid encodings. */
  if (val < minimum || (val >= 0xd800 && val <= 0xdfff) || val > 0x10ffff)
    return false;

  *cp = val;
  *len = width;
  return true;
}

static bool in_ranges(u32 cp, const UnicodeRange *ranges, size_t len) {
  size_t lo, hi;

  lo = 0;
  hi = len;

  while (lo < hi) {
    size_t mid;

    mid = lo + ((hi - lo) >> 1);

    if (cp < ranges[mid].first)
      hi = mid;
    else if (cp > ranges[mid].last)
      lo = mid + 1;
    else
      return true;
  }

  return false;
}

bool is_xid_start(u32 cp) {
  return in_ranges(cp, xid_start_ranges,
                   sizeof(xid_start_ranges) / sizeof(UnicodeRange));
}

bool is_xid_continue(u32 cp) {
  return in_ranges(cp, xid_continue_ranges,
                   sizeof(xid_continue_ranges) / sizeof(UnicodeRange));
}
