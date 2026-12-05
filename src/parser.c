/*
 * parser.c - from a line of text to a Pipeline.
 *
 * The scanner does two jobs at once: it splits words, and it expands
 * $VAR, ${VAR}, $? and a leading ~ while copying each word. Doing the
 * expansion during the scan keeps quoting rules correct without a
 * separate pass:
 *
 *   'text'   everything is literal, no expansion
 *   "text"   $VAR and $? expand, spaces do not split the word
 *   text     $VAR and $? expand, backslash escapes the next character
 *
 * Then parse_line() walks the tokens and fills in the Command structs:
 *
 *   cmd1 | cmd2 > out.txt &
 *
 * There is no malloc here. Every token is copied into a fixed buffer
 * inside the Pipeline, so the caller never has to free anything.
 *
 * Author: Showvik Sharma (AI-assisted: yes — see docs/AI_USAGE_LOG.md)
 * OS concept: shell parsing and expansion
 */
#include "parser.h"

#define MAX_TOKENS 320

/*
 * Set when a word grows past WORD_MAX. The parser reports one clear
 * error instead of silently truncating a command.
 */
static int word_overflow;

static int is_space(int c)
{
    return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}

static int is_operator(char c)
{
    return c == '|' || c == '<' || c == '>' || c == '&';
}

