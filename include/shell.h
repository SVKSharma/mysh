/*
 * shell.h - shared types and limits for mysh.
 *
 * The project deliberately uses fixed-size arrays instead of malloc().
 * A parsed command line lives in one Pipeline structure; the parser
 * copies words into it and the executor reads it. Nothing is allocated
 * on the heap, so there is nothing to free.
 *
 * Author: Showvik Sharma (AI-assisted: yes — see docs/AI_USAGE_LOG.md)
 * OS concept: process model and fixed-size data structures
 */
#ifndef SHELL_H
#define SHELL_H

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

#define MAX_ARGS     32    /* words in one command */
#define MAX_STAGES   8     /* commands in one pipeline */
#define MAX_JOBS     32    /* background jobs tracked at once */
#define LINE_MAX_LEN 1024  /* longest input line */
#define WORD_MAX     256   /* longest single word after expansion */
#define HISTORY_MAX  100   /* entries kept in memory */
#define JOB_CMDLEN   256   /* command text shown by `jobs` */

/*
 * One command in a pipeline.
 *
 * words[][] owns the text. argv[] points into words[] and is NULL
 * terminated, which is exactly the shape execvp() wants. Because argv
 * points into this struct, always pass Command/Pipeline by pointer and
 * never copy a parsed Pipeline.
 */
typedef struct {
    char  words[MAX_ARGS][WORD_MAX];
    char *argv[MAX_ARGS + 1];
    int   argc;

    char  infile[WORD_MAX];
    int   has_infile;

    char  outfile[WORD_MAX];
    int   has_outfile;
    int   append;
} Command;

/*
 * A complete input line: one or more commands joined by '|', plus the
 * background flag from a trailing '&'.
 */
typedef struct {
    Command cmds[MAX_STAGES];
    int     ncmds;
    int     background;
    char    raw[LINE_MAX_LEN];  /* original text, shown by `jobs` */
} Pipeline;

/* Exit status of the most recent foreground command, used by "$?". */
extern int last_status;

#endif /* SHELL_H */
