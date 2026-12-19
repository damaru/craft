#ifndef SC_LOWER_GLUE_H
#define SC_LOWER_GLUE_H
#include "base.h"
#include "lower/emit.h"
#include "lower/lower.h"
typedef struct GlueWork GlueWork;
bool glue_needs_drop(const Type *t);
#endif
