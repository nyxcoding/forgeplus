#include "nyxium.h"

/* ======================== ERROR ======================== */

void nyx_error(int line, const char *fmt, ...) {
    fprintf(stderr, "[Nyxium] Runtime Error (line %d): ", line);
    va_list args;
    va_start(args, fmt);
    vfprintf(stderr, fmt, args);
    va_end(args);
    fprintf(stderr, "\n");
    exit(1);
}

/* Forward declaration */
static void val_list_push(Value *list, Value item);

/* ======================== VALUES ======================== */

Value val_int(long v)        { Value val; val.type = VAL_INT; val.as.int_val = v; return val; }
Value val_float(double v)    { Value val; val.type = VAL_FLOAT; val.as.float_val = v; return val; }
Value val_bool(int v)        { Value val; val.type = VAL_BOOL; val.as.bool_val = v; return val; }
Value val_none(void)         { Value val; val.type = VAL_NONE; return val; }

Value val_string(const char *v) {
    Value val;
    val.type = VAL_STRING;
    val.as.string_val = strdup(v);
    return val;
}

Value val_list(void) {
    Value val;
    val.type = VAL_LIST;
    val.as.list.items = NULL;
    val.as.list.count = 0;
    val.as.list.capacity = 0;
    return val;
}

Value val_native(NativeFn fn, const char *name) {
    Value val;
    val.type = VAL_NATIVE;
    val.as.native.fn = fn;
    val.as.native.name = strdup(name);
    return val;
}

Value val_function(char **params, int param_count, AstNode *body, Environment *closure) {
    Value val;
    val.type = VAL_FUNCTION;
    val.as.func.params = params;
    val.as.func.param_count = param_count;
    val.as.func.body = body;
    val.as.func.closure = closure;
    return val;
}

Value val_copy(Value *v) {
    switch (v->type) {
        case VAL_INT:     return val_int(v->as.int_val);
        case VAL_FLOAT:   return val_float(v->as.float_val);
        case VAL_BOOL:    return val_bool(v->as.bool_val);
        case VAL_NONE:    return val_none();
        case VAL_STRING:  return val_string(v->as.string_val);
        case VAL_NATIVE:  return val_native(v->as.native.fn, v->as.native.name);
        case VAL_FUNCTION:
            return val_function(v->as.func.params, v->as.func.param_count,
                                v->as.func.body, v->as.func.closure);
        case VAL_LIST: {
            Value val = val_list();
            for (int i = 0; i < v->as.list.count; i++)
                val_list_push(&val, val_copy(&v->as.list.items[i]));
            return val;
        }
    }
    return val_none();
}

void val_free(Value *v) {
    if (v->type == VAL_STRING) free(v->as.string_val);
    if (v->type == VAL_NATIVE) free(v->as.native.name);
    if (v->type == VAL_LIST) {
        for (int i = 0; i < v->as.list.count; i++)
            val_free(&v->as.list.items[i]);
        free(v->as.list.items);
    }
}

static void val_list_push(Value *list, Value item) {
    if (list->as.list.count >= list->as.list.capacity) {
        list->as.list.capacity = list->as.list.capacity ? list->as.list.capacity * 2 : 4;
        list->as.list.items = realloc(list->as.list.items,
            sizeof(Value) * list->as.list.capacity);
    }
    list->as.list.items[list->as.list.count++] = item;
}

static void print_indent(Value v) {
    switch (v.type) {
        case VAL_INT:     printf("%ld", v.as.int_val); break;
        case VAL_FLOAT:   printf("%g", v.as.float_val); break;
        case VAL_STRING:  printf("%s", v.as.string_val); break;
        case VAL_BOOL:    printf(v.as.bool_val ? "true" : "false"); break;
        case VAL_NONE:    printf("none"); break;
        case VAL_FUNCTION:printf("<fn %s>", v.as.func.params ? "(function)" : "(fn)"); break;
        case VAL_NATIVE:  printf("<native %s>", v.as.native.name); break;
        case VAL_LIST: {
            printf("[");
            for (int i = 0; i < v.as.list.count; i++) {
                if (i > 0) printf(", ");
                print_indent(v.as.list.items[i]);
            }
            printf("]");
            break;
        }
    }
}

void val_print(Value *v) { print_indent(*v); }

