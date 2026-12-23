#ifndef SC_TOOLS_JSONVAL_H
#define SC_TOOLS_JSONVAL_H

#include "base.h"

typedef enum { JV_NULL, JV_BOOL, JV_NUM, JV_STR, JV_ARR, JV_OBJ } JKind;

typedef struct JVal JVal;
struct JVal {
    JKind k;
    bool b;
    double num;
    long long inum;
    char *s;
    JVal **arr;
    char **keys;
    JVal **vals;
    size_t n;
};

JVal *jv_parse(const char *text, size_t len);
void jv_free(JVal *v);
const JVal *jv_get(const JVal *o, const char *key);
const char *jv_str(const JVal *v, const char *def);
long long jv_int(const JVal *v, long long def);

#endif
