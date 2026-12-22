// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020402-2.c
// tags: portable c89
// c-note: globals are zero-initialised struct values; pointer field access,
// c-note: global pointer writes, address-of through pointers and union
// c-note: fields are inside unsafe; ->field is written (*p).field.
struct ShrPcCommonStatSType {
    a1: c_long,
    n1: c_ulong,
    local1: c_ulong,
    local2: c_ulong,
    local3: c_ulong,
    rdbf1: c_ulong,
    rdbf2: c_ulong,
    milli: c_ulong,
    frames1: c_ulong,
    frames2: c_ulong,
    nonShared: c_ulong,
    newPrivate: c_long,
    freeLimit: c_long,
    cache1: c_ulong,
    cache2: c_ulong,
    cache3: c_ulong,
    cache4: c_ulong,
    cache5: c_ulong,
    time6: c_ulong,
    frames7: c_ulong,
    page8: c_ulong,
    ot9: c_ulong,
    data10: c_ulong,
    bm11: c_ulong,
    misc12: c_ulong,
}
struct ShrPcMonStatSType {
    sharedAttached: c_ulong,
    totalAttached: c_ulong,
    avgPercentShared: c_long,
    numberOfFreeFrames: c_ulong,
    localDirtyPageCount: c_ulong,
    globalDirtyPageCount: c_ulong,
    wakeupInterval: c_long,
    numActiveProcesses: c_ulong,
    numRecentActiveProcesses: c_ulong,
    gemDirtyPageKinds: [10]c_ulong,
    stoneDirtyPageKinds: [10]c_ulong,
    gemsInCacheCount: c_ulong,
    targetFreeFrameCount: c_long,
}
struct ShrPcGemStatSType {
    c1: c_ulong,
    c2: c_ulong,
    c3: c_ulong,
    c4: c_ulong,
    c5: c_ulong,
    c6: c_ulong,
    c7: c_ulong,
    c8: c_ulong,
    c9: c_ulong,
    c10: c_ulong,
    c11: c_ulong,
    c12: c_ulong,
    a1: c_ulong,
    a2: c_ulong,
    a3: c_ulong,
    a4: c_ulong,
    a5: c_ulong,
    a6: c_ulong,
    a7: c_ulong,
    a8: c_ulong,
    a9: c_ulong,
    a10: c_ulong,
    a11: c_ulong,
    a12: c_ulong,
    a13: c_ulong,
    a14: c_ulong,
    a15: c_ulong,
    a16: c_ulong,
    a17: c_ulong,
    a18: c_ulong,
    a19: c_ulong,
    sessionStats: [40]c_ulong,
}
union ShrPcStatUnion { monitor: ShrPcMonStatSType, gem: ShrPcGemStatSType }
struct ShrPcStatsSType {
    processId: i32,
    sessionId: i32,
    cmn: ShrPcCommonStatSType,
    u: ShrPcStatUnion,
}
struct WorkEntrySType {
    p1: ptr c_ulong,
    p2: ptr c_ulong,
    p3: ptr c_ulong,
    p4: ptr c_ulong,
    p5: ptr c_ulong,
    p6: ptr c_ulong,
    p7: ptr c_ulong,
    p8: ptr c_ulong,
    p9: ptr c_ulong,
    p10: ptr c_ulong,
    p11: ptr c_ulong,
}
struct ShrPcPteSType { stats: ShrPcStatsSType }
var Workspace: WorkEntrySType = WorkEntrySType {};
var MyPte: ShrPcPteSType = ShrPcPteSType {};
var Local1: ptr c_ulong = null;
var Local2: ptr c_ulong = null;
var Local3: ptr c_ulong = null;
var RDbf1: ptr c_ulong = null;
var RDbf2: ptr c_ulong = null;
var RDbf3: ptr c_ulong = null;
var IntVc1: ptr c_ulong = null;
var IntVc2: ptr c_ulong = null;
var IntCode3: ptr c_ulong = null;
var IntCode4: ptr c_ulong = null;
var IntCode5: ptr c_ulong = null;
var IntCode6: ptr c_ulong = null;
var Lom1: ptr c_ulong = null;
var Lom2: ptr c_ulong = null;
var Lom3: ptr c_ulong = null;
var Lom4: ptr c_ulong = null;
var Lom5: ptr c_ulong = null;
var Lom6: ptr c_ulong = null;
var Lom7: ptr c_ulong = null;
var Lom8: ptr c_ulong = null;
var Lom9: ptr c_ulong = null;
var Lom10: ptr c_ulong = null;
var RDbf11: ptr c_ulong = null;
var RDbf12: ptr c_ulong = null;
fn setStatPointers(statsPtr: ptr ShrPcStatsSType, sessionId: c_long) -> void {
    unsafe {
        (*statsPtr).sessionId = sessionId as i32;
        (*statsPtr).cmn.a1 = 0 as c_long;
        (*statsPtr).cmn.n1 = 5 as c_ulong;
        Local1 = (&((*statsPtr).cmn.local1)) as ptr c_ulong;
        Local2 = (&((*statsPtr).cmn.local2)) as ptr c_ulong;
        Local3 = (&((*statsPtr).cmn.local3)) as ptr c_ulong;
        RDbf1 = (&((*statsPtr).cmn.rdbf1)) as ptr c_ulong;
        RDbf2 = (&((*statsPtr).cmn.rdbf2)) as ptr c_ulong;
        RDbf3 = (&((*statsPtr).cmn.milli)) as ptr c_ulong;
        *RDbf3 = 1 as c_ulong;
        IntVc1 = (&((*statsPtr).u.gem.a1)) as ptr c_ulong;
        IntVc2 = (&((*statsPtr).u.gem.a2)) as ptr c_ulong;
        IntCode3 = (&((*statsPtr).u.gem.a3)) as ptr c_ulong;
        IntCode4 = (&((*statsPtr).u.gem.a4)) as ptr c_ulong;
        IntCode5 = (&((*statsPtr).u.gem.a5)) as ptr c_ulong;
        IntCode6 = (&((*statsPtr).u.gem.a6)) as ptr c_ulong;
        var workSpPtr: ptr WorkEntrySType = null;
        workSpPtr = (&Workspace) as ptr WorkEntrySType;
        (*workSpPtr).p1 = (&((*statsPtr).u.gem.a7)) as ptr c_ulong;
        (*workSpPtr).p2 = (&((*statsPtr).u.gem.a8)) as ptr c_ulong;
        (*workSpPtr).p3 = (&((*statsPtr).u.gem.a9)) as ptr c_ulong;
        (*workSpPtr).p4 = (&((*statsPtr).u.gem.a10)) as ptr c_ulong;
        (*workSpPtr).p5 = (&((*statsPtr).u.gem.a11)) as ptr c_ulong;
        (*workSpPtr).p6 = (&((*statsPtr).u.gem.a12)) as ptr c_ulong;
        (*workSpPtr).p7 = (&((*statsPtr).u.gem.a13)) as ptr c_ulong;
        (*workSpPtr).p8 = (&((*statsPtr).u.gem.a14)) as ptr c_ulong;
        (*workSpPtr).p9 = (&((*statsPtr).u.gem.a15)) as ptr c_ulong;
        (*workSpPtr).p10 = (&((*statsPtr).u.gem.a16)) as ptr c_ulong;
        (*workSpPtr).p11 = (&((*statsPtr).u.gem.a17)) as ptr c_ulong;
        Lom1 = (&((*statsPtr).u.gem.c1)) as ptr c_ulong;
        Lom2 = (&((*statsPtr).u.gem.c2)) as ptr c_ulong;
        Lom3 = (&((*statsPtr).u.gem.c3)) as ptr c_ulong;
        Lom4 = (&((*statsPtr).u.gem.c4)) as ptr c_ulong;
        Lom5 = (&((*statsPtr).u.gem.c5)) as ptr c_ulong;
        Lom6 = (&((*statsPtr).u.gem.c6)) as ptr c_ulong;
        Lom7 = (&((*statsPtr).u.gem.c7)) as ptr c_ulong;
        Lom8 = (&((*statsPtr).u.gem.c8)) as ptr c_ulong;
        Lom9 = (&((*statsPtr).u.gem.c9)) as ptr c_ulong;
        Lom10 = (&((*statsPtr).u.gem.c10)) as ptr c_ulong;
        RDbf11 = (&((*statsPtr).u.gem.c11)) as ptr c_ulong;
        RDbf12 = (&((*statsPtr).u.gem.c12)) as ptr c_ulong;
    }
}
fn initPte(shrpcPtr: ptr void, sessionId: c_long) -> void {
    var ptePtr: ptr ShrPcPteSType = null;
    unsafe {
        ptePtr = (&MyPte) as ptr ShrPcPteSType;
        setStatPointers((&((*ptePtr).stats)) as ptr ShrPcStatsSType, sessionId);
    }
}
fn InitCache(sessionId: i32) -> void {
    initPte(null, sessionId as c_long);
}
fn main(argc: i32, argv: ptr ptr c_char) -> i32 {
    InitCache(5);
    return 0;
}
