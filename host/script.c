/* script.c - parse and load hand scripts (laptop only: uses stdio). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "script.h"

#define MAX_LINE 256
#define MAX_MM   9999

static int g_error_line;

int script_error_line(void) { return g_error_line; }

static int parse_flags(const char *tok, uint8_t *flags)
{
    for (; *tok; tok++) {
        switch (*tok) {
        case 'S': *flags |= SC_SWIPE; break;
        case 'M': *flags |= SC_MOTION; break;
        case 'B': *flags |= SC_BOOT; break;
        default:  return -1;
        }
    }
    return 0;
}

static int parse_number(const char *tok, long lo, long hi, long *out)
{
    char *end;
    long v = strtol(tok, &end, 10);
    if (*tok == '\0' || *end != '\0' || v < lo || v > hi)
        return -1;
    *out = v;
    return 0;
}

/* One line: 1 = a step, 0 = blank/comment, -1 = error. */
static int parse_line(char *line, step_t *st)
{
    char *hash = strchr(line, '#');
    if (hash)
        *hash = '\0';
    char *tok[4];
    int n = 0;
    for (char *t = strtok(line, " \t\r"); t && n < 4; t = strtok(NULL, " \t\r"))
        tok[n++] = t;
    if (n == 0)
        return 0;
    long ticks, mm = -1;
    if (n < 2 || n > 3 || parse_number(tok[0], 1, 65535, &ticks) != 0)
        return -1;
    if (strcmp(tok[1], "-") != 0 && parse_number(tok[1], 0, MAX_MM, &mm) != 0)
        return -1;
    *st = (step_t){ (uint16_t)ticks, (int16_t)mm, 0 };
    return n == 3 ? (parse_flags(tok[2], &st->flags) == 0 ? 1 : -1) : 1;
}

int script_parse(const char *text, step_t *out, int max)
{
    char line[MAX_LINE];
    int count = 0, lineno = 0;
    g_error_line = 0;
    while (*text) {
        size_t len = strcspn(text, "\n");
        lineno++;
        if (len >= sizeof line) {
            g_error_line = lineno;
            return -1;
        }
        memcpy(line, text, len);
        line[len] = '\0';
        text += len + (text[len] == '\n');
        step_t st;
        int r = parse_line(line, &st);
        if (r < 0 || (r > 0 && count >= max)) {
            g_error_line = lineno;
            return -1;
        }
        if (r > 0)
            out[count++] = st;
    }
    return count;
}

int script_load(const char *path, step_t *out, int max)
{
    FILE *f = fopen(path, "rb");
    if (!f) {
        g_error_line = 0;
        return -1;
    }
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *text = size >= 0 ? malloc((size_t)size + 1) : NULL;
    int count = -1;
    if (text && fread(text, 1, (size_t)size, f) == (size_t)size) {
        text[size] = '\0';
        count = script_parse(text, out, max);
    }
    free(text);
    fclose(f);
    return count;
}

int script_total_ticks(const step_t *steps, int n)
{
    int total = 0;
    for (int i = 0; i < n; i++)
        total += steps[i].ticks;
    return total;
}

const step_t *script_step_at(const step_t *steps, int n, int tick)
{
    for (int i = 0; i < n; i++) {
        if (tick < steps[i].ticks)
            return &steps[i];
        tick -= steps[i].ticks;
    }
    return NULL;
}
