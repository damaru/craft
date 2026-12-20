// q: Q67
// flags: -D CINC_OUT=3
// Regression for ISS-665: -D/-U/--cc flags reach cinclude preprocessing.
cinclude("defs.h");

fn main() -> i32 {
    return GOT_VAL as i32;
}
