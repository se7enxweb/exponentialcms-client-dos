/*
 * EXPREAD - a text-mode reader for an Exponential installation (DOS, 80x25, DJGPP conio).
 *
 *   EXPREAD <url> [location]        (location defaults to 2, the content root)
 *
 * The screen lists the children of a location. Up/Down, PgUp/PgDn, Home/End move; Enter reads the item (its title
 * and its string and rich text fields, wrapped to the screen); in the text, Up/Down/PgUp/PgDn scroll, Right or C
 * opens the item's children and Esc or Backspace goes back to the list. Backspace or Left in the list goes up to the
 * parent list; Esc leaves. Text is shown in code page 437.
 *
 * SPDX-FileCopyrightText: 2026 7x (se7enx.com), Exponential Foundation and 7x
 * SPDX-License-Identifier: MIT OR LGPL-2.1-or-later OR GPL-2.0-or-later
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <conio.h>

#include "exponential/exp_client.h"
#include "exponential/exp_cp437.h"

int _stklen = 1024 * 1024;   /* DJGPP: the stack (Mbed TLS wants more than the default) */

#define COLS 80
#define ROWS 25
#define LIST_TOP 3                 /* first list row (1-based) */
#define LIST_ROWS (ROWS - 4)       /* rows 3..23 */
#define MAX_DEPTH 32
#define MAX_LINES 2000

#define KEY_UP 0x148
#define KEY_DOWN 0x150
#define KEY_LEFT 0x14B
#define KEY_RIGHT 0x14D
#define KEY_PGUP 0x149
#define KEY_PGDN 0x151
#define KEY_HOME 0x147
#define KEY_END 0x14F
#define KEY_ENTER 13
#define KEY_ESC 27
#define KEY_BACK 8

#define ATTR_BAR 0x1F    /* white on blue */
#define ATTR_TEXT 0x07   /* grey on black */
#define ATTR_SEL 0x70    /* black on grey */
#define ATTR_DIM 0x08

static ExpClient *client;
static char site[COLS + 1];

/* ------------------------------------------------------------------ screen */

static int key(void)
{
    int c = getch();

    if (c == 0 || c == 0xE0) {
        return 0x100 | getch();   /* an extended key: its scan code */
    }
    return c;
}

/* A line of the screen, padded or cut to the width, in an attribute. Text is CP437 already. */
static void line_at(int row, int attr, const char *text)
{
    char buffer[COLS + 1];
    int n = (int) strlen(text);

    if (n > COLS - 1) {
        n = COLS - 1;   /* not the last column: the cursor would wrap on row 25 */
    }
    memset(buffer, ' ', COLS - 1);
    memcpy(buffer, text, (size_t) n);
    buffer[COLS - 1] = '\0';
    gotoxy(1, row);
    textattr(attr);
    cputs(buffer);
}

static void bars(const char *title, const char *help)
{
    line_at(1, ATTR_BAR, title);
    line_at(ROWS, ATTR_BAR, help);
}

static void status(const char *text)
{
    line_at(ROWS - 1, ATTR_DIM | 0x07, text);
}

/* A UTF-8 string as CP437, in a buffer of its own (two in turn). */
static const char *dos(const char *utf8)
{
    static char buffers[2][512];
    static int turn = 0;
    char *b = buffers[turn];

    turn ^= 1;
    strncpy(b, utf8 != NULL ? utf8 : "", sizeof(buffers[0]) - 1);
    b[sizeof(buffers[0]) - 1] = '\0';
    return exp_utf8_to_cp437(b);
}

/* ------------------------------------------------------------------ the text of an item */

typedef struct {
    char *lines[MAX_LINES];
    int count;
} Lines;

static void lines_free(Lines *l)
{
    int i;

    for (i = 0; i < l->count; i++) {
        free(l->lines[i]);
    }
    l->count = 0;
}

static void lines_add(Lines *l, const char *text, int len)
{
    char *s;

    if (l->count >= MAX_LINES || (s = (char *) malloc((size_t) len + 1)) == NULL) {
        return;
    }
    memcpy(s, text, (size_t) len);
    s[len] = '\0';
    l->lines[l->count++] = s;
}

