// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/ucnid-11-utf8.c
// tags: portable needs-cpp c99
// skip: a dg-do preprocess test (-std=c99 -pedantic-errors) whose whole content is macro redefinitions (m1/m2/m3 with different UCN vs UTF-8 spellings of Á in the expansion and parameter names, checked only by dg-error "redefined" / dg-message "previous definition", plus the identical m1ok/m2ok/m3ok/m4ok redefinitions); SafeC has no preprocessor, no macros and no UCNs, and there are no declarations or statements, so nothing translatable remains.
