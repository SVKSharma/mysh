#ifndef HISTORY_H
#define HISTORY_H

#include "shell.h"

/* Load ~/.mysh_history into memory. A missing file is not an error. */
void history_init(void);

/* Record a command in memory and append it to the history file. */
void history_add(const char *line);

/* Print the numbered history, oldest first. */
void history_print(void);

/* Print the history file with each command's timestamp (`history -t`). */
void history_print_timed(void);

/* Print entries containing `pattern` (simple substring search). */
void history_search(const char *pattern);

/*
 * Expand a leading "!!" or "!n" into `out`.
 *
 * Returns:
 *    1  the line was expanded
 *    0  there was no event designator (line copied unchanged)
 *   -1  the requested entry does not exist (message printed)
 *
 * The caller owns the output buffer, so no allocation is needed.
 *
 * Author: Nihal (AI-assisted: no)
 * OS concept: persistent command history
 */
int history_expand(const char *line, char *out, size_t out_size);

#endif /* HISTORY_H */
