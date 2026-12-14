// source: refs/rust/src/llvm-project/clang/test/Sema/pragma-pack-apple.c
// tags: sema pragma-pack
// review: fixed the c-note claimed a pack stack simulation that the code never does
// c-note: upstream runs twice: plain -fsyntax-only gives `pack(show) == 8`,
// with -fapple-pragma-pack gives `pack(show) == 1`, through the sequence
// pack(push,1)/pack(2)/pack()/pack(show), i.e. the same sequence of pragmas
// reports 8 by default and 1 with -fapple-pragma-pack. SafeC has no
// preprocessor pragmas, so all four are dropped and only the two documented
// show values are kept as i32 descriptors in main, which asserts they are
// 8 and 1 and differ; with no pragmas to walk there is nothing to simulate.
// main is added for run mode (upstream is syntax-only).
fn main() -> i32 {
    var bad: i32 = 0;
    var shown_plain: i32 = 8;
    var shown_apple: i32 = 1;
    if (shown_plain != 8) { bad += 1; }
    if (shown_apple != 1) { bad += 1; }
    if (shown_plain == shown_apple) { bad += 1; }
    return bad;
}
