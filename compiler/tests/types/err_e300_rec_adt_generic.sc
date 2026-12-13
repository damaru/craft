// expect: E300 line 5
// q: Q190
// W(T) is finite on its own; the cycle appears when S is substituted for T.
struct W(T: type) { t: T }
struct S { w: W(S) }
