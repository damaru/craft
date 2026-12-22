/* h2_abi.h: minimal opaque C ABI typedefs for the nghttp2 adapter.
 * The full nghttp2 header cannot be used directly through cinclude here:
 * its callback typedefs are untranslatable C function types (Q67) and its
 * anonymous-union frame typedef is emitted with a Craft-mangled name. The
 * adapter therefore declares the handful of opaque types it passes by pointer
 * and hand-writes the function prototypes with C-ABI-compatible types. */
#ifndef HTTPD_H2_ABI_H
#define HTTPD_H2_ABI_H

typedef struct nghttp2_session nghttp2_session;
typedef struct nghttp2_session_callbacks nghttp2_session_callbacks;
typedef union nghttp2_frame nghttp2_frame;

#endif
