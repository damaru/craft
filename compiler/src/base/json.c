#include "json.h"

static bool cont(unsigned char c, unsigned char lo, unsigned char hi) {
    return c >= lo && c <= hi;
}

static size_t utf8_len(const unsigned char *s) {
    unsigned char c = s[0];
    unsigned char lo = 0x80, hi = 0xbf;
    size_t n;

    if (c >= 0xc2 && c <= 0xdf) {
        n = 2;
    } else if (c >= 0xe0 && c <= 0xef) {
        n = 3;
        if (c == 0xe0)
            lo = 0xa0;
        else if (c == 0xed)
            hi = 0x9f;
    } else if (c >= 0xf0 && c <= 0xf4) {
        n = 4;
        if (c == 0xf0)
            lo = 0x90;
        else if (c == 0xf4)
            hi = 0x8f;
    } else {
        return 0;
    }
    if (!cont(s[1], lo, hi))
        return 0;
    for (size_t i = 2; i < n; i++)
        if (!cont(s[i], 0x80, 0xbf))
            return 0;
    return n;
}

void json_escape(FILE *out, const char *str) {
    const unsigned char *s = (const unsigned char *)str;

    for (; *s; s++) {
        unsigned char c = *s;
        if (c >= 0x80) {
            size_t n = utf8_len(s);
            if (!n) {
                fputs("\\ufffd", out);
                continue;
            }
            fwrite(s, 1, n, out);
            s += n - 1;
            continue;
        }
        switch (c) {
        case '"': fputs("\\\"", out); break;
        case '\\': fputs("\\\\", out); break;
        case '\n': fputs("\\n", out); break;
        case '\t': fputs("\\t", out); break;
        case '\r': fputs("\\r", out); break;
        default:
            if (c < 0x20)
                fprintf(out, "\\u%04x", (unsigned)c);
            else
                fputc(c, out);
        }
    }
}

void json_str(FILE *out, const char *s) {
    fputc('"', out);
    json_escape(out, s);
    fputc('"', out);
}
