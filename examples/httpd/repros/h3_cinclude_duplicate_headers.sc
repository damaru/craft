// Repro: cinclude of nghttp3.h and ngtcp2.h in one unit produces duplicate
// declarations for shared system typedefs/functions (E201: 'wchar_t' is
// already declared, ...). Observed with unqualified cinclude + an extern "C"
// block (the combination needed to name opaque handles).
cinclude("nghttp3/nghttp3.h");
cinclude("ngtcp2/ngtcp2.h");
extern "C" {
    type nghttp3_conn;
    type ngtcp2_conn;
}
fn main() -> i32 { return 0; }