static int is_truthy(Value v) {
    switch (v.type) {
        case VAL_BOOL:    return v.as.bool_val;
        case VAL_NONE:    return 0;
        case VAL_INT:     return v.as.int_val != 0;
        case VAL_FLOAT:   return v.as.float_val != 0.0;
        case VAL_STRING:  return v.as.string_val[0] != '\0';
        case VAL_LIST:    return v.as.list.count > 0;
        default:          return 1;
    }
}

static int values_equal(Value a, Value b) {
    if (a.type != b.type) return 0;
    switch (a.type) {
        case VAL_INT:    return a.as.int_val == b.as.int_val;
        case VAL_FLOAT:  return a.as.float_val == b.as.float_val;
        case VAL_BOOL:   return a.as.bool_val == b.as.bool_val;
        case VAL_NONE:   return 1;
        case VAL_STRING: return strcmp(a.as.string_val, b.as.string_val) == 0;
        default:         return 0;
    }
}

/* ======================== ENVIRONMENT ======================== */

Environment *env_create(Environment *parent) {
    Environment *env = (Environment *)calloc(1, sizeof(Environment));
    env->parent = parent;
    return env;
}

void env_free(Environment *env) {
    for (int i = 0; i < env->count; i++) {
        free(env->bindings[i].name);
        val_free(&env->bindings[i].value);
    }
    free(env->bindings);
    free(env);
}

void env_set(Environment *env, const char *name, Value value) {
    /* Update existing */
    for (int i = 0; i < env->count; i++) {
        if (strcmp(env->bindings[i].name, name) == 0) {
            val_free(&env->bindings[i].value);
            env->bindings[i].value = value;
            return;
        }
    }
    /* New binding */
    if (env->count >= env->capacity) {
        env->capacity = env->capacity ? env->capacity * 2 : 8;
        env->bindings = realloc(env->bindings, sizeof(Binding) * env->capacity);
    }
    env->bindings[env->count].name = strdup(name);
    env->bindings[env->count].value = value;
    env->count++;
}

int env_get(Environment *env, const char *name, Value *out) {
    for (int i = 0; i < env->count; i++) {
        if (strcmp(env->bindings[i].name, name) == 0) {
            *out = env->bindings[i].value;
            return 1;
        }
    }
    if (env->parent) return env_get(env->parent, name, out);
    return 0;
}

int env_set_existing(Environment *env, const char *name, Value value) {
    for (int i = 0; i < env->count; i++) {
        if (strcmp(env->bindings[i].name, name) == 0) {
            val_free(&env->bindings[i].value);
            env->bindings[i].value = value;
            return 1;
        }
    }
    if (env->parent) return env_set_existing(env->parent, name, value);
    return 0;
}

/* ======================== BUILT-IN FUNCTIONS ======================== */

static Value builtin_print(Value *args, int argc) {
    for (int i = 0; i < argc; i++) {
        if (i > 0) printf(" ");
        val_print(&args[i]);
    }
    printf("\n");
    return val_none();
}

static Value builtin_input(Value *args, int argc) {
    if (argc > 0) { val_print(&args[0]); }
    char buf[4096];
    if (fgets(buf, sizeof(buf), stdin)) {
        buf[strcspn(buf, "\r\n")] = '\0';
        return val_string(buf);
    }
    return val_string("");
}

static Value builtin_len(Value *args, int argc) {
    if (argc != 1) nyx_error(0, "len() takes exactly 1 argument");
    if (args[0].type == VAL_STRING)
        return val_int((long)strlen(args[0].as.string_val));
    if (args[0].type == VAL_LIST)
        return val_int(args[0].as.list.count);
    nyx_error(0, "len() expects a string or list");
    return val_none();
}

static Value builtin_type(Value *args, int argc) {
    if (argc != 1) nyx_error(0, "type() takes exactly 1 argument");
    switch (args[0].type) {
        case VAL_INT:     return val_string("int");
        case VAL_FLOAT:   return val_string("float");
        case VAL_STRING:  return val_string("string");
        case VAL_BOOL:    return val_string("bool");
        case VAL_NONE:    return val_string("none");
        case VAL_LIST:    return val_string("list");
        case VAL_FUNCTION:return val_string("function");
        case VAL_NATIVE:  return val_string("function");
    }
    return val_string("unknown");
}

