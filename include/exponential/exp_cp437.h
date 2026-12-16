/*
 * exp_cp437.h - UTF-8 to the DOS screen's code page 437 (the IBM PC character set).
 *
 * SPDX-FileCopyrightText: 2026 7x (se7enx.com), Exponential Foundation and 7x
 * SPDX-License-Identifier: MIT OR LGPL-2.1-or-later OR GPL-2.0-or-later
 */
#ifndef EXPONENTIAL_EXP_CP437_H
#define EXPONENTIAL_EXP_CP437_H

#ifdef __cplusplus
extern "C" {
#endif

/* UTF-8 to code page 437 in place: characters that page does not have become '?'. Returns text. */
char *exp_utf8_to_cp437(char *text);

#ifdef __cplusplus
}
#endif

#endif
