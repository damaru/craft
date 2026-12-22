// Runtime test for std/process: Command builders and the C99 shell surface.
use process = include(std/process.sc);

pub fn main() -> i32 {
    if !process.has_shell() { return 1; }
    const ok = process.shell("exit 0") or else { return 2; };
    if !ok.success() { return 3; }

    const bad = process.shell("exit 3") or else { return 4; };
    if bad.success() { return 5; }
    match bad.code() {
        Some(c) => { if c != 3 { return 6; } }
        None => { return 6; }
    }

    var c = process.Command.new("true");
    c.arg("one");
    const more: [2]str = ["two", "three"];
    c.args(more[..]);
    c.env("SC_TEST_A", "1");
    c.env_remove("SC_TEST_A");
    c.env_clear();

    const r = c.status() or else { return 7; };
    if !r.success() { return 8; }

    const out = c.output() or else { return 9; };
    if !out.status.success() { return 10; }
    if out.stdout.len() != 0 { return 11; }
    return 0;
}
