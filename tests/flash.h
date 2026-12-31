/* the sector, in the tests and the picture tools: src/keep.c's host */
#ifndef TEST_FLASH_H
#define TEST_FLASH_H
#include <string.h>
#include "ui.h"
static unsigned char fl_[4096]; static int fl_n, fl_no, fl_bad;   /* writes; no flash; a chip that takes nothing */
int kp_read(unsigned char *b, unsigned n) { if (fl_no) return 0; memcpy(b, fl_, n); return 1; }
int kp_write(const unsigned char *b, unsigned n) { if (fl_bad) return 0; memset(fl_, 255, sizeof fl_); memcpy(fl_, b, n); memcpy(fl_ + SC_AT, sc_im, SC_LEN); fl_n++; return 1; }
int sc_read(unsigned char *b, unsigned n) { if (fl_no) return 0; memcpy(b, fl_ + SC_AT, n); return 1; }
#endif
