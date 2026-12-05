#ifndef BUILTINS_H
#define BUILTINS_H

#include "shell.h"

/* Returns 1 if name is a builtin command, 0 otherwise. */
int is_builtin(const char *name);

/*
 * Run a builtin command. Returns its exit status so the caller can put
 * it in last_status. `exit` does not return.
 *
 * Author: Nihal (AI-assisted: no)
 * OS concept: shell state
 */
int run_builtin(Command *c);

#endif /* BUILTINS_H */
