// M9: `select biased { ... }` deterministic arm priority (select-fairness-and-send-value-retention).
// mode: run
// exit: 0

fn main() -> i32 {
    const r: i32 = select biased {
        default => { 7 }
    };
    if r != 7 { return 1; }
    0
}
