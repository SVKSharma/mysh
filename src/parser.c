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
