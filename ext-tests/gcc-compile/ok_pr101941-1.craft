// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr101941-1.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: the __error__/__noreturn__ attributes on the overflow and
// c-note: panic prototypes are dropped, and the bodiless C
// c-note: prototypes become extern "C" declarations. The
// c-note: __OPTIMIZE__ branch is kept; __builtin_object_size is
// c-note: rewritten as the unknown size (unsigned)-1, as the builtin
// c-note: returns for this pointer. __func__ becomes the literal
// c-note: function name. Assignments to the local ctx array element
// c-note: are made inside unsafe.
struct crypto_aes_ctx {
    key_dec: [128]c_char
}
extern "C" {
    fn __write_overflow() -> void;
    fn __write_overflow1() -> void;
    fn aes_encrypt(ctx: ptr void) -> void;
    fn fortify_panic(s: ptr const c_char) -> void;
}
var rfc4106_set_hash_subkey_hash_subkey: i32 = 0;
fn rfc4106_set_hash_subkey(ctx: ptr crypto_aes_ctx) -> ptr c_char {
    var a_ptr: ptr void = null;
    unsafe {
        a_ptr = (&(*ctx).key_dec[0]) as ptr void;
    }
    var p_size: c_uint = (0 as c_uint) - (1 as c_uint);
    if (p_size < 16) {
        __write_overflow1();
        fortify_panic("rfc4106_set_hash_subkey");
    }
    if (p_size < 32) {
        __write_overflow();
        fortify_panic("rfc4106_set_hash_subkey");
    }
    var cv: ptr void = null;
    unsafe {
        cv = ctx as ptr void;
    }
    aes_encrypt(cv);
    var r: ptr c_char = null;
    unsafe {
        r = (&(*ctx).key_dec[0]) as ptr c_char;
    }
    return r;
}
var gg: (ptr crypto_aes_ctx) -> ptr c_char = rfc4106_set_hash_subkey;
fn a() -> void {
    var ctx: crypto_aes_ctx = crypto_aes_ctx { key_dec: [0, ..] };
    var cp: ptr crypto_aes_ctx = (&ctx) as ptr crypto_aes_ctx;
    var r: ptr c_char = rfc4106_set_hash_subkey(cp);
}
fn b() -> void {
    var ctx: crypto_aes_ctx = crypto_aes_ctx { key_dec: [0, ..] };
    unsafe {
        ctx.key_dec[0] = (0 as c_char);
    }
    var cp: ptr crypto_aes_ctx = (&ctx) as ptr crypto_aes_ctx;
    var r: ptr c_char = rfc4106_set_hash_subkey(cp);
}