static Value builtin_to_int(Value *args, int argc) {
    if (argc != 1) nyx_error(0, "int() takes exactly 1 argument");
    switch (args[0].type) {
        case VAL_INT:    return val_int(args[0].as.int_val);
        case VAL_FLOAT:  return val_int((long)args[0].as.float_val);
        case VAL_STRING: return val_int(strtol(args[0].as.string_val, NULL, 10));
        case VAL_BOOL:   return val_int(args[0].as.bool_val ? 1 : 0);
        default:         nyx_error(0, "Cannot convert to int");
    }
    return val_none();
}

static Value builtin_to_string(Value *args, int argc) {
    if (argc != 1) nyx_error(0, "str() takes exactly 1 argument");
    char buf[256];
    switch (args[0].type) {
        case VAL_INT:    snprintf(buf, sizeof(buf), "%ld", args[0].as.int_val); break;
        case VAL_FLOAT:  snprintf(buf, sizeof(buf), "%g", args[0].as.float_val); break;
        case VAL_STRING: return val_string(args[0].as.string_val);
        case VAL_BOOL:   return val_string(args[0].as.bool_val ? "true" : "false");
        case VAL_NONE:   return val_string("none");
        default:         snprintf(buf, sizeof(buf), "<object>"); break;
    }
    return val_string(buf);
}

/* ======================== INTERPRETER ======================== */

static Value exec_block(Interpreter *interp, AstNode *block, Environment *env);

