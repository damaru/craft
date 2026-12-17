// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr109604-2.c
// tags: portable c89
// c-note: the anonymous struct gets the name player_res_s (struct
// c-note: tags and values share one namespace in SafeC).
struct player_res_s {
    second: i32
}
var selectPlayer_playerRes: player_res_s = player_res_s { second: 0 };
var selectPlayer_playerRes_0: i32 = 0;
fn selectPlayer() -> i32 {
    var v0: i32 = 0;
    var sec: i32 = 0;
    unsafe {
        v0 = selectPlayer_playerRes_0;
        sec = selectPlayer_playerRes.second;
    }
    var t: bool = (v0 != 0) && (sec >= 0);
    if (t) {
        return sec;
    } else {
        return 0 - 1;
    }
}
