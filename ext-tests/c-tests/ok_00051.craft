// source: refs/c-testsuite/tests/single-exec/00051.c
// tags: portable c89
// review: ok
// c-note: switch-without-arms becomes match with a default arm; the final
// switch is written return match ... since a bare match is not a tail
// expression; the C label "foo" sits before a case, here before a match
var x: i32 = 0;
fn main() -> i32 { unsafe {
    match x { 0 => { } default => { } }
    match x {
        0 => {
            match x {
                0 => { goto next; }
                default => { return 1; }
            }
        }
        default => { }
    }
    return 1;
next:
    match x { 1 => { return 1; } default => { } }
    match x {
        1 => {
            {
                x = 1 + 1;
foo:
                match x { 1 => { return 1; } default => { } }
            }
        }
        default => { }
    }
    return match x {
        0 => { x }
        1 => { 1 }
        default => { 1 }
    };
} }
