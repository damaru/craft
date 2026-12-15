// q: Q200
// ISS-662: a compile-time cast of an enum value read 0 for every variant.  The
// interpreter's cast (ct_cast, src/ct/arith.c) converted only CV_INT and let
// every other value fall through to a zero, so `E.B as u32` gave 0 in a
// `comptime fn` while the run-time cast gave the discriminant, and
// `meta.token_kind(t) as u32` gave 0 for every token.  An enum value now
// converts to its variant's discriminant (Q200), read at the underlying
// type's width and signedness -- the value the emitted C conversion produces:
//   E: i32  { A = 1, B = 2 }   E.B as u32   == 2
//   P        { A = 5, B }      P.B as i32   == 6   (no `: T`; B is index 1)
//   U: u8   { A = 200, B }     U.A as u32   == 200
//   N: i32  { A = -1, B = 2 }  N.A as u64   == 2^64-1 (sign-extended)
// and the token walk counts the Literal children by casting token_kind to u32
// (TokenKind declares Ident, Literal, ... so Literal is 1).
use m = include("../../std/meta.sc");

enum E: i32 { A = 1, B = 2 }
enum P { A = 5, B }
enum U: u8 { A = 200, B }
enum N: i32 { A = -1, B = 2 }

comptime fn e_cast() -> u32 { return E.B as u32; }
comptime fn p_cast() -> i32 { return P.B as i32; }
comptime fn u_cast() -> u32 { return U.A as u32; }
comptime fn n_cast() -> u64 { return N.A as u64; }

// `TokenKind.Literal` is 1: the enum is `Ident, Literal, ...`.
comptime fn literal_code() -> u32 { return m.token_kind(1.5) as u32; }

// The token-walking shape the bug hid: count the Literal children of a quote
// by casting each child's kind to an integer.
comptime fn lit_children(t: token) -> i32 {
    var n: i32 = 0;
    const ks = m.children(t);
    var i: usize = 0;
    while i < ks.len {
        if m.token_kind(ks[i]) as u32 == 1 {
            n = n + 1;
        }
        i = i + 1;
    }
    return n;
}

const Q_SUM: token = quote { a + 1 };
const Q_LIT: token = quote { 1.5 };

const V_E: u32 = e_cast();
const V_P: i32 = p_cast();
const V_U: u32 = u_cast();
const V_N: u64 = n_cast();
const V_K: u32 = literal_code();
const V_L1: i32 = lit_children(Q_SUM);
const V_L2: i32 = lit_children(Q_LIT);

m.assert(V_E == 2, "E.B as u32 is the discriminant 2");
m.assert(V_P == 6, "P.B as i32 is the discriminant 6 (no underlying type)");
m.assert(V_U == 200, "U.A as u32 is the discriminant 200");
m.assert(V_N == 18446744073709551615, "N.A as u64 sign-extends -1");
m.assert(V_K == 1, "token_kind(1.5) as u32 is Literal");
m.assert(V_L1 == 1, "one Literal child in a + 1");
m.assert(V_L2 == 1, "one Literal in 1.5");

fn main() -> i32 {
    return 0;
}
