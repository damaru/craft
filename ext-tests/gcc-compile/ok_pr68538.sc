// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr68538.c
// tags: portable c99
// c-note: Field priv is renamed priv_v. All field-through-pointer accesses
// c-note: are explicit (*p).field inside unsafe; addresses of array elements
// c-note: and of service_time are taken there and cast to the element
// c-note: pointer type. The null rwstat argument is a typed local.
// c-note: rq_start_time_ns results are c_ulonglong cast to c_longlong.
struct percpu_counter {
    count: c_longlong
}
struct blkg_rwstat {
    cpu_cnt: [4]percpu_counter
}
struct cfq_group {
    service_time: blkg_rwstat
}
struct cfq_queue {
    group: ptr cfq_group
}
struct request {
    active_queue: ptr cfq_queue,
    cmd_flags: c_ulonglong,
    priv_v: ptr void
}
extern "C" {
    fn rq_start_time_ns() -> c_ulonglong;
    fn rq_io_start_time_ns() -> c_ulonglong;
    fn rq_is_sync() -> i32;
    fn cfq_arm_slice_timer() -> void;
}
fn blkg_rwstat_add(rwstat: ptr blkg_rwstat, rw: i32, val: c_ulonglong) -> void {
    var cnt: ptr percpu_counter = null;
    unsafe {
        if ((rw & 1) != 0) {
            cnt = (&(*rwstat).cpu_cnt[1]) as ptr percpu_counter;
        } else {
            cnt = (&(*rwstat).cpu_cnt[0]) as ptr percpu_counter;
        }
        (*cnt).count = (*cnt).count + (val as c_longlong);
        if ((rw & 2) != 0) {
            cnt = (&(*rwstat).cpu_cnt[2]) as ptr percpu_counter;
        } else {
            cnt = (&(*rwstat).cpu_cnt[3]) as ptr percpu_counter;
        }
        (*cnt).count = (*cnt).count + (val as c_longlong);
    }
}
fn cfq_completed_request(rq: ptr request) -> void {
    var queue: ptr cfq_queue = null;
    var sync: i32 = 0;
    var group: ptr cfq_group = null;
    var start_time: c_longlong = 0 as c_longlong;
    var io_start_time: c_longlong = 0 as c_longlong;
    var rw: i32 = 0;
    var aq: ptr cfq_queue = null;
    unsafe {
        queue = (*rq).priv_v as ptr cfq_queue;
        group = (*queue).group;
        aq = (*rq).active_queue;
        rw = (*rq).cmd_flags as i32;
    }
    sync = rq_is_sync();
    start_time = rq_start_time_ns() as c_longlong;
    io_start_time = rq_io_start_time_ns() as c_longlong;
    if (io_start_time < (1 as c_longlong)) {
        var stp: ptr blkg_rwstat = null;
        unsafe {
            stp = (&(*group).service_time) as ptr blkg_rwstat;
        }
        blkg_rwstat_add(stp, rw, ((1 as c_longlong) - io_start_time) as c_ulonglong);
    }
    var nullrw: ptr blkg_rwstat = null;
    blkg_rwstat_add(nullrw, rw, (io_start_time - start_time) as c_ulonglong);
    if ((aq == queue) && (sync != 0)) {
        cfq_arm_slice_timer();
    }
}
