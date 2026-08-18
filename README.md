# Nyxium

A simple, extensible interpreted programming language written in C.

## Building

```bash
# Windows (MinGW/MSYS2)
gcc -Wall -Wextra -std=c99 -O2 -o nyxium.exe nyxium/main.c nyxium/lexer.c nyxium/parser.c nyxium/interpreter.c -lm

# Linux / macOS
gcc -Wall -Wextra -std=c99 -O2 -o nyxium nyxium/main.c nyxium/lexer.c nyxium/parser.c nyxium/interpreter.c -lm
```

## Running

```bash
# Run a file
./nyxium examples/hello.nyx

# Interactive REPL
./nyxium
```

## Syntax

### Variables
```nyx
let name = "Nyxium"
let count = 42
let pi = 3.14
let flag = true
```

### Print
```nyx
print("Hello, World!")
print("Value:", 42)
```

### Math
```nyx
let a = 10 + 5       # 15
let b = 10 * 3       # 30
let c = 2 ^ 8        # 256
let d = 17 % 5       # 2
```

### Strings
```nyx
let greeting = "Hello"
let name = "World"
print(greeting + " " + name)   # Hello World
print(len(greeting))           # 5
```

### Lists
```nyx
let nums = [1, 2, 3, 4, 5]
print(nums[0])        # 1
print(len(nums))      # 5
```

### Conditionals
```nyx
let x = 10
if x > 5 {
    print("big")
} elif x > 2 {
    print("medium")
} else {
    print("small")
}
```

### While Loops
```nyx
let i = 0
while i < 5 {
    print(i)
    i = i + 1
}
```

### For Loops
```nyx
let nums = [10, 20, 30]
for n in nums {
    print(n)
}
```

### Functions
```nyx
fn add(a, b) {
    return a + b
}

print(add(3, 4))     # 7
```

### Built-in Functions
| Function | Description |
|----------|-------------|
| `print(...)` | Print values to stdout |
| `input(prompt)` | Read a line from stdin |
| `len(x)` | Length of string or list |
| `type(x)` | Type name as string |
| `int(x)` | Convert to integer |
| `str(x)` | Convert to string |

### Comments
```nyx
# This is a comment
```

## Extending Nyxium

To add new features, edit the files in `nyxium/`:

| File | Purpose |
|------|---------|
| `nyxium.h` | All type definitions and function declarations |
| `lexer.c` | Tokenizer - add new tokens and keywords here |
| `parser.c` | Parser - add new statement/expression parsing here |
| `interpreter.c` | Runtime - add new AST execution and built-in functions here |
| `main.c` | Entry point (REPL and file runner) |

### Adding a new built-in function

1. Add a `static Value builtin_xxx(Value *args, int argc)` function in `interpreter.c`
2. Register it in `interp_init()` with `env_set(interp->globals, "xxx", val_native(builtin_xxx, "xxx"));`

### Adding a new keyword

1. Add the token type in `nyxium.h` under `TokenType`
2. Add the string and type to `KEYWORDS`/`KEYWORD_TYPES` in `lexer.c`
3. Add parsing logic in `parser.c`
4. Add execution logic in `interpreter.c`

## License

Public domain - do whatever you want.
