// Runtime test for std/cli P2 API surface.
use cli = include(std/cli.sc);
use text = include(std/str.sc);
use io = cinclude("stdio.h");

fn main() -> i32 {
    var app = cli.Cmd.new("greet", "Greets people");
    app.version("1.2.0");
    app.add(cli.flag("verbose", "more output").short('v').repeated());
    app.add(cli.option("times", "repeat count").short('n').default_value("1"));
    app.add(cli.option("timeout", "give up after").default_value("5s"));
    app.add(cli.positional("name", "who to greet").required().repeated());
    if app.usage().len() == 0 { return 1; }
    if app.help_text().len() == 0 { return 2; }

    var args: [4]str = ["--verbose", "--times", "3", "world"];
    const m: cli.Matches = app.parse(args[0..4]) or else (e) { return 3; };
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
    unsafe { io.printf("cli ok\n"); }
    return 0;
}
