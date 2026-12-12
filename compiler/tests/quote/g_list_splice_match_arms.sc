// q: Q152
// flags: -I compiler/std -I std
// xfail: `meta.children` of the unevaluated argument `M` (Q48) holds no arms, so the quote expands to `match 1 { }` (E300); and a lone `1 => ...` arm over the literal scrutinee `1` is non-exhaustive (E302). The arm splice itself parses and expands: `$kids` grows to N arm siblings when the slice holds arms. Not a list-splice defect.
use meta = include(meta.sc);

const M = quote {
    match 1 { 1 => { 10 } }
};

fn @witharm(m: token) -> token {
    const kids = meta.children(m);
    return quote {
        match 1 { $kids }
    };
}

fn main() -> i32 {
    return witharm(M);
}
