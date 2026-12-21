/* cinc_cb.h - cinclude fixture for function-pointer typedefs, anonymous
   union typedefs, variadic callbacks, nested anonymous unions, and a
   forwarding function-like macro. */

#ifndef SC_CINC_CB_H
#define SC_CINC_CB_H

typedef struct cinc_cb_ctx cinc_cb_ctx;
typedef int (*cinc_event_cb)(cinc_cb_ctx *ctx, int value);
typedef void (*cinc_log_cb)(cinc_cb_ctx *ctx, const char *msg, ...);

typedef union {
    int i;
    double d;
} cinc_frame_union;

typedef union {
    int i;
    float f;
} cinc_inner_union;

typedef struct {
    cinc_inner_union u;
    int tag;
} cinc_anon_holder;

typedef struct cinc_callbacks {
    cinc_event_cb on_event;
    cinc_log_cb on_log;
} cinc_callbacks;

typedef struct cinc_settings {
    cinc_log_cb on_log;
    unsigned long limit;
} cinc_settings;

#define CINC_FWD_VERSION 3
int cinc_take_versioned(int version, cinc_event_cb cb, int value);
#define cinc_take(cb, value) cinc_take_versioned(CINC_FWD_VERSION, (cb), (value))

void cinc_default_versioned(int version, struct cinc_settings *s);
#define cinc_setting_default(s) cinc_default_versioned(1, (s))

#endif
