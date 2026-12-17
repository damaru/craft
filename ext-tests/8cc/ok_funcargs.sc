// source: refs/8cc/test/funcargs.c
// tags: portable c99 needs-libc needs-cpp
// c-note: test.h expect/expectf macros are expanded by hand to
// c-note: abort-on-mismatch comparisons; print("...") is written as the
// c-note: printf of the same Testing text. Float arguments are cast
// c-note: with as f32 at definition and call sites.
extern "C" {
    fn abort() -> void;
}
use io = cinclude("stdio.h");
fn many_ints(v1: i32, v2: i32, v3: i32, v4: i32, v5: i32, v6: i32, v7: i32, v8: i32, v9: i32) -> void {
    if (((v1) as i32) != ((1) as i32)) { abort(); };
    if (((v2) as i32) != ((2) as i32)) { abort(); };
    if (((v3) as i32) != ((3) as i32)) { abort(); };
    if (((v4) as i32) != ((4) as i32)) { abort(); };
    if (((v5) as i32) != ((5) as i32)) { abort(); };
    if (((v6) as i32) != ((6) as i32)) { abort(); };
    if (((v7) as i32) != ((7) as i32)) { abort(); };
    if (((v8) as i32) != ((8) as i32)) { abort(); };
    if (((v9) as i32) != ((9) as i32)) { abort(); };
}
fn many_floats(v01: f32, v02: f32, v03: f32, v04: f32, v05: f32, v06: f32, v07: f32, v08: f32, v09: f32, v10: f32, v11: f32, v12: f32, v13: f32, v14: f32, v15: f32, v16: f32, v17: f32) -> void {
    if (((v01) as f32) != ((1.0) as f32)) { abort(); };
    if (((v02) as f32) != ((2.0) as f32)) { abort(); };
    if (((v03) as f32) != ((3.0) as f32)) { abort(); };
    if (((v04) as f32) != ((4.0) as f32)) { abort(); };
    if (((v05) as f32) != ((5.0) as f32)) { abort(); };
    if (((v06) as f32) != ((6.0) as f32)) { abort(); };
    if (((v07) as f32) != ((7.0) as f32)) { abort(); };
    if (((v08) as f32) != ((8.0) as f32)) { abort(); };
    if (((v09) as f32) != ((9.0) as f32)) { abort(); };
    if (((v10) as f32) != ((10.0) as f32)) { abort(); };
    if (((v11) as f32) != ((11.0) as f32)) { abort(); };
    if (((v12) as f32) != ((12.0) as f32)) { abort(); };
    if (((v13) as f32) != ((13.0) as f32)) { abort(); };
    if (((v14) as f32) != ((14.0) as f32)) { abort(); };
    if (((v15) as f32) != ((15.0) as f32)) { abort(); };
    if (((v16) as f32) != ((16.0) as f32)) { abort(); };
    if (((v17) as f32) != ((17.0) as f32)) { abort(); };
}
fn mixed(v01: f32, v02: i32, v03: f32, v04: i32, v05: f32, v06: i32, v07: f32, v08: i32, v09: f32, v10: i32, v11: f32, v12: i32, v13: f32, v14: i32, v15: f32, v16: i32, v17: f32, v18: i32, v19: f32, v20: i32, v21: f32, v22: i32, v23: f32, v24: i32, v25: f32, v26: i32, v27: f32, v28: i32, v29: f32, v30: i32, v31: f32, v32: i32, v33: f32, v34: i32, v35: f32, v36: i32, v37: f32, v38: i32, v39: f32, v40: i32) -> void {
    if (((v01) as f32) != ((1.0) as f32)) { abort(); };
    if (((v02) as i32) != ((2) as i32)) { abort(); };
    if (((v03) as f32) != ((3.0) as f32)) { abort(); };
    if (((v04) as i32) != ((4) as i32)) { abort(); };
    if (((v05) as f32) != ((5.0) as f32)) { abort(); };
    if (((v06) as i32) != ((6) as i32)) { abort(); };
    if (((v07) as f32) != ((7.0) as f32)) { abort(); };
    if (((v08) as i32) != ((8) as i32)) { abort(); };
    if (((v09) as f32) != ((9.0) as f32)) { abort(); };
    if (((v10) as i32) != ((10) as i32)) { abort(); };
    if (((v11) as f32) != ((11.0) as f32)) { abort(); };
    if (((v12) as i32) != ((12) as i32)) { abort(); };
    if (((v13) as f32) != ((13.0) as f32)) { abort(); };
    if (((v14) as i32) != ((14) as i32)) { abort(); };
    if (((v15) as f32) != ((15.0) as f32)) { abort(); };
    if (((v16) as i32) != ((16) as i32)) { abort(); };
    if (((v17) as f32) != ((17.0) as f32)) { abort(); };
    if (((v18) as i32) != ((18) as i32)) { abort(); };
    if (((v19) as f32) != ((19.0) as f32)) { abort(); };
    if (((v20) as i32) != ((20) as i32)) { abort(); };
    if (((v21) as f32) != ((21.0) as f32)) { abort(); };
    if (((v22) as i32) != ((22) as i32)) { abort(); };
    if (((v23) as f32) != ((23.0) as f32)) { abort(); };
    if (((v24) as i32) != ((24) as i32)) { abort(); };
    if (((v25) as f32) != ((25.0) as f32)) { abort(); };
    if (((v26) as i32) != ((26) as i32)) { abort(); };
    if (((v27) as f32) != ((27.0) as f32)) { abort(); };
    if (((v28) as i32) != ((28) as i32)) { abort(); };
    if (((v29) as f32) != ((29.0) as f32)) { abort(); };
    if (((v30) as i32) != ((30) as i32)) { abort(); };
    if (((v31) as f32) != ((31.0) as f32)) { abort(); };
    if (((v32) as i32) != ((32) as i32)) { abort(); };
    if (((v33) as f32) != ((33.0) as f32)) { abort(); };
    if (((v34) as i32) != ((34) as i32)) { abort(); };
    if (((v35) as f32) != ((35.0) as f32)) { abort(); };
    if (((v36) as i32) != ((36) as i32)) { abort(); };
    if (((v37) as f32) != ((37.0) as f32)) { abort(); };
    if (((v38) as i32) != ((38) as i32)) { abort(); };
    if (((v39) as f32) != ((39.0) as f32)) { abort(); };
    if (((v40) as i32) != ((40) as i32)) { abort(); };
}
fn testmain() -> void {
    io.printf("Testing function argument ... ");;
    many_ints(1, 2, 3, 4, 5, 6, 7, 8, 9);
    many_floats(1.0 as f32, 2.0 as f32, 3.0 as f32, 4.0 as f32, 5.0 as f32, 6.0 as f32, 7.0 as f32, 8.0 as f32, 9.0 as f32, 10.0 as f32, 11.0 as f32, 12.0 as f32, 13.0 as f32, 14.0 as f32, 15.0 as f32, 16.0 as f32, 17.0 as f32);
    mixed(1.0 as f32, 2, 3.0 as f32, 4, 5.0 as f32, 6, 7.0 as f32, 8, 9.0 as f32, 10, 11.0 as f32, 12, 13.0 as f32, 14, 15.0 as f32, 16, 17.0 as f32, 18, 19.0 as f32, 20, 21.0 as f32, 22, 23.0 as f32, 24, 25.0 as f32, 26, 27.0 as f32, 28, 29.0 as f32, 30, 31.0 as f32, 32, 33.0 as f32, 34, 35.0 as f32, 36, 37.0 as f32, 38, 39.0 as f32, 40);
}
