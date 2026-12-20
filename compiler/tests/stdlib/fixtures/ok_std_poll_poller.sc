use poll = include(std/poll.sc);

fn main() -> i32 {
    var pr = poll.Poller.new();
    var p: poll.Poller;
    match pr {
        Result.Ok(v) => { p = v; }
        Result.Err(e) => { return 1; }
    }
    // register an ignored handle: poll(2) reports timeout with 0 events.
    var ig = poll.PollFd { handle: -1, events: 0, revents: 0 };
    var int_rd = poll.Interest { readable: true, writable: false };
    match p.register(ig, 7, int_rd) {
        Result.Ok(_) => { }
        Result.Err(e) => { return 2; }
    }
    var events: [4]poll.PollEvent;
    match p.wait(^events[..], Option.Some(5 as u64)) {
        Result.Ok(n) => { if n != 0 { return 3; } }
        Result.Err(e) => { return 4; }
    }
    // modify then deregister: modify with a token, then deregister; second deregister errors.
    match p.modify(ig, 9, int_rd) {
        Result.Ok(_) => { }
        Result.Err(e) => { return 5; }
    }
    match p.deregister(ig) {
        Result.Ok(_) => { }
        Result.Err(e) => { return 6; }
    }
    match p.deregister(ig) {
        Result.Ok(_) => { return 7; }
        Result.Err(e) => { }
    }
    // Register stdin for readiness; harness feeds data on stdin.
    var sfd = poll.PollFd { handle: 0, events: 0, revents: 0 };
    var int_rd2 = poll.Interest { readable: true, writable: false };
    match p.register(sfd, 55, int_rd2) {
        Result.Ok(_) => { }
        Result.Err(e) => { return 8; }
    }
    var ev2: [4]poll.PollEvent;
    match p.wait(^ev2[..], Option.Some(100 as u64)) {
        Result.Ok(n) => {
            if n != 1 { return 9; }
            if ev2[0].token != 55 { return 10; }
            if !ev2[0].readable { return 11; }
        }
        Result.Err(e) => { return 12; }
    }
    // Option.None timeout (infinite) returns immediately when stdin is ready.
    var ev3: [4]poll.PollEvent;
    match p.wait(^ev3[..], Option.None) {
        Result.Ok(n) => {
            if n != 1 { return 15; }
            if ev3[0].token != 55 { return 16; }
        }
        Result.Err(e) => { return 17; }
    }
    // Flat wait still works.
    var fds: [1]poll.PollFd;
    fds[0].handle = 0;
    fds[0].events = poll.POLL_IN;
    fds[0].revents = 0;
    const r = poll.wait(^fds[..], 0);
    if r != 1 { return 13; }
    if (fds[0].revents & poll.POLL_IN) == 0 { return 14; }
    return 0;
}
