#ifndef AST_H
#define AST_H

typedef enum {
    TOK_INT,       // "int"
    TOK_RETURN,    // "return"
    TOK_FOR,       // "for"
    TOK_WHILE,     // "while"
    TOK_IDENTIFIER,
    TOK_INTEGER_LITERAL,
    TOK_STRING_LITERAL,
    TOK_ASSIGN,    // "="
    TOK_PLUS,      // "+"
    TOK_MINUS,     // "-"
    TOK_STAR,      // "*"
    TOK_SLASH,     // "/"
    TOK_LT,        // "<"
    TOK_INC,       // "++"
    TOK_AMPERSAND, // "&"
    TOK_COMMA,     // ","
    TOK_SEMICOLON, // ";"
    TOK_LBRACE,    // "{"
    TOK_RBRACE,    // "}"
    TOK_LPAREN,    // "("
    TOK_RPAREN,    // ")"
    TOK_EOF,
    TOK_ERROR
} TokenType;

typedef struct {
    TokenType type;
    char *value;
} Token;

typedef enum {
    AST_PROGRAM,
    AST_FUNCTION,
    AST_VAR_DECL,
    AST_ASSIGN,
    AST_BINOP,
    AST_INT_LITERAL,
    AST_STRING_LITERAL,
    AST_IDENTIFIER,
    AST_FUNC_CALL,
    AST_ADDRESS_OF,
    AST_RETURN,
    AST_FOR,
    AST_LT,
    AST_POST_INC,
    AST_WHILE
} ASTNodeType;

typedef struct ASTNode {
    ASTNodeType type;
    char *name;             // For function, identifier, var_decl, string literals
    int int_val;            // For int literals
    struct ASTNode *left;   // For binop, assign (LHS)
    struct ASTNode *right;  // For binop, assign (RHS)
    TokenType op;           // For binop (+, -, *, /)
    
    struct ASTNode **children; // arguments or statements
    int num_children;
    int capacity;
} ASTNode;

ASTNode *create_node(ASTNodeType type);
void add_child(ASTNode *parent, ASTNode *child);

#endif
