// Runtime test for std/poll: timeout on an ignored handle and readiness on
// stdin (run with --stdin so fd 0 is readable).
use poll = include(std/poll.sc);

fn main() -> i32 {
    var fds: [1]poll.PollFd;

    // handle = -1 is ignored by poll(2): the wait times out and reports 0.
    fds[0].handle = -1;
    fds[0].events = poll.POLL_IN;
    fds[0].revents = 0;
    if poll.wait(^fds[..], 5) != 0 { return 1; }

    // stdin has data supplied by the test harness.
    fds[0].handle = 0;
    fds[0].events = poll.POLL_IN;
    fds[0].revents = 0;
    const n: i32 = poll.wait(^fds[..], 0);
    if n != 1 { return 2; }
    if (fds[0].revents & poll.POLL_IN) == 0 { return 3; }
    return 0;
}
