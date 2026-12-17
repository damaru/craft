// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr78694.c
// tags: portable c99 gcc-ext needs-libc
// c-note: The two anonymous enums are named memmodel and pq_kind;
// c-note: their members are written qualified. _Bool maps to bool.
// c-note: __atomic_load_n on l.num_children is spelled as a plain
// c-note: read inside unsafe (atomicity is not observed in check
// c-note: mode). __builtin_expect(x, 0) is incidental and becomes x
// c-note: != 0. The free(w) calls are dropped: cinclude free rejects
// c-note: ptr void and an extern free declaration collides with the
// c-note: prelude (TI-20). The extern __thread object a is a defined
// c-note: var global (TI-43). The self-initialised x = x is
// c-note: zero-initialised. The for continue is sequenced with a
// c-note: skip flag so the b++ step still runs. The pointer
// c-note: subtraction n - count - v is spelled with usize casts.
// c-note: (struct gomp_taskgroup *)m is an integer-to-pointer cast
// c-note: inside unsafe. The label/goto are kept inside unsafe.
enum memmodel {
    MEMMODEL_RELAXED,
    MEMMODEL_ACQUIRE,
    PRIORITY_INSERT_END
}
enum pq_kind {
    PQ_CHILDREN,
    PQ_TASKGROUP
}
struct gomp_taskgroup {
    in_taskgroup_wait: bool,
    num_children: i32
}
struct gomp_team_state {
    team: ptr gomp_team
}
enum gomp_task_kind {
    GOMP_TASK_UNDEFERRED,
    GOMP_TASK_WAITING
}
struct gomp_taskwait {
    in_taskwait: bool
}
struct gomp_task {
    parent: ptr gomp_task,
    children_queue: i32,
    taskgroup: ptr gomp_taskgroup,
    dependers: i32,
    taskwait: gomp_taskwait,
    kind: gomp_task_kind,
    in_tied_task: bool
}
struct gomp_team {
    task_queue: i32,
    task_running_count: i32
}
struct gomp_thread {
    ts: gomp_team_state,
    task: gomp_task
}
extern "C" {
    fn priority_queue_next_task(p: ptr gomp_task, q: i32, r: i32) -> void;
    fn gomp_task_run_pre(p: ptr gomp_task, t: gomp_task, team: gomp_team) -> i32;
    fn priority_queue_insert(a1: i32, t: gomp_task) -> void;
    fn priority_queue_insert2(a1: i32, t: gomp_task, a3: i32, a4: i32, a5: i32) -> void;
    fn priority_queue_insert3(a1: i32, t: gomp_task, a3: i32, a4: i32, a5: i32) -> void;
    fn gomp_sem_post(a1: i32) -> void;
}
var j: gomp_task = gomp_task {};
var q: gomp_task = gomp_task {};
var n: ptr gomp_task = null;
var l: gomp_taskgroup = gomp_taskgroup {};
var a: gomp_thread = gomp_thread {};
var b: i32 = 0;
var c: i32 = 0;
var d: i32 = 0;
var e: i32 = 0;
var f: i32 = 0;
var g: i32 = 0;
var h: i32 = 0;
var i: i32 = 0;
var k: i32 = 0;
var m: i32 = 0;
var o: i32 = 0;
var p: i32 = 0;
var r: i32 = 0;
var s: bool = false;
fn GOMP_taskgroup_end() -> i32 {
    unsafe {
        var t: ptr gomp_thread = null;
        t = ((&a) as ptr gomp_thread);
        var u: gomp_team = (*(*t).ts.team);
        var v: ptr gomp_task = ((&(*t).task) as ptr gomp_task);
        var w: ptr gomp_task = null;
        if (l.num_children != 0) {
            while (true) {
                if (l.num_children != 0) {
                    priority_queue_next_task(v, u.task_queue, r);
                } else if (w != null) {
                }
                if (n != null) {
                    if ((*n).kind == gomp_task_kind.GOMP_TASK_WAITING) {
                        s = ((gomp_task_run_pre(n, q, u)) != 0);
                        if (s) {
                            if (w != null) {
                            }
                            goto finish_cancelled;
                        }
                        n = null;
                        l.in_taskgroup_wait = true;
                    }
                }
                if (w != null) {
                    (*t).task = *n;
                    if (p != 0) {
                        if (o != 0) {
                            (*t).task = *v;
                        }
                    }
                }
                if (n != null) {
                    var x: gomp_task = gomp_task {};
                    while (i != 0) {
                        var y: gomp_task = j;
                        var skip: bool = false;
                        if (g != 0) {
                            skip = true;
                        }
                        if (!skip) {
                            priority_queue_insert((pq_kind.PQ_CHILDREN as i32), x);
                            if (x.taskwait.in_taskwait) {
                                priority_queue_insert2((pq_kind.PQ_TASKGROUP as i32), y, e, 0, d);
                            }
                            if (h != 0) {
                                gomp_sem_post(f);
                            }
                            priority_queue_insert3(k, y, (memmodel.PRIORITY_INSERT_END as i32), 0, d);
                            c = (c + 1);
                        }
                        b = (b + 1);
                    }
                }
                finish_cancelled: ;
                w = ((((n as usize) - (u.task_running_count as usize)) - (v as usize)) as ptr gomp_task);
            }
        }
        (*v).taskgroup = (((m as usize)) as ptr gomp_taskgroup);
        return 1;
    }
}
