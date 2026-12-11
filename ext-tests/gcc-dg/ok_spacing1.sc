// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/spacing1.c
// tags: portable needs-cpp
// skip: dg-do preprocess (-P) test whose whole content is macro definitions (str/f/glue/EMPTY/A/B/C/D) and expansion lines checked only by dg-final scan-file on spacing/line placement of the preprocessed output (" 44 ;", "B Q B Q A Q A:", bar/A/bad on own lines, `g "1 2" bam baz`); SafeC has no preprocessor, no scan-file, and hand-expansion leaves only bare tokens with no declarations or statements, so nothing translatable remains.
