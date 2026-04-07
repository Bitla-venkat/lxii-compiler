# lxii Compiler

**lxii** is a custom, lightweight C-to-Assembly compiler written entirely in C. It parses a subset of the C programming language and translates it into x86-64 assembly instructions (System V AMD64 ABI), which can then be compiled natively by `gcc` into executable programs.

## Windows Setup Guide

The `lxii` compiler natively generates assembly following the **System V AMD64 Assembly Calling Convention** (which is standard on Linux and macOS). 
**Is it compatible with Windows?** 
Natively, **No**. Windows uses the Microsoft x64 calling convention which expects function arguments in different registers (`rcx`, `rdx`, `r8`, `r9`) instead of (`rdi`, `rsi`, `rdx`, `rcx`, `r8`, `r9`). However, you **can** compile and run the generated assembly on Windows using **WSL (Windows Subsystem for Linux)**, **Cygwin**, or **MinGW**, since those emulators conform to the System V environment.

###  Setup using WSL
1. Open PowerShell or Command Prompt as Administrator.
2. Run the following command to install WSL and the default Ubuntu distribution:
   ```bash
   wsl --install
   ```
3. Restart your computer if prompted, and launch Ubuntu from the Start menu.
4. Install the required build tools by running:
   ```bash
   sudo apt update
   sudo apt install build-essential make
   ```
5. Clone the repository and run `make` to build the compiler within the WSL environment.



---

## Supported Language Features (Subset of C)

Because `lxii` is designed to be lightweight, it restricts the user to a specific subset of C, making it excellent for understanding compiler principles without getting bogged down by C's full complexity. 

Here are the language capabilities firmly supported:
*   **Datatype:** Exclusively supports the 64-bit signed `int` data type.
*   **Variables:** Supports standard variable declarations and declaration-with-initializations (e.g. `int i = 0;`).
*   **Math & Pointers:** Supports addition (`+`), subtraction (`-`), multiplication (`*`), and division (`/`). It also includes the address-of operator (`&`), which is heavily used alongside `scanf`.
*   **Relational & Increment:** Fully supports the less-than operator (`<`) and the post-increment operator (`++`) to smoothly fuel iterations. 
*   **Loops / Control Flow:**
    *   **While Loops:** Supports standard execution `while (condition) { ... }`.
    *   **For Loops:** Fully supports initialization, relation-checks, and incrementation expressions inline (e.g., `for(int i = 0; i < x; i++) { ... }`).
    *   **Return:** Standard `return <expr>;` statements to securely jump back to the calling process or OS.
*   **Function Calls:** You can trigger external native functions dynamically (like standard libc functions `printf` and `scanf`). It handles the argument structures automatically.
*   **Structure:** It expects programs to be written as basic C functions containing statements (e.g., `int main() { ... }`).

---

## Code Breakdown: Every File Explained

Our compiler is divided into four main stages, reflecting a standard compiler design: Lexer, Parser, AST (Abstract Syntax Tree), and Code Generation. Below is a detailed explanation of the inner workings line by line.

### 1. `ast.h` (Abstract Syntax Tree Definitions)
This file defines the structural elements our compiler can understand.
*   **Lines 4-24 (`TokenType`)**: 
    Defines the vocabulary of our language. Every symbol we parse (like `for`, `while`, `int`, `<`, `++`, `+`, `{`, etc.) gets a unique enumerated ID.
*   **Lines 26-29 (`Token` struct)**: 
    Groups a recognized string of characters (e.g., "return" or "25") with its identified `TokenType`. 
*   **Lines 31-48 (`ASTNodeType`)**: 
    Defines the types of operations structurally. For example, an `AST_BINOP` represents a binary operation like `a + b`, `AST_FOR` represents a loop, and `AST_VAR_DECL` represents introducing a new variable.
*   **Lines 50-61 (`ASTNode` struct)**:
    The core data structure. Programs are represented as trees of these nodes. 
    *   `name`, `int_val`: Raw values held by the node.
    *   `left`, `right`: Pointers to handle left and right elements (e.g. `left + right`).
    *   `children`: Array of pointers to allow infinite sub-nodes (useful for blocks containing unlimited lines of code, like a function body).

### 2. `lexer.c` (The Tokenizer)
The lexer's job is to read raw text bytes and group them into logical `Token` objects.
*   **Lines 10-13 (`lexer_init`)**: 
    Starts the lexer at position 0 of the string input.
*   **Lines 15-27**: 
    Helper functions: `peek()` looks at the current character safely. `advance()` moves the cursor forward by 1 character. `skip_whitespace()` acts as a vacuum to ignore spaces, tabs, and newlines.
