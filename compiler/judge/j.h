#ifndef SAFEC_JUDGE_H
#define SAFEC_JUDGE_H

/* Standalone C99 proof checker `judge` (spec/rules.md §D.3).
 * Independently verifies .core files per compiler/docs/core-format.md.
 * Shares ZERO headers or source files with compiler/src/. */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

typedef enum JSxKind {
    JSX_ATOM = 0,
    JSX_STR,
    JSX_LIST
} JSxKind;

typedef struct JSx {
    JSxKind kind;
    char *text;         /* JSX_ATOM / JSX_STR */
    struct JSx **kids;  /* JSX_LIST */
    size_t n;
    size_t cap;
} JSx;

typedef struct JFn {
    const char *name;
    const char **params;
    const JSx **ptys;
    size_t np;
    const JSx *body;
} JFn;

typedef struct JLaw {
    const char *name;
    const char *mode;
    const char **params;
    const JSx **ptys;
    size_t np;
    const JSx *prop;
    const JSx *proof;
    const char **claims;
    size_t nclaims;
} JLaw;

typedef struct JCert {
    uint64_t id;
    const JSx *req;
    const JSx *deriv;
    const JSx **facts;
    size_t nfacts;
} JCert;

typedef struct JEnv {
    JFn *fns;
    size_t nfns;
    JLaw *laws;
    size_t nlaws;
    JCert *certs;
    size_t ncerts;
    unsigned ptr_bits;
    unsigned cint_bits;
    unsigned clong_bits;
    unsigned fuel_limit;
    unsigned max_depth;
    char prelude_sha[65];
} JEnv;

/* S-expression parser (j_sx.c). */
JSx *j_parse_file(const char *path);
void j_sx_free(JSx *n);
bool j_atom_is(const JSx *n, const char *s);
bool j_is_tag(const JSx *n, const char *tag);
bool j_parse_u64(const char *s, uint64_t *out);
bool j_sx_eq(const JSx *a, const JSx *b);
JSx *j_sx_clone(const JSx *n);
JSx *j_sx_atom(const char *s);
JSx *j_sx_list(JSx **kids, size_t n);

/* Independent integer semantics (j_int.c). */
bool j_ty_int(const JSx *ty, unsigned *bits, bool *sgn);
bool j_int_bin(const char *op, unsigned bits, bool sgn, uint64_t a, uint64_t b, uint64_t *out);
bool j_int_un(const char *op, unsigned bits, bool sgn, uint64_t a, uint64_t *out);

/* Law and certificate checker (j_check.c) & SHA-256 (j_sha.c). */
bool j_load_env(const JSx *root, JEnv *env);
void j_env_free(JEnv *env);
int  j_check_law(const JEnv *env, const JLaw *law, const char **out_reason);
bool j_check_cert(const JCert *cert, const char **out_reason);
bool j_sha256_file(const char *path, char out_hex[65]);

#endif
