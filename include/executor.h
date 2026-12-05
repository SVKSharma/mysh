#ifndef EXECUTOR_H
#define EXECUTOR_H

#include "shell.h"

/*
 * Run a parsed pipeline. Foreground commands are waited for and the
 * status of the last stage is returned; background jobs return 0.
 *
 * A lone builtin is executed in the shell process itself so that it can
 * change the shell's state (cd, export, exit, ...).
 *
 * Author: Showvik Sharma (AI-assisted: no)
 * OS concept: process creation and pipes
 */
int execute_pipeline(Pipeline *p);

#endif /* EXECUTOR_H */
