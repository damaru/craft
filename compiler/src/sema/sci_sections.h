#ifndef SC_SEMA_SCI_SECTIONS_H
#define SC_SEMA_SCI_SECTIONS_H

/* Names and version of the `.crafti` interface sections, shared by the writer
   (`sci_write.c`), the reader (`sci_read.c`), the registry and the comparison
   code.  A section constant is the bare name; the file spelling is `"@"` plus
   the constant, which C string-literal concatenation builds. */

#define SCI_VERSION 3

#define SCI_STR_(x) #x
#define SCI_STR(x) SCI_STR_(x)
#define SCI_VERSION_LINE "(sci " SCI_STR(SCI_VERSION) ")"

#define SCI_SECTION_UNIT "unit"
#define SCI_SECTION_CONFIG "config"
#define SCI_SECTION_IMPORTS "imports"
#define SCI_SECTION_DECLS "decls"
#define SCI_SECTION_EMBEDS "embeds"
#define SCI_SECTION_CINCS "cincs"

#define SCI_SECTION_SATS "sats"
#define SCI_SECTION_INLINE "inline"
#define SCI_SECTION_LAWS "laws"
#define SCI_SECTION_FNSUM "fnsum"
#define SCI_SECTION_LAYOUT "layout"
#define SCI_SECTION_CEXPORTS "cexports"
#define SCI_SECTION_DYN "dyn"

#endif
