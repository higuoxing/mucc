#ifndef MUCC_UNICODE_H
#define MUCC_UNICODE_H

#include "common.h"

extern bool decode_unicode(const char *input, size_t available, u32 *cp,
                           size_t *len);

extern bool is_xid_start(u32 cp);
extern bool is_xid_continue(u32 cp);

#endif /* MUCC_UNICODE_H */
