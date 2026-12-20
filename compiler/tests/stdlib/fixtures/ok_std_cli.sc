// Runtime test for std/cli P2 API surface: command metadata, flags, options,
// repeated positional arguments, typed retrieval, and a missing-required error.
use cli = include(std/cli.sc);
use text = include(std/str.sc);
use io = cinclude("stdio.h");

fn main() -> i32 {
    var app = cli.Cmd.new("greet", "Greets people");
    app.version("1.2.0");
    app.add(cli.flag("verbose", "more output").short('v').repeated());
    app.add(cli.option("times", "repeat count").short('n').default_value("1"));
    app.add(cli.option("timeout", "give up after").default_value("5s"));
    app.add(cli.option("mode", "mode name").required());
    app.add(cli.positional("name", "who to greet").required().repeated());
    if app.usage().len() == 0 { return 1; }
    if app.help_text().len() == 0 { return 2; }

    var args: [6]str = ["--verbose", "--times", "3", "--mode", "fast", "world"];
    const m: cli.Matches = app.parse(args[0..6]) or else (e) { return 3; };
    if !m.flag("verbose") { return 4; }
    if m.count("verbose") != 1 { return 5; }
    match m.value("times") {
        Some(v) => { if !text.equal(v, "3") { return 6; } }
        None => { return 7; }
    }
    match m.get(u32, "times") {
        Ok(opt) => {
            match opt {
                Some(n) => { if n != 3 { return 8; } }
                None => { return 9; }
            }
        }
        Err(_) => { return 10; }
    }
    if m.values("times").len() != 1 { return 11; }
    if m.positional_len() != 1 { return 12; }
    match m.value("mode") {
        Some(v) => { if !text.equal(v, "fast") { return 13; } }
        None => { return 14; }
    }
    match m.positional(0) {
        Some(v) => { if !text.equal(v, "world") { return 15; } }
        None => { return 16; }
    }

    // Missing the required `--mode` option is an Err with MissingRequired.
    var bad: [4]str = ["--verbose", "--times", "3", "world"];
    match app.parse(bad[0..4]) {
        Ok(_) => { return 17; }
        Err(e) => { if e.kind != cli.CliErrKind.MissingRequired { return 18; } }
    }
    unsafe { io.printf("cli ok 3 fast %zu\n", m.positional_len()); }
    return 0;
}