static int is_name_start(int c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

static int is_name_char(int c)
{
    return is_name_start(c) || (c >= '0' && c <= '9');
}

static void add_char(char *buf, size_t *len, char c)
{
    if (*len + 1 >= WORD_MAX) {
        word_overflow = 1;
        return;
    }
    buf[(*len)++] = c;
}

static void add_text(char *buf, size_t *len, const char *text)
{
    while (*text)
        add_char(buf, len, *text++);
}

/*
 * Copy a variable name out of line[start..end) into name. Returns 0 if
 * the name is too long to be a normal environment variable.
 */
static int copy_name(char *name, size_t size, const char *line,
                     size_t start, size_t end)
{
    size_t n = end - start;

    if (n == 0 || n >= size)
        return 0;
    memcpy(name, line + start, n);
    name[n] = '\0';
    return 1;
}

/*
 * line[*i] is '$'. Append the expansion (or a literal '$' when this is
 * not a form we know) and move *i past what we consumed.
 */
static void expand_variable(const char *line, size_t *i,
                            char *buf, size_t *len)
{
    size_t j = *i + 1;

    if (line[j] == '?') {
        char number[16];

        snprintf(number, sizeof number, "%d", last_status);
        add_text(buf, len, number);
        *i = j + 1;
        return;
    }

    if (line[j] == '{') {
        size_t start = j + 1;
        size_t end = start;

        while (line[end] && line[end] != '}')
            end++;

        if (line[end] == '}') {
            char name[128];

            if (copy_name(name, sizeof name, line, start, end)) {
                const char *value = getenv(name);

                if (value)
                    add_text(buf, len, value);
            }
            *i = end + 1;
            return;
        }

        /* No closing brace: treat the '$' literally. */
        add_char(buf, len, '$');
        *i = j;
        return;
    }

    if (is_name_start((unsigned char)line[j])) {
        size_t end = j;
        char name[128];

        while (is_name_char((unsigned char)line[end]))
            end++;

        if (copy_name(name, sizeof name, line, j, end)) {
            const char *value = getenv(name);

            if (value)
                add_text(buf, len, value);
        }
        *i = end;
        return;
    }

    add_char(buf, len, '$');
    *i = j;
}

/*
 * If line[i] starts an operator, copy it into token and return its
 * length. Otherwise return 0.
 */
static int copy_operator(const char *line, size_t i, char *token)
{
    if (line[i] == '>' && line[i + 1] == '>') {
        token[0] = '>';
        token[1] = '>';
        token[2] = '\0';
        return 2;
    }

    if (line[i] == '>' || line[i] == '<' || line[i] == '|' ||
        line[i] == '&') {
        token[0] = line[i];
        token[1] = '\0';
        return 1;
    }

    return 0;
}

/* '...' - everything is literal, even $ and \. */
static void scan_single_quotes(const char *line, size_t *i,
                               char *word, size_t *w)
{
    (*i)++;                           /* opening quote */
    while (line[*i] && line[*i] != '\'')
        add_char(word, w, line[(*i)++]);
    if (line[*i] == '\'')
        (*i)++;                       /* closing quote */
}

/* "..." - $VAR expands, and \" \\ \$ become one character. */
static void scan_double_quotes(const char *line, size_t *i,
                               char *word, size_t *w)
{
    (*i)++;                           /* opening quote */
    while (line[*i] && line[*i] != '"') {
        if (line[*i] == '$') {
            expand_variable(line, i, word, w);
        } else if (line[*i] == '\\' &&
                   (line[*i + 1] == '"' || line[*i + 1] == '\\' ||
                    line[*i + 1] == '$')) {
            (*i)++;
            add_char(word, w, line[(*i)++]);
        } else {
            add_char(word, w, line[(*i)++]);
        }
    }
    if (line[*i] == '"')
        (*i)++;                       /* closing quote */
}

/*
 * Read one word into `word` and return 0, or return -1 if it does not
 * fit in WORD_MAX. The caller has already checked for whitespace and
 * operators, so this always consumes at least one character.
 */
static int scan_word(const char *line, size_t *i, char *word)
{
    size_t w = 0;

    word_overflow = 0;

    while (line[*i] && !is_space((unsigned char)line[*i]) &&
           !is_operator(line[*i])) {
        char c = line[*i];

        if (c == '\'')
            scan_single_quotes(line, i, word, &w);
        else if (c == '"')
            scan_double_quotes(line, i, word, &w);
        else if (c == '\\' && line[*i + 1]) {
            (*i)++;                   /* skip the backslash */
            add_char(word, &w, line[(*i)++]);
        } else if (c == '$')
            expand_variable(line, i, word, &w);
        else if (c == '~' && w == 0) {
            const char *home = getenv("HOME");

            add_text(word, &w, home ? home : "~");
            (*i)++;
        } else {
            add_char(word, &w, line[(*i)++]);
        }
    }

    word[w] = '\0';

    if (word_overflow) {
        fprintf(stderr, "mysh: word is too long (limit %d)\n",
                WORD_MAX - 1);
        return -1;
    }
    return 0;
}

/*
 * Split the line into tokens. Operators become their own tokens.
 * Returns the number of tokens, or -1 on error.
 */
static int tokenize(const char *line, char tokens[][WORD_MAX], int max_tokens)
{
    int n = 0;
    size_t i = 0;

    while (line[i]) {
        int op_len;

        while (is_space((unsigned char)line[i]))
            i++;
        if (!line[i])
            break;

        if (n >= max_tokens) {
            fprintf(stderr, "mysh: too many tokens\n");
            return -1;
        }

        op_len = copy_operator(line, i, tokens[n]);
        if (op_len > 0) {
            i += (size_t)op_len;
            n++;
            continue;
        }

        if (scan_word(line, &i, tokens[n]) < 0)
            return -1;
        n++;
    }

    return n;
}

/*
 * Reset the pipeline after a syntax error. There is nothing to free;
 * this only makes sure the caller cannot accidentally execute a
 * half-parsed line.
 */
static int fail(Pipeline *p)
{
    memset(p, 0, sizeof *p);
    return -1;
}

/*
 * Handle '<', '>' and '>>'. They consume the next token as a filename.
 */
static int add_redirect(Command *cur, char tokens[][WORD_MAX],
                        int ntok, int *ti, const char *token)
{
    int input = (strcmp(token, "<") == 0);
    int append = (strcmp(token, ">>") == 0);

    if (++(*ti) >= ntok) {
        fprintf(stderr, "mysh: syntax error: '%s' needs a filename\n", token);
        return -1;
    }
    if (is_operator(tokens[*ti][0])) {
        fprintf(stderr, "mysh: syntax error near '%s'\n", tokens[*ti]);
        return -1;
    }

    if (input) {
        snprintf(cur->infile, sizeof cur->infile, "%s", tokens[*ti]);
        cur->has_infile = 1;
    } else {
        snprintf(cur->outfile, sizeof cur->outfile, "%s", tokens[*ti]);
        cur->has_outfile = 1;
        cur->append = append;
    }
    return 0;
}

/*
 * Add one argument to the current command. argv[] points into words[],
 * so the array needs a NULL slot after the last real argument.
 */
static int add_argument(Command *cur, const char *token)
{
    if (cur->argc >= MAX_ARGS) {
        fprintf(stderr, "mysh: too many arguments (limit %d)\n", MAX_ARGS);
        return -1;
    }

    snprintf(cur->words[cur->argc], WORD_MAX, "%s", token);
    cur->argv[cur->argc] = cur->words[cur->argc];
    cur->argc++;
    cur->argv[cur->argc] = NULL;
    return 0;
}

int parse_line(const char *line, Pipeline *p)
{
    char tokens[MAX_TOKENS][WORD_MAX];
    int ntok;
    int stage = 0;
    Command *cur;

    memset(p, 0, sizeof *p);
    snprintf(p->raw, sizeof p->raw, "%s", line);

    ntok = tokenize(line, tokens, MAX_TOKENS);
    if (ntok < 0)
        return fail(p);
    if (ntok == 0)
        return 1;                     /* empty line */

    p->ncmds = 1;
    cur = &p->cmds[0];

    for (int ti = 0; ti < ntok; ti++) {
        char *token = tokens[ti];

        if (strcmp(token, "|") == 0) {
            if (cur->argc == 0) {
                fprintf(stderr,
                        "mysh: syntax error: empty command before '|'\n");
                return fail(p);
            }
            if (++stage >= MAX_STAGES) {
                fprintf(stderr, "mysh: pipeline is limited to %d commands\n",
                        MAX_STAGES);
                return fail(p);
            }
            cur = &p->cmds[stage];
            p->ncmds = stage + 1;
        } else if (strcmp(token, "<") == 0 || strcmp(token, ">") == 0 ||
                   strcmp(token, ">>") == 0) {
            if (add_redirect(cur, tokens, ntok, &ti, token) < 0)
                return fail(p);
        } else if (strcmp(token, "&") == 0) {
            p->background = 1;
        } else if (add_argument(cur, token) < 0) {
            return fail(p);
        }
    }

    if (cur->argc == 0) {
        fprintf(stderr, "mysh: syntax error: empty command\n");
        return fail(p);
    }

    return 0;
}
