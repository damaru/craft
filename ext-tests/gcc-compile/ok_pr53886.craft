// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr53886.c
// tags: portable c89
// c-note: the dg -fpermissive option (implicit declarations) is
// c-note: dropped; ERR_put_error, i2d_EC_PRIVATEKEY and CRYPTO_free
// c-note: get extern "C" declarations with inferred signatures.
// c-note: The tag typedefs become the struct types directly; the
// c-note: X9_62_PENTANOMIAL declarator becomes a var global. The
// c-note: goto err is restructured with a failed flag; the 3 | 64
// c-note: style operands are hoisted (TI-39); pointer casts and
// c-note: field accesses through pointers are inside unsafe.
struct asn1_string_st {
    dummy_field: i32
}
struct bignum_st {
    dummy_field: i32
}
struct ec_group_st {
    dummy_field: i32
}
struct ec_key_st {
    group: ptr ec_group_st,
    priv_key: ptr bignum_st,
    enc_flag: c_uint
}
struct ec_privatekey_st {
    publicKey: ptr asn1_string_st
}
var X9_62_PENTANOMIAL: ec_key_st = ec_key_st { group: null, priv_key: null, enc_flag: 0 };
extern "C" {
    fn EC_PRIVATEKEY_new() -> ptr ec_privatekey_st;
    fn EC_PRIVATEKEY_free(k: ptr ec_privatekey_st) -> void;
    fn CRYPTO_realloc(p: ptr c_char, n: i32, file: ptr const c_char, line: i32) -> ptr c_uchar;
    fn CRYPTO_free(p: ptr void) -> void;
    fn ERR_put_error(lib: i32, func: i32, reason: i32, file: ptr const c_char, line: i32) -> void;
    fn i2d_EC_PRIVATEKEY(k: ptr ec_privatekey_st, out: ptr ptr c_uchar) -> i32;
}
fn i2d_ECPrivateKey(a: ptr ec_key_st, out: ptr ptr c_uchar) -> i32 {
    var ret: i32 = 0;
    var okv: i32 = 0;
    var buffer: ptr c_uchar = null;
    var buf_len: c_uint = 0;
    var tmp_len: c_uint = 0;
    var priv_key: ptr ec_privatekey_st = null;
    var failed: bool = false;
    var bad0: bool = false;
    unsafe {
        bad0 = (a == null) || ((*a).group == null) || ((*a).priv_key == null);
    }
    if (bad0) {
        var rsn: i32 = 3 | 64;
        ERR_put_error(16, 192, rsn, "", 1234);
        failed = true;
    }
    if (!failed) {
        priv_key = EC_PRIVATEKEY_new();
        if (priv_key == null) {
            var rsn2: i32 = 1 | 64;
            ERR_put_error(16, 192, rsn2, "", 1241);
            failed = true;
        }
    }
    if (!failed) {
        var enc: c_uint = 0;
        unsafe {
            enc = (*a).enc_flag;
        }
        if ((enc & (2 as c_uint)) == (0 as c_uint)) {
            var pk0: bool = false;
            unsafe {
                pk0 = (*priv_key).publicKey == null;
            }
            if (pk0) {
                failed = true;
            } else {
                var need: bool = tmp_len > buf_len;
                if (need) {
                    var bcast: ptr c_char = null;
                    var tmp_buffer: ptr c_uchar = null;
                    unsafe {
                        bcast = buffer as ptr c_char;
                        tmp_buffer = CRYPTO_realloc(bcast, tmp_len as i32, "", 1293);
                    }
                    buffer = tmp_buffer;
                }
            }
        }
    }
    if (!failed) {
        ret = i2d_EC_PRIVATEKEY(priv_key, out);
        okv = 1;
    }
    if (buffer != null) {
        var bv: ptr void = null;
        unsafe {
            bv = buffer as ptr void;
        }
        CRYPTO_free(bv);
    }
    if (priv_key != null) {
        EC_PRIVATEKEY_free(priv_key);
    }
    return if (okv != 0) { ret } else { 0 };
}
