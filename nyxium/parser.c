#include "nyxium.h"

typedef struct {
    Token *tokens;
    int count;
    int pos;
} Parser;

static Token cur(Parser *p) { return p->tokens[p->pos]; }
static Token advance_p(Parser *p) { return p->tokens[p->pos++]; }

static int check(Parser *p, TokenType type) {
    return cur(p).type == type;
}

static int match_p(Parser *p, TokenType type) {
    if (check(p, type)) { advance_p(p); return 1; }
    return 0;
}

static Token expect(Parser *p, TokenType type, const char *msg) {
    if (check(p, type)) return advance_p(p);
    fprintf(stderr, "[Nyxium] L%d:C%d: Expected %s, got %s\n",
            cur(p).line, cur(p).col, msg,
            cur(p).value ? cur(p).value : "unknown");
    exit(1);
}

/* Forward declarations */
static AstNode *parse_statement(Parser *p);
static AstNode *parse_expr(Parser *p);
static AstNode *parse_block(Parser *p);
static AstNode *parse_primary(Parser *p);

/* ---------- Utility ---------- */

static AstNode *make_node(NodeType type, int line) {
    AstNode *n = (AstNode *)calloc(1, sizeof(AstNode));
    n->type = type;
    n->line = line;
    return n;
}

static void astlist_init(ASTList *l) { l->items = NULL; l->count = 0; l->capacity = 0; }

static void astlist_push(ASTList *l, AstNode *node) {
    if (l->count >= l->capacity) {
        l->capacity = l->capacity ? l->capacity * 2 : 4;
        l->items = (AstNode **)realloc(l->items, sizeof(AstNode *) * l->capacity);
    }
    l->items[l->count++] = node;
}

/* ---------- Expression Parser (Pratt) ---------- */

static int precedence(TokenType t) {
    switch (t) {
        case TOK_OR:                          return 1;
        case TOK_AND:                         return 2;
        case TOK_EQ: case TOK_NEQ:            return 3;
        case TOK_LT: case TOK_GT:
        case TOK_LTE: case TOK_GTE:           return 4;
        case TOK_PLUS: case TOK_MINUS:        return 5;
        case TOK_STAR: case TOK_SLASH:
        case TOK_PERCENT:                     return 6;
        case TOK_CARET:                       return 7;
        case TOK_NOT:                         return 8;
        default:                              return -1;
    }
}

static AstNode *parse_primary(Parser *p) {
    Token t = cur(p);

    if (match_p(p, TOK_INT)) {
        AstNode *n = make_node(NODE_INT, t.line);
        n->as.int_val = strtol(t.value, NULL, 10);
        return n;
    }
    if (match_p(p, TOK_FLOAT)) {
        AstNode *n = make_node(NODE_FLOAT, t.line);
        n->as.float_val = strtod(t.value, NULL);
        return n;
    }
    if (match_p(p, TOK_STRING)) {
        AstNode *n = make_node(NODE_STRING, t.line);
        n->as.string_val = strdup(t.value);
        return n;
    }
    if (match_p(p, TOK_TRUE)) {
        AstNode *n = make_node(NODE_BOOL, t.line);
        n->as.bool_val = 1;
        return n;
    }
    if (match_p(p, TOK_FALSE)) {
        AstNode *n = make_node(NODE_BOOL, t.line);
        n->as.bool_val = 0;
        return n;
    }
    if (match_p(p, TOK_NONE)) {
        return make_node(NODE_NONE, t.line);
    }

    /* Identifier or built-in function call */
    if (check(p, TOK_IDENT) || check(p, TOK_LEN) || check(p, TOK_TYPE)
        || check(p, TOK_INT_FN) || check(p, TOK_STR_FN)) {
        Token id = advance_p(p);
        if (match_p(p, TOK_LPAREN)) {
            AstNode *n = make_node(NODE_FN_CALL, id.line);
            n->as.fn_call.name = strdup(id.value);
            astlist_init(&n->as.fn_call.args);
            if (!check(p, TOK_RPAREN)) {
                do {
                    astlist_push(&n->as.fn_call.args, parse_expr(p));
                } while (match_p(p, TOK_COMMA));
            }
            expect(p, TOK_RPAREN, "')'");
            return n;
        }
        /* Indexing: ident[expr] */
        if (match_p(p, TOK_LBRACKET)) {
            AstNode *obj = make_node(NODE_IDENT, id.line);
            obj->as.ident_val = strdup(id.value);
            AstNode *idx = parse_expr(p);
            expect(p, TOK_RBRACKET, "']'");
            AstNode *n = make_node(NODE_INDEX, id.line);
            n->as.index_expr.object = obj;
            n->as.index_expr.index = idx;
            return n;
        }
        AstNode *n = make_node(NODE_IDENT, id.line);
        n->as.ident_val = strdup(id.value);
        return n;
    }

    /* List literal */
    if (match_p(p, TOK_LBRACKET)) {
        AstNode *n = make_node(NODE_LIST, t.line);
        astlist_init(&n->as.list.elements);
        if (!check(p, TOK_RBRACKET)) {
            do {
                astlist_push(&n->as.list.elements, parse_expr(p));
            } while (match_p(p, TOK_COMMA));
        }
        expect(p, TOK_RBRACKET, "']'");
        return n;
    }

    /* Parenthesized expression */
    if (match_p(p, TOK_LPAREN)) {
        AstNode *expr = parse_expr(p);
        expect(p, TOK_RPAREN, "')'");
        return expr;
    }

    /* Unary operators */
    if (check(p, TOK_MINUS) || check(p, TOK_NOT)) {
        Token op = advance_p(p);
        AstNode *n = make_node(NODE_UNARY, t.line);
        n->as.unary.op = op.type;
        n->as.unary.operand = parse_primary(p);
        return n;
    }

    fprintf(stderr, "[Nyxium] L%d:C%d: Unexpected token '%s'\n", t.line, t.col, t.value);
    exit(1);
}