static Value exec_expr(Interpreter *interp, AstNode *node, Environment *env) {
    switch (node->type) {
        case NODE_INT:    return val_int(node->as.int_val);
        case NODE_FLOAT:  return val_float(node->as.float_val);
        case NODE_STRING: return val_string(node->as.string_val);
        case NODE_BOOL:   return val_bool(node->as.bool_val);
        case NODE_NONE:   return val_none();

        case NODE_IDENT: {
            Value v;
            if (!env_get(env, node->as.ident_val, &v))
                nyx_error(node->line, "Undefined variable '%s'", node->as.ident_val);
            return v;
        }

        case NODE_LIST: {
            Value list = val_list();
            for (int i = 0; i < node->as.list.elements.count; i++)
                val_list_push(&list, exec_expr(interp, node->as.list.elements.items[i], env));
            return list;
        }

        case NODE_INDEX: {
            Value obj = exec_expr(interp, node->as.index_expr.object, env);
            Value idx = exec_expr(interp, node->as.index_expr.index, env);
            if (obj.type == VAL_LIST && idx.type == VAL_INT) {
                long i = idx.as.int_val;
                if (i < 0 || i >= obj.as.list.count)
                    nyx_error(node->line, "List index out of bounds: %ld", i);
                return val_copy(&obj.as.list.items[i]);
            }
            if (obj.type == VAL_STRING && idx.type == VAL_INT) {
                long i = idx.as.int_val;
                if (i < 0 || i >= (long)strlen(obj.as.string_val))
                    nyx_error(node->line, "String index out of bounds: %ld", i);
                char s[2] = { obj.as.string_val[i], '\0' };
                return val_string(s);
            }
            nyx_error(node->line, "Cannot index this type");
            return val_none();
        }

        case NODE_BINARY: {
            /* Short-circuit for and/or */
            if (node->as.binary.op == TOK_AND) {
                Value l = exec_expr(interp, node->as.binary.left, env);
                if (!is_truthy(l)) return val_bool(0);
                Value r = exec_expr(interp, node->as.binary.right, env);
                return val_bool(is_truthy(r));
            }
            if (node->as.binary.op == TOK_OR) {
                Value l = exec_expr(interp, node->as.binary.left, env);
                if (is_truthy(l)) return val_bool(1);
                Value r = exec_expr(interp, node->as.binary.right, env);
                return val_bool(is_truthy(r));
            }

            Value l = exec_expr(interp, node->as.binary.left, env);
            Value r = exec_expr(interp, node->as.binary.right, env);
            TokenType op = node->as.binary.op;

            /* String concatenation */
            if (op == TOK_PLUS && l.type == VAL_STRING && r.type == VAL_STRING) {
                size_t len = strlen(l.as.string_val) + strlen(r.as.string_val) + 1;
                char *buf = malloc(len);
                snprintf(buf, len, "%s%s", l.as.string_val, r.as.string_val);
                Value v = val_string(buf);
                free(buf);
                return v;
            }

            /* Numeric operations */
            double lv, rv;
            int is_float = (l.type == VAL_FLOAT || r.type == VAL_FLOAT);
            if (l.type == VAL_INT) lv = l.as.int_val;
            else if (l.type == VAL_FLOAT) lv = l.as.float_val;
            else nyx_error(node->line, "Left operand must be numeric");
            if (r.type == VAL_INT) rv = r.as.int_val;
            else if (r.type == VAL_FLOAT) rv = r.as.float_val;
            else nyx_error(node->line, "Right operand must be numeric");

            switch (op) {
                case TOK_PLUS:    return is_float ? val_float(lv + rv) : val_int((long)lv + (long)rv);
                case TOK_MINUS:   return is_float ? val_float(lv - rv) : val_int((long)lv - (long)rv);
                case TOK_STAR:    return is_float ? val_float(lv * rv) : val_int((long)lv * (long)rv);
                case TOK_SLASH:
                    if (rv == 0) nyx_error(node->line, "Division by zero");
                    return is_float ? val_float(lv / rv) : val_int((long)lv / (long)rv);
                case TOK_PERCENT:
                    if (rv == 0) nyx_error(node->line, "Modulo by zero");
                    return is_float ? val_float(fmod(lv, rv)) : val_int((long)lv % (long)rv);
                case TOK_CARET:   return val_float(pow(lv, rv));
                case TOK_EQ:      return val_bool(values_equal(l, r));
                case TOK_NEQ:     return val_bool(!values_equal(l, r));
                case TOK_LT:      return val_bool(lv < rv);
                case TOK_GT:      return val_bool(lv > rv);
                case TOK_LTE:     return val_bool(lv <= rv);
                case TOK_GTE:     return val_bool(lv >= rv);
                default:
                    nyx_error(node->line, "Unknown operator");
            }
            return val_none();
        }

        case NODE_UNARY: {
            Value v = exec_expr(interp, node->as.unary.operand, env);
            if (node->as.unary.op == TOK_MINUS) {
                if (v.type == VAL_INT) return val_int(-v.as.int_val);
                if (v.type == VAL_FLOAT) return val_float(-v.as.float_val);
                nyx_error(node->line, "Cannot negate non-numeric value");
            }
            if (node->as.unary.op == TOK_NOT)
                return val_bool(!is_truthy(v));
            return val_none();
        }

        case NODE_FN_CALL: {
            Value fn;
            if (!env_get(env, node->as.fn_call.name, &fn))
                nyx_error(node->line, "Undefined function '%s'", node->as.fn_call.name);

            int argc = node->as.fn_call.args.count;
            Value *args = argc > 0 ? malloc(sizeof(Value) * argc) : NULL;
            for (int i = 0; i < argc; i++)
                args[i] = exec_expr(interp, node->as.fn_call.args.items[i], env);

            Value result;

            if (fn.type == VAL_NATIVE) {
                result = fn.as.native.fn(args, argc);
            } else if (fn.type == VAL_FUNCTION) {
                if (argc != fn.as.func.param_count)
                    nyx_error(node->line, "%s() expected %d args, got %d",
                              node->as.fn_call.name, fn.as.func.param_count, argc);

                Environment *call_env = env_create(fn.as.func.closure);
                for (int i = 0; i < argc; i++)
                    env_set(call_env, fn.as.func.params[i], args[i]);

                result = exec_block(interp, fn.as.func.body, call_env);
                /* Don't free call_env here - closure might reference it */
            } else {
                nyx_error(node->line, "'%s' is not callable", node->as.fn_call.name);
                result = val_none();
            }

            if (args) { for (int i = 0; i < argc; i++) val_free(&args[i]); free(args); }
            return result;
        }

        default:
            nyx_error(node->line, "Invalid expression node type %d", node->type);
    }
    return val_none();
}

