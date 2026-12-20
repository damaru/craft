// ffi/h3_ngtcp2.sc: HTTP/3 / QUIC adapter capability gate.
//
// The optional HTTP/3 variant requires ngtcp2 + nghttp3 + OpenSSL QUIC/TLS
// 1.3 integration. On this compiler tree that adapter cannot be written in
// SafeC FFI without bypassing missing cinclude functionality:
//   * ngtcp2's public entry points (ngtcp2_conn_server_new, ngtcp2_conn_read_pkt,
//     ngtcp2_conn_writev_stream, ...) are function-like C macros and are not
//     translated by cinclude (Q67);
//   * ngtcp2_callbacks / nghttp3_callbacks contain C function-pointer fields,
//     which cinclude does not translate, so the structs are not constructible
//     or usable from SafeC;
//   * including both ngtcp2.h and nghttp3.h through cinclude in one unit
//     produces duplicate declarations (E201) for common C typedefs.
// The libraries are detected by build.sh, but the variant is reported
// unavailable rather than faked or worked around with a C shim. See
// PORTING-REPORT.md and repros/ for exact diagnostics.
//
// This module is safe SafeC and exposes only the capability report.

pub enum H3Availability {
    Unavailable,
}

pub struct H3Status {
    pub availability: H3Availability,
    pub reason: str(static),
}

pub fn H3Status.current() -> H3Status {
    return H3Status {
        availability: H3Availability.Unavailable,
        reason: "ngtcp2/nghttp3 cinclude blockers: function-like macros untranslatable; callback structs untranslatable; duplicate cinclude headers (E201)",
    };
}

pub fn reason() -> str(static) {
    const s: H3Status = H3Status.current();
    return s.reason;
}
