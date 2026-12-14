// expect: E403 line 7 col 5
// expect: E403 line 11 col 5
// q: Q86
// §8.6: `goto` is allowed only inside an `unsafe` block; outside one it is
// E403 (§12.4).  The label and the labelled statement itself stay legal.
fn a() -> void {
    goto done;
    done: return;
}
fn b() -> void {
    goto done;
done:
    return;
}