/* Wraps CP437 text to width columns at spaces; a newline ends a line. */
static void wrap(Lines *l, const char *text, int width)
{
    const char *p = text, *start, *space;
    int n;

    while (*p != '\0') {
        start = p;
        space = NULL;
        n = 0;
        while (*p != '\0' && *p != '\n' && n < width) {
            if (*p == ' ') {
                space = p;
            }
            if (*p != '\r') {
                n++;
            }
            p++;
        }
        if (*p != '\0' && *p != '\n' && space != NULL) {
            p = space + 1;   /* break at the last space */
            lines_add(l, start, (int) (space - start));
        } else {
            lines_add(l, start, (int) (p - start));
            if (*p == '\n') {
                p++;
            }
        }
    }
}

static void item_text(const ExpContent *c, Lines *l)
{
    const ExpJson *f;
    const char *s;
    char *copy;
    char head[160];

    sprintf(head, "%.40s, content %ld, location %ld", dos(c->class_name), c->id,
            c->location != NULL ? c->location->id : c->main_location_id);
    wrap(l, head, COLS - 2);
    if (c->url != NULL) {
        wrap(l, dos(c->url), COLS - 2);
    }
    for (f = c->fields != NULL ? c->fields->child : NULL; f != NULL; f = f->next) {
        s = NULL;
        if (f->type == EXP_JSON_STRING) {
            s = f->string;
        } else if (f->type == EXP_JSON_OBJECT) {
            s = exp_json_string(exp_json_get(f, "text"), NULL);   /* a rich text field */
        }
        if (s == NULL || s[0] == '\0') {
            continue;
        }
        lines_add(l, "", 0);
        sprintf(head, "[%.60s]", f->key);
        lines_add(l, head, (int) strlen(head));
        copy = (char *) malloc(strlen(s) + 1);
        if (copy != NULL) {
            strcpy(copy, s);
            exp_utf8_to_cp437(copy);
            wrap(l, copy, COLS - 2);
            free(copy);
        }
    }
}

/* Shows the item; returns 1 when its children are wanted, 0 to go back to the list, -1 to quit. */
static int read_item(const ExpContent *c)
{
    static Lines l;
    int top = 0, i, k, result = 0;
    char title[COLS + 1];

    l.count = 0;
    item_text(c, &l);
    sprintf(title, " %.74s", dos(c->name));
    for (;;) {
        bars(title, " Up/Down PgUp/PgDn scroll   Right/C children   Esc back   F10 quit");
        textattr(ATTR_TEXT);
        for (i = 0; i < ROWS - 2; i++) {
            char row[COLS + 1];
            row[0] = ' ';
            row[1] = '\0';
            if (top + i < l.count) {
                strncat(row, l.lines[top + i], COLS - 3);
            }
            line_at(2 + i, ATTR_TEXT, row);
        }
        k = key();
        if (k == KEY_UP && top > 0) {
            top--;
        } else if (k == KEY_DOWN && top + ROWS - 2 < l.count) {
            top++;
        } else if (k == KEY_PGUP) {
            top = top > ROWS - 2 ? top - (ROWS - 2) : 0;
        } else if (k == KEY_PGDN && top + ROWS - 2 < l.count) {
            top += ROWS - 2;
        } else if (k == KEY_HOME) {
            top = 0;
        } else if (k == KEY_RIGHT || k == 'c' || k == 'C' || k == KEY_ENTER) {
            result = 1;
            break;
        } else if (k == KEY_ESC || k == KEY_BACK || k == KEY_LEFT) {
            result = 0;
            break;
        } else if (k == 0x144) {   /* F10 */
            result = -1;
            break;
        }
    }
    lines_free(&l);
    return result;
}

/* ------------------------------------------------------------------ the list */

static ExpContentPage *load(long location)
{
    char message[COLS + 1];
    ExpContentPage *page;

    sprintf(message, " Loading location %ld from %.50s ...", location, site);
    status(message);
    page = exp_list_children(client, location, NULL, NULL, 200, EXP_UNSET, NULL, NULL, NULL, NULL, EXP_UNSET, NULL);
    if (page == NULL) {
        sprintf(message, " %.76s", exp_client_error(client));
        status(message);
    }
    return page;
}