static AstNode *parse_expr_prec(Parser *p, int min_prec) {
    AstNode *left = parse_primary(p);

    while (1) {
        TokenType op_type = cur(p).type;
        int prec = precedence(op_type);
        if (prec < min_prec) break;

        Token op = advance_p(p);
        AstNode *right = parse_expr_prec(p, prec + (op_type == TOK_CARET ? 0 : 1));

        AstNode *node = make_node(NODE_BINARY, op.line);
        node->as.binary.op = op.type;
        node->as.binary.left = left;
        node->as.binary.right = right;
        left = node;
    }

    return left;
}

static AstNode *parse_expr(Parser *p) {
    return parse_expr_prec(p, 1);
}

/* ---------- Statement Parser ---------- */

static AstNode *parse_block(Parser *p) {
    Token t = cur(p);
    AstNode *block = make_node(NODE_BLOCK, t.line);
    astlist_init(&block->as.block.stmts);

    /* Optional newline after brace */
    match_p(p, TOK_NEWLINE);

    while (!check(p, TOK_RBRACE) && !check(p, TOK_EOF)) {
        astlist_push(&block->as.block.stmts, parse_statement(p));
        match_p(p, TOK_NEWLINE);
        match_p(p, TOK_SEMICOLON);
    }

    expect(p, TOK_RBRACE, "'}'");
    return block;
}

static AstNode *parse_fn_def(Parser *p) {
    Token t = advance_p(p); /* 'fn' */
    Token name = expect(p, TOK_IDENT, "function name");

    AstNode *n = make_node(NODE_FN_DEF, t.line);
    n->as.fn_def.name = strdup(name.value);
    n->as.fn_def.param_count = 0;
    n->as.fn_def.params = NULL;

    expect(p, TOK_LPAREN, "'('");
    if (!check(p, TOK_RPAREN)) {
        do {
            Token param = expect(p, TOK_IDENT, "parameter name");
            n->as.fn_def.params = realloc(n->as.fn_def.params,
                sizeof(char *) * (n->as.fn_def.param_count + 1));
            n->as.fn_def.params[n->as.fn_def.param_count++] = strdup(param.value);
        } while (match_p(p, TOK_COMMA));
    }
    expect(p, TOK_RPAREN, "')'");
    expect(p, TOK_LBRACE, "'{'");
    n->as.fn_def.body = parse_block(p);
    return n;
}

static AstNode *parse_if(Parser *p) {
    Token t = advance_p(p); /* 'if' */
    AstNode *n = make_node(NODE_IF, t.line);
    n->as.if_stmt.condition = parse_expr(p);
    expect(p, TOK_LBRACE, "'{'");
    n->as.if_stmt.then_branch = parse_block(p);

    n->as.if_stmt.elif_count = 0;
    n->as.if_stmt.elif_conds = NULL;
    n->as.if_stmt.elif_bodies = NULL;
    n->as.if_stmt.else_branch = NULL;

    while (check(p, TOK_ELIF)) {
        advance_p(p);
        n->as.if_stmt.elif_count++;
        n->as.if_stmt.elif_conds = realloc(n->as.if_stmt.elif_conds,
            sizeof(AstNode *) * n->as.if_stmt.elif_count);
        n->as.if_stmt.elif_bodies = realloc(n->as.if_stmt.elif_bodies,
            sizeof(AstNode *) * n->as.if_stmt.elif_count);
        n->as.if_stmt.elif_conds[n->as.if_stmt.elif_count - 1] = parse_expr(p);
        expect(p, TOK_LBRACE, "'{'");
        n->as.if_stmt.elif_bodies[n->as.if_stmt.elif_count - 1] = parse_block(p);
    }

    if (check(p, TOK_ELSE)) {
        advance_p(p);
        expect(p, TOK_LBRACE, "'{'");
        n->as.if_stmt.else_branch = parse_block(p);
    }

    return n;
}

