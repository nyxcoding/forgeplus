#include "nyxium.h"

static const char *KEYWORDS[] = {
    "let", "fn", "return", "if", "elif", "else",
    "while", "for", "in", "and", "or", "not",
    "true", "false", "none",
    "print", "input", "len", "type", "int", "str",
    NULL
};

static TokenType KEYWORD_TYPES[] = {
    TOK_LET, TOK_FN, TOK_RETURN, TOK_IF, TOK_ELIF, TOK_ELSE,
    TOK_WHILE, TOK_FOR, TOK_IN, TOK_AND, TOK_OR, TOK_NOT,
    TOK_TRUE, TOK_FALSE, TOK_NONE,
    TOK_PRINT, TOK_INPUT, TOK_LEN, TOK_TYPE, TOK_INT_FN, TOK_STR_FN,
};

void lexer_init(Lexer *l, const char *source) {
    l->source = source;
    l->pos = 0;
    l->line = 1;
    l->col = 1;
}

static char current(Lexer *l) {
    return l->source[l->pos];
}

static char advance(Lexer *l) {
    char c = l->source[l->pos++];
    if (c == '\n') { l->line++; l->col = 1; }
    else { l->col++; }
    return c;
}

static int match(Lexer *l, char expected) {
    if (l->source[l->pos] == expected) { advance(l); return 1; }
    return 0;
}

static void skip_whitespace(Lexer *l) {
    while (current(l) && (current(l) == ' ' || current(l) == '\t' || current(l) == '\r'))
        advance(l);
}

static void skip_line_comment(Lexer *l) {
    while (current(l) && current(l) != '\n') advance(l);
}

static Token make_token(TokenType type, const char *val, int line, int col) {
    Token t;
    t.type = type;
    t.value = val;
    t.line = line;
    t.col = col;
    return t;
}

static Token read_number(Lexer *l) {
    int line = l->line, col = l->col;
    int start = l->pos;
    int is_float = 0;

    while (isdigit(current(l))) advance(l);
    if (current(l) == '.' && isdigit(l->source[l->pos + 1])) {
        is_float = 1;
        advance(l); /* skip '.' */
        while (isdigit(current(l))) advance(l);
    }

    int len = l->pos - start;
    char *buf = (char *)malloc(len + 1);
    memcpy(buf, l->source + start, len);
    buf[len] = '\0';
    return make_token(is_float ? TOK_FLOAT : TOK_INT, buf, line, col);
}

static Token read_string(Lexer *l) {
    int line = l->line, col = l->col;
    advance(l); /* skip opening quote */
    char quote = l->source[l->pos - 1];

    int start = l->pos;
    while (current(l) && current(l) != quote) {
        if (current(l) == '\\') advance(l); /* skip escaped char */
        advance(l);
    }

    int len = l->pos - start;
    char *buf = (char *)malloc(len + 1);
    memcpy(buf, l->source + start, len);
    buf[len] = '\0';

    if (current(l) == quote) advance(l); /* skip closing quote */
    return make_token(TOK_STRING, buf, line, col);
}

static Token read_identifier(Lexer *l) {
    int line = l->line, col = l->col;
    int start = l->pos;

    while (isalnum(current(l)) || current(l) == '_') advance(l);

    int len = l->pos - start;
    char *buf = (char *)malloc(len + 1);
    memcpy(buf, l->source + start, len);
    buf[len] = '\0';

    /* Check keywords */
    for (int i = 0; KEYWORDS[i]; i++) {
        if (strcmp(buf, KEYWORDS[i]) == 0)
            return make_token(KEYWORD_TYPES[i], buf, line, col);
    }

    return make_token(TOK_IDENT, buf, line, col);
}

Token lexer_next(Lexer *l) {
    skip_whitespace(l);

    if (current(l) == '#') {
        skip_line_comment(l);
        skip_whitespace(l);
    }

    int line = l->line, col = l->col;

    if (current(l) == '\0')
        return make_token(TOK_EOF, "\\0", line, col);

    if (current(l) == '\n') {
        advance(l);
        return make_token(TOK_NEWLINE, "\\n", line, col);
    }

    if (isdigit(current(l)))  return read_number(l);
    if (current(l) == '"' || current(l) == '\'') return read_string(l);
    if (isalpha(current(l)) || current(l) == '_') return read_identifier(l);

    char c = advance(l);
    switch (c) {
        case '+': return make_token(TOK_PLUS, "+", line, col);
        case '-':
            if (match(l, '>')) return make_token(TOK_ARROW, "->", line, col);
            return make_token(TOK_MINUS, "-", line, col);
        case '*': return make_token(TOK_STAR, "*", line, col);
        case '/': return make_token(TOK_SLASH, "/", line, col);
        case '%': return make_token(TOK_PERCENT, "%", line, col);
        case '^': return make_token(TOK_CARET, "^", line, col);
        case '=':
            if (match(l, '=')) return make_token(TOK_EQ, "==", line, col);
            return make_token(TOK_ASSIGN, "=", line, col);
        case '!':
            if (match(l, '=')) return make_token(TOK_NEQ, "!=", line, col);
            break;
        case '<':
            if (match(l, '=')) return make_token(TOK_LTE, "<=", line, col);
            return make_token(TOK_LT, "<", line, col);
        case '>':
            if (match(l, '=')) return make_token(TOK_GTE, ">=", line, col);
            return make_token(TOK_GT, ">", line, col);
        case '(': return make_token(TOK_LPAREN, "(", line, col);
        case ')': return make_token(TOK_RPAREN, ")", line, col);
        case '{': return make_token(TOK_LBRACE, "{", line, col);
        case '}': return make_token(TOK_RBRACE, "}", line, col);
        case '[': return make_token(TOK_LBRACKET, "[", line, col);
        case ']': return make_token(TOK_RBRACKET, "]", line, col);
        case ',': return make_token(TOK_COMMA, ",", line, col);
        case ':': return make_token(TOK_COLON, ":", line, col);
        case ';': return make_token(TOK_SEMICOLON, ";", line, col);
    }

    fprintf(stderr, "[Nyxium] L%d:C%d: Unexpected character '%c'\n", line, col, c);
    exit(1);
}
