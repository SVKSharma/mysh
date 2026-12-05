#ifndef PARSER_H
#define PARSER_H

#include "shell.h"

/*
 * Parse one line into a Pipeline.
 *   0  parsed successfully
 *   1  the line was empty
 *  -1  syntax error (a message has already been printed)
 *
 * The Pipeline owns its own storage (fixed arrays), so there is no
 * free_pipeline(). The next parse_line() resets it.
 *
 * Author: Showvik Sharma (AI-assisted: no)
 * OS concept: shell parsing
 */
int parse_line(const char *line, Pipeline *p);

#endif /* PARSER_H */