static Value exec_block(Interpreter *interp, AstNode *block, Environment *env) {
    Value result = val_none();
    for (int i = 0; i < block->as.block.stmts.count; i++) {
        AstNode *stmt = block->as.block.stmts.items[i];
        if (!stmt) continue;

        if (stmt->type == NODE_LET) {
            Value v = exec_expr(interp, stmt->as.let.value, env);
            env_set(env, stmt->as.let.name, v);
            continue;
        }
        if (stmt->type == NODE_ASSIGN) {
            Value v = exec_expr(interp, stmt->as.assign.value, env);
            if (!env_set_existing(env, stmt->as.assign.name, v)) {
                /* Also try to set in the scope it exists */
                env_set(env, stmt->as.assign.name, v);
            }
            continue;
        }
        if (stmt->type == NODE_IF) {
            if (is_truthy(exec_expr(interp, stmt->as.if_stmt.condition, env))) {
                result = exec_block(interp, stmt->as.if_stmt.then_branch, env);
            } else {
                int matched = 0;
                for (int j = 0; j < stmt->as.if_stmt.elif_count; j++) {
                    if (is_truthy(exec_expr(interp, stmt->as.if_stmt.elif_conds[j], env))) {
                        result = exec_block(interp, stmt->as.if_stmt.elif_bodies[j], env);
                        matched = 1;
                        break;
                    }
                }
                if (!matched && stmt->as.if_stmt.else_branch)
                    result = exec_block(interp, stmt->as.if_stmt.else_branch, env);
            }
            continue;
        }
        if (stmt->type == NODE_WHILE) {
            while (is_truthy(exec_expr(interp, stmt->as.while_stmt.condition, env)))
                result = exec_block(interp, stmt->as.while_stmt.body, env);
            continue;
        }
        if (stmt->type == NODE_FOR) {
            Value iterable = exec_expr(interp, stmt->as.for_stmt.iterable, env);
            if (iterable.type == VAL_LIST) {
                for (int j = 0; j < iterable.as.list.count; j++) {
                    env_set(env, stmt->as.for_stmt.var_name,
                            val_copy(&iterable.as.list.items[j]));
                    result = exec_block(interp, stmt->as.for_stmt.body, env);
                }
            }
            continue;
        }
        if (stmt->type == NODE_FN_DEF) {
            Value fn = val_function(
                stmt->as.fn_def.params, stmt->as.fn_def.param_count,
                stmt->as.fn_def.body, env);
            env_set(env, stmt->as.fn_def.name, fn);
            continue;
        }
        if (stmt->type == NODE_RETURN) {
            if (stmt->as.return_val.value)
                return exec_expr(interp, stmt->as.return_val.value, env);
            return val_none();
        }
        if (stmt->type == NODE_PRINT) {
            for (int j = 0; j < stmt->as.print_stmt.args.count; j++) {
                if (j > 0) printf(" ");
                Value v = exec_expr(interp, stmt->as.print_stmt.args.items[j], env);
                val_print(&v);
            }
            printf("\n");
            continue;
        }

        /* Expression statement */
        result = exec_expr(interp, stmt, env);
    }
    return result;
}

void interp_init(Interpreter *interp) {
    interp->globals = env_create(NULL);
    env_set(interp->globals, "print",  val_native(builtin_print, "print"));
    env_set(interp->globals, "input",  val_native(builtin_input, "input"));
    env_set(interp->globals, "len",    val_native(builtin_len, "len"));
    env_set(interp->globals, "type",   val_native(builtin_type, "type"));
    env_set(interp->globals, "int",    val_native(builtin_to_int, "int"));
    env_set(interp->globals, "str",    val_native(builtin_to_string, "str"));
}

Value interp_run_source(Interpreter *interp, const char *source) {
    /* Tokenize */
    Lexer lexer;
    lexer_init(&lexer, source);

    int capacity = 256;
    int count = 0;
    Token *tokens = malloc(sizeof(Token) * capacity);

    for (;;) {
        Token t = lexer_next(&lexer);
        if (count >= capacity) {
            capacity *= 2;
            tokens = realloc(tokens, sizeof(Token) * capacity);
        }
        tokens[count++] = t;
        if (t.type == TOK_EOF) break;
    }

    /* Parse */
    AstNode *ast = parser_parse(tokens, count);

    /* Execute */
    Value result = exec_block(interp, ast, interp->globals);

    /* Cleanup */
    free(tokens);
    /* TODO: free AST */

    return result;
}

void interp_free(Interpreter *interp) {
    env_free(interp->globals);
}
