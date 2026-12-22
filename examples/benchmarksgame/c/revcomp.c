/* reverse-complement, portable C11 implementation. */
#include <stdio.h>
#include <stdlib.h>

static unsigned char complement(unsigned char c) {
    if (c >= 'a' && c <= 'z') c = (unsigned char)(c - 32);
    switch (c) {
        case 'A': return 'T';
        case 'B': return 'V';
        case 'C': return 'G';
        case 'D': return 'H';
        case 'G': return 'C';
        case 'H': return 'D';
        case 'K': return 'M';
        case 'M': return 'K';
        case 'N': return 'N';
        case 'R': return 'Y';
        case 'S': return 'S';
        case 'T': return 'A';
        case 'U': return 'A';
        case 'V': return 'B';
        case 'W': return 'W';
        case 'Y': return 'R';
        default: return c;
    }
}

struct buffer {
    unsigned char *data;
    size_t len, cap;
};

static void reserve(struct buffer *b, size_t extra) {
    if (b->len + extra <= b->cap) return;
    size_t cap = b->cap ? b->cap : 4096;
    while (cap < b->len + extra) cap *= 2;
    unsigned char *p = realloc(b->data, cap);
    if (!p) exit(1);
    b->data = p;
    b->cap = cap;
}

static void push(struct buffer *b, unsigned char c) {
    reserve(b, 1);
    b->data[b->len++] = c;
}

int main(void) {
    struct buffer input = {0}, out = {0};
    for (;;) {
        unsigned char chunk[8192];
        size_t n = fread(chunk, 1, sizeof(chunk), stdin);
        if (n == 0) break;
        reserve(&input, n);
        for (size_t i = 0; i < n; ++i) input.data[input.len++] = chunk[i];
    }

    size_t i = 0;
    while (i < input.len) {
        if (input.data[i] != '>') {
            i++;
            continue;
        }
        while (i < input.len && input.data[i] != '\n') {
            push(&out, input.data[i]);
            i++;
        }
        if (i < input.len) {
            push(&out, input.data[i]);
            i++;
        }
        size_t seq_start = i;
        size_t j = i;
        while (j < input.len) {
            if (input.data[j] == '>' && (j == seq_start || input.data[j - 1] == '\n')) break;
            j++;
        }
        size_t col = 0;
        size_t k = j;
        while (k > seq_start) {
            k--;
            unsigned char c = input.data[k];
            if (c == '\n' || c == '\r') continue;
            push(&out, complement(c));
            col++;
            if (col == 60) {
                push(&out, '\n');
                col = 0;
            }
        }
        if (col != 0) push(&out, '\n');
        i = j;
    }

    if (out.len > 0) fwrite(out.data, 1, out.len, stdout);
    free(out.data);
    free(input.data);
    return 0;
}