static AstNode *parse_while(Parser *p) {
    Token t = advance_p(p);
    AstNode *n = make_node(NODE_WHILE, t.line);
    n->as.while_stmt.condition = parse_expr(p);
    expect(p, TOK_LBRACE, "'{'");
    n->as.while_stmt.body = parse_block(p);
    return n;
}

static AstNode *parse_for(Parser *p) {
    Token t = advance_p(p);
    Token var = expect(p, TOK_IDENT, "loop variable");
    expect(p, TOK_IN, "'in'");
    AstNode *iter = parse_expr(p);
    expect(p, TOK_LBRACE, "'{'");

    AstNode *n = make_node(NODE_FOR, t.line);
    n->as.for_stmt.var_name = strdup(var.value);
    n->as.for_stmt.iterable = iter;
    n->as.for_stmt.body = parse_block(p);
    return n;
}

static AstNode *parse_statement(Parser *p) {
    /* Skip extra newlines */
    while (check(p, TOK_NEWLINE)) advance_p(p);
    if (check(p, TOK_EOF)) return NULL;

    /* let */
    if (check(p, TOK_LET)) {
        Token t = advance_p(p);
        Token name = expect(p, TOK_IDENT, "variable name");
        expect(p, TOK_ASSIGN, "'='");
        AstNode *n = make_node(NODE_LET, t.line);
        n->as.let.name = strdup(name.value);
        n->as.let.value = parse_expr(p);
        return n;
    }

    /* fn */
    if (check(p, TOK_FN)) return parse_fn_def(p);

    /* return */
    if (check(p, TOK_RETURN)) {
        Token t = advance_p(p);
        AstNode *n = make_node(NODE_RETURN, t.line);
        n->as.return_val.value = check(p, TOK_NEWLINE) || check(p, TOK_RBRACE)
            ? NULL : parse_expr(p);
        return n;
    }

    /* if */
    if (check(p, TOK_IF)) return parse_if(p);

    /* while */
    if (check(p, TOK_WHILE)) return parse_while(p);

    /* for */
    if (check(p, TOK_FOR)) return parse_for(p);

    /* print */
    if (check(p, TOK_PRINT)) {
        Token t = advance_p(p);
        AstNode *n = make_node(NODE_PRINT, t.line);
        astlist_init(&n->as.print_stmt.args);
        expect(p, TOK_LPAREN, "'('");
        if (!check(p, TOK_RPAREN)) {
            do {
                astlist_push(&n->as.print_stmt.args, parse_expr(p));
            } while (match_p(p, TOK_COMMA));
        }
        expect(p, TOK_RPAREN, "')'");
        return n;
    }

    /* Assignment: ident = expr or ident[expr] = expr */
    if (check(p, TOK_IDENT)) {
        Token name = cur(p);
        advance_p(p);

        if (match_p(p, TOK_ASSIGN)) {
            AstNode *n = make_node(NODE_ASSIGN, name.line);
            n->as.assign.name = strdup(name.value);
            n->as.assign.value = parse_expr(p);
            return n;
        }

        /* Put it back by resetting pos (hacky but works for simple case) */
        p->pos--;
    }

    /* Expression statement (e.g. function call) */
    AstNode *expr = parse_expr(p);
    return expr;
}

AstNode *parser_parse(Token *tokens, int token_count) {
    Parser p;
    p.tokens = tokens;
    p.count = token_count;
    p.pos = 0;

    AstNode *prog = make_node(NODE_PROGRAM, 1);
    astlist_init(&prog->as.block.stmts);

    while (!check(&p, TOK_EOF)) {
        match_p(&p, TOK_NEWLINE);
        if (check(&p, TOK_EOF)) break;
        AstNode *stmt = parse_statement(&p);
        if (stmt) astlist_push(&prog->as.block.stmts, stmt);
        match_p(&p, TOK_NEWLINE);
        match_p(&p, TOK_SEMICOLON);
    }

    return prog;
}