*   **Lines 36-110 (`lexer_next_token()`)**:
    The main lexer loop!
    *   *Letters/Words (`isalpha`)*: If the parser sees letters, it continues reading until a word is formed. If the word is `"int"`, `"for"`, or `"while"`, it returns the dedicated keyword token. Otherwise, it assumes it's an Identifier (variable or function name).
    *   *Numbers (`isdigit`)*: It loops until it hits a non-number and returns a `TOK_INTEGER_LITERAL`.
    *   *Strings (`"`)*: It reads characters enclosed in quotes and stores them as `TOK_STRING_LITERAL`.
    *   *Symbols*: A standard `switch (c)` statement converts individual characters (`+`, `-`, `=`, `<`, `*`) into tokens. Specially handles the double `+` by 'peeking' explicitly for a second `+` to form a `TOK_INC` (increment operator).

### 3. `parser.c` (The Grammar Engine)
The parser arranges a flat stream of `Token` representations into an interconnected tree (`ASTNode`). It enforces grammar rules dynamically (e.g., making sure parentheses are balanced).
*   **Lines 22-34**: 
    `create_node()` dynamically allocates memory for a new tree node. `add_child()` attaches statements to a block, expanding the array capacities dynamically using `realloc()`.
*   **Lines 40-80 (`parse_primary()`)**: 
    Parses the most basic elements: numbers, strings, and variable names. If a variable name is followed by a `(`, it knows it's an `AST_FUNC_CALL` and iteratively evaluates arguments until it hits `)`. If an identifier is followed by `++`, it builds an `AST_POST_INC` node.
*   **Lines 82-114 (`parse_term()`, `parse_additive()`, `parse_relational()`, `parse_expression()`)**:
    Enforces the **Order of Operations (Precedence)**! 
    *   Expressions first build relationships (`<`).
    *   Relationships build sums/subtractions.
    *   Sums/subtractions build multiplications/divisions.
    This structure ensures `a + b * c` executes as `a + (b * c)`.
*   **Lines 132-211 (`parse_statement()`)**:
    The decision engine for single lines of code.
    *   If it sees `int`, it expects an identifier. If it hits an `=`, it attaches the right-side assignment immediately creating a variable with initialization.
    *   If it sees `return`, it evaluates the right side expression completely via `parse_expression()` and expects a `;`.
    *   If it sees `for`, it expects `(` -> consumes `init`, `cond`, `inc` statements -> expects `{` -> begins adding children sequentially until hitting `}`.
    *   If it sees `while`, it evaluates a condition inside `()` and repeats code inside `{}`.

### 4. `codegen.c` (The X86-64 Assembly Translator)
This file recursively traverses our Abstract Tree map, and emits system assembly instructions corresponding to what it sees.
*   **Lines 17-35 (`add_string()`, `preprocess_strings()`)**: 
    Hard-coded strings (e.g., inside `printf`) must exist in read-only memory. The code recurses through all nodes specifically looking for `AST_STRING_LITERAL` to stash them in `.LCx` assembly labels.
*   **Lines 37-45 (`get_offset()`)**: 
    Every declared variable (`int a`) consumes exactly 8 bytes of stack space memory. It loops through a symbol table tracking relative stack offsets like `-8(%rbp)`, `-16(%rbp)`, answering where in RAM the values live.
*   **Lines 49-106 (`gen_expr()`)**:
    Generates assembly for math and lookups! Results are *always* returned neatly into the `%rax` CPU register.
    *   Constants fetch directly: `movq $5, %rax`.
    *   Variables look up the stack: `movq -8(%rbp), %rax`.
    *   Math (`+`, `-`, `*`, `/`) pushes the left side onto the stack, calculates the right side into `%rcx`, pops the left side, and sums them `addq %rcx, %rax`!
    *   Relations (`<`) execute the `cmpq` instruction and securely move byte-sized boolean flags `setl` up into the full 64-bit `%rax`.
*   **Lines 108-158 (`gen_statement()`)**:
    *   `AST_RETURN` emits clean function exit stacks (`movq %rbp, %rsp` / `popq %rbp` / `ret`).
    *   `AST_FOR` / `AST_WHILE`: Fetches two unique numeric labels (e.g., `.L0` and `.L1`). It emits `.L0:`, evaluates the relational condition, and issues a Jump-If-Equal zero (`je .L1`) to skip the loop entirely if false. Otherwise, it generates the code bodies and finishes with an unconditional Jump (`jmp .L0`) to repeat the loop!
*   **Lines 160-188 (`codegen()` and `gen_function()`)**:
    *   Prints standard prologue sequences (`.text`, `.globl`).
    *   Allocates a raw safe `800` bytes of blank stack memory for use via `subq $800, %rsp`.
    *   Calls `.section .rodata` linking string variables securely outside the runtime execution scope!
