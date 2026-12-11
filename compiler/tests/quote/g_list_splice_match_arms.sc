// q: Q152
// flags: -I compiler/std -I std
// xfail: a splice in a match-arm position does not parse, so the quote body is E605; sequence splices are not wired into arm lists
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
