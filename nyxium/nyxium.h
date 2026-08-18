#ifndef NYXIUM_H
#define NYXIUM_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include <stdarg.h>

/* ======================== TYPES ======================== */

typedef enum {
    // Literals
    TOK_INT, TOK_FLOAT, TOK_STRING, TOK_IDENT,
    TOK_TRUE, TOK_FALSE, TOK_NONE,

    // Keywords
    TOK_LET, TOK_FN, TOK_RETURN,
    TOK_IF, TOK_ELIF, TOK_ELSE,
    TOK_WHILE, TOK_FOR, TOK_IN,
    TOK_AND, TOK_OR, TOK_NOT,

    // Operators
    TOK_PLUS, TOK_MINUS, TOK_STAR, TOK_SLASH, TOK_PERCENT, TOK_CARET,
    TOK_EQ, TOK_NEQ, TOK_LT, TOK_GT, TOK_LTE, TOK_GTE,
    TOK_ASSIGN,

    // Delimiters
    TOK_LPAREN, TOK_RPAREN, TOK_LBRACE, TOK_RBRACE,
    TOK_LBRACKET, TOK_RBRACKET,
    TOK_COMMA, TOK_COLON, TOK_ARROW,
    TOK_NEWLINE, TOK_SEMICOLON,

    // Built-ins
    TOK_PRINT, TOK_INPUT, TOK_LEN, TOK_TYPE,
    TOK_INT_FN, TOK_STR_FN,

    TOK_EOF
} TokenType;

typedef struct {
    TokenType type;
    const char *value;
    int line;
    int col;
} Token;

/* ======================== LEXER ======================== */

typedef struct {
    const char *source;
    int pos;
    int line;
    int col;
} Lexer;

/* ======================== AST ======================== */

typedef enum {
    NODE_INT, NODE_FLOAT, NODE_STRING, NODE_BOOL, NODE_NONE,
    NODE_IDENT,
    NODE_BINARY, NODE_UNARY,
    NODE_ASSIGN, NODE_LET,
    NODE_IF, NODE_WHILE, NODE_FOR,
    NODE_FN_DEF, NODE_FN_CALL, NODE_RETURN,
    NODE_BLOCK, NODE_PROGRAM,
    NODE_PRINT, NODE_LIST, NODE_INDEX,
} NodeType;

typedef struct AstNode AstNode;

/* Forward declare ASTList */
typedef struct {
    AstNode **items;
    int count;
    int capacity;
} ASTList;

struct AstNode {
    NodeType type;
    int line;
    union {
        /* Literals */
        long int_val;
        double float_val;
        char *string_val;
        int bool_val;

        /* Identifier */
        char *ident_val;

        /* Binary op: left op right */
        struct { TokenType op; AstNode *left; AstNode *right; } binary;

        /* Unary op: op operand */
        struct { TokenType op; AstNode *operand; } unary;

        /* Assignment: name value */
        struct { char *name; AstNode *value; } assign;

        /* Let: name value */
        struct { char *name; AstNode *value; } let;

        /* If: condition then_branch elif_branches (AstNode** array) else_branch */
        struct {
            AstNode *condition;
            AstNode *then_branch;
            AstNode **elif_conds;
            AstNode **elif_bodies;
            int elif_count;
            AstNode *else_branch;
        } if_stmt;

        /* While: condition body */
        struct { AstNode *condition; AstNode *body; } while_stmt;

        /* For: var iterable body */
        struct { char *var_name; AstNode *iterable; AstNode *body; } for_stmt;

        /* Function definition: name params body */
        struct { char *name; char **params; int param_count; AstNode *body; } fn_def;

        /* Function call: name args */
        struct { char *name; ASTList args; } fn_call;

        /* Return: value (can be NULL) */
        struct { AstNode *value; } return_val;

        /* Block / Program: list of statements */
        struct { ASTList stmts; } block;

        /* Print: args */
        struct { ASTList args; } print_stmt;

        /* List literal */
        struct { ASTList elements; } list;

        /* Index: object index */
        struct { AstNode *object; AstNode *index; } index_expr;
    } as;
};

/* ======================== RUNTIME VALUES ======================== */

typedef enum {
    VAL_INT, VAL_FLOAT, VAL_STRING, VAL_BOOL, VAL_NONE,
    VAL_FUNCTION, VAL_LIST, VAL_NATIVE,
} ValueType;

typedef struct Value Value;
typedef struct Environment Environment;

/* Native function pointer */
typedef Value (*NativeFn)(Value *args, int arg_count);

struct Value {
    ValueType type;
    union {
        long int_val;
        double float_val;
        char *string_val;
        int bool_val;

        /* User-defined function */
        struct {
            char **params;
            int param_count;
            AstNode *body;
            Environment *closure;
        } func;

        /* List */
        struct {
            Value *items;
            int count;
            int capacity;
        } list;

        /* Built-in/native function */
        struct {
            NativeFn fn;
            char *name;
        } native;
    } as;
};

/* ======================== ENVIRONMENT ======================== */

typedef struct {
    char *name;
    Value value;
} Binding;

struct Environment {
    Binding *bindings;
    int count;
    int capacity;
    Environment *parent;
};

/* ======================== INTERPRETER ======================== */

typedef struct {
    Environment *globals;
} Interpreter;

/* Runtime error */
void nyx_error(int line, const char *fmt, ...);

/* ======================== LEXER FUNCTIONS ======================== */
void lexer_init(Lexer *lexer, const char *source);
Token lexer_next(Lexer *lexer);
Token lexer_peek(Lexer *lexer);

/* ======================== PARSER FUNCTIONS ======================== */
AstNode *parser_parse(Token *tokens, int token_count);

/* ======================== ENVIRONMENT FUNCTIONS ======================== */
Environment *env_create(Environment *parent);
void env_free(Environment *env);
void env_set(Environment *env, const char *name, Value value);
int env_get(Environment *env, const char *name, Value *out);
int env_set_existing(Environment *env, const char *name, Value value);

/* ======================== VALUE FUNCTIONS ======================== */
Value val_int(long v);
Value val_float(double v);
Value val_string(const char *v);
Value val_bool(int v);
Value val_none(void);
Value val_function(char **params, int param_count, AstNode *body, Environment *closure);
Value val_list(void);
Value val_native(NativeFn fn, const char *name);
void val_free(Value *v);
Value val_copy(Value *v);
void val_print(Value *v);

/* ======================== INTERPRETER FUNCTIONS ======================== */
void interp_init(Interpreter *interp);
Value interp_exec(Interpreter *interp, AstNode *node);
Value interp_run_source(Interpreter *interp, const char *source);
void interp_free(Interpreter *interp);

#endif
