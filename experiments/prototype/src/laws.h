/* Laws as USER obligations (M5). A law `law NAME over T [in lo..hi] { expr }` states a boolean
 * function of x. It is TESTED over its domain, never PROVED (decision 5; FR-22.7). */
#ifndef SAFEC_LAWS_H
#define SAFEC_LAWS_H

#include "ast.h"
#include "oblig.h"

/* Installs the discharge and report procedures of USER. prog is the I_PROGRAM whose functions
 * and structs the law body may use. */
void laws_register(Engine *e, Arena *ar, const Node *prog);
/* Adds the obligation of one I_LAW item. */
void laws_add(Engine *e, const Node *law, const char *file);

#endif