static void draw_list(const ExpContentPage *page, long location, int top, int sel, int depth)
{
    char title[COLS + 1], row[COLS + 1];
    int i;

    sprintf(title, " EXPREAD %s   %.40s   location %ld", EXP_CLIENT_VERSION, site, location);
    bars(title, depth > 1 ? " Up/Down move   Enter read   Backspace up   Esc quit"
                          : " Up/Down move   Enter read   Esc quit");
    line_at(2, ATTR_TEXT, "");
    for (i = 0; i < LIST_ROWS; i++) {
        long n = top + i;
        if (n < page->items_count) {
            const ExpContent *c = page->items[n];
            sprintf(row, " %-52.52s %-16.16s %6ld", dos(c->name), dos(c->class_identifier),
                    c->location != NULL ? c->location->id : c->main_location_id);
            line_at(LIST_TOP + i, n == sel ? ATTR_SEL : ATTR_TEXT, row);
        } else {
            line_at(LIST_TOP + i, ATTR_TEXT, "");
        }
    }
    sprintf(row, " %ld of %ld children", page->items_count, page->total);
    status(row);
}

int main(int argc, char **argv)
{
    long history[MAX_DEPTH];
    int depth = 1, top = 0, sel = 0, k, r;
    ExpContentPage *page, *below;
    const ExpContent *c;
    struct text_info saved;

    if (argc < 2) {
        fprintf(stderr, "EXPREAD %s - usage: EXPREAD <url> [location]\n", EXP_CLIENT_VERSION);
        return 2;
    }
    if (!exp_net_open()) {
        fprintf(stderr, "EXPREAD: %s\n", exp_net_error());
        return 1;
    }
    client = exp_client_new(argv[1]);
    if (client == NULL) {
        fprintf(stderr, "EXPREAD: not an http:// or https:// address: %s\n", argv[1]);
        return 2;
    }
    if (getenv("EXP_API_KEY") != NULL) {
        exp_client_set_api_key(client, getenv("EXP_API_KEY"));
    }
    if (getenv("EXP_SITEACCESS") != NULL) {
        exp_client_set_siteaccess(client, getenv("EXP_SITEACCESS"));
    }
    strncpy(site, argv[1], COLS);
    history[0] = argc > 2 ? atol(argv[2]) : 2;

    gettextinfo(&saved);
    _setcursortype(_NOCURSOR);
    textattr(ATTR_TEXT);
    clrscr();
    page = load(history[0]);
    if (page == NULL) {
        _setcursortype(_NORMALCURSOR);
        textattr(saved.attribute);
        gotoxy(1, ROWS);
        cputs("\r\n");
        fprintf(stderr, "EXPREAD: %s\n", exp_client_error(client));
        return 1;
    }
    for (;;) {
        draw_list(page, history[depth - 1], top, sel, depth);
        k = key();
        if (k == KEY_UP && sel > 0) {
            sel--;
        } else if (k == KEY_DOWN && sel + 1 < page->items_count) {
            sel++;
        } else if (k == KEY_PGUP) {
            sel = sel > LIST_ROWS ? sel - LIST_ROWS : 0;
        } else if (k == KEY_PGDN) {
            sel = sel + LIST_ROWS < page->items_count ? sel + LIST_ROWS : (int) page->items_count - 1;
        } else if (k == KEY_HOME) {
            sel = 0;
        } else if (k == KEY_END) {
            sel = (int) page->items_count - 1;
        } else if (k == KEY_ENTER && sel < page->items_count) {
            c = page->items[sel];
            r = read_item(c);
            if (r < 0) {
                break;
            }
            if (r == 1 && depth < MAX_DEPTH) {
                long id = c->location != NULL ? c->location->id : c->main_location_id;
                below = load(id);
                if (below != NULL && below->items_count > 0) {
                    exp_free(page);
                    page = below;
                    history[depth++] = id;
                    sel = top = 0;
                } else if (below != NULL) {
                    exp_free(below);
                    status(" This item has no children.");
                    key();
                } else {
                    key();
                }
            }
        } else if ((k == KEY_BACK || k == KEY_LEFT) && depth > 1) {
            below = load(history[depth - 2]);
            if (below != NULL) {
                exp_free(page);
                page = below;
                depth--;
                sel = top = 0;
            } else {
                key();
            }
        } else if (k == KEY_ESC || k == 0x144) {
            break;
        }
        if (sel < 0) {
            sel = 0;
        }
        if (sel < top) {
            top = sel;
        } else if (sel >= top + LIST_ROWS) {
            top = sel - LIST_ROWS + 1;
        }
    }
    exp_free(page);
    exp_client_free(client);
    exp_net_close();
    textattr(saved.attribute);
    clrscr();
    _setcursortype(_NORMALCURSOR);
    return 0;
}
