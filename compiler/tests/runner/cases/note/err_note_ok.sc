// expect: E001 line 5 col 5
// note: E001 line 3 col 2
// note: E001 line 2 col 1 file other.sc
// fake-diag: {"code":"E001","severity":"error","message":"m { } \"q\"","span":{"file":"err_note_ok.sc","line":5,"col":5},"notes":[{"message":"first","span":{"file":"err_note_ok.sc","line":3,"col":2}},{"message":"second","span":{"file":"other.sc","line":2,"col":1}}],"fix":null}
// fake-exit: 1
