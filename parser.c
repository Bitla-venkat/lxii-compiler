#include "parser.h"
#include "lexer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Token current_token;

static void advance_token() {
    current_token = lexer_next_token();
}

static void expect(TokenType type) {
    if (current_token.type == type) {
        advance_token();
    } else {
        fprintf(stderr, "Unexpected token %d, expected %d\n", current_token.type, type);
        exit(1);
    }
}

ASTNode *create_node(ASTNodeType type) {
    ASTNode *n = calloc(1, sizeof(ASTNode));
    n->type = type;
    return n;
}

void add_child(ASTNode *parent, ASTNode *child) {
    if (parent->num_children == parent->capacity) {
        parent->capacity = parent->capacity == 0 ? 4 : parent->capacity * 2;
        parent->children = realloc(parent->children, parent->capacity * sizeof(ASTNode *));
    }
    parent->children[parent->num_children++] = child;
}

// Forward declarations
static ASTNode *parse_statement();
static ASTNode *parse_expression();

static ASTNode *parse_primary() {
    ASTNode *node = NULL;
    if (current_token.type == TOK_INTEGER_LITERAL) {
        node = create_node(AST_INT_LITERAL);
        node->int_val = atoi(current_token.value);
        advance_token();
    } else if (current_token.type == TOK_STRING_LITERAL) {
        node = create_node(AST_STRING_LITERAL);
        node->name = strdup(current_token.value);
        advance_token();
    } else if (current_token.type == TOK_IDENTIFIER) {
        char *name = strdup(current_token.value);
        advance_token();
        if (current_token.type == TOK_LPAREN) {
            // Function call
            advance_token();
            node = create_node(AST_FUNC_CALL);
            node->name = name;
            while (current_token.type != TOK_RPAREN) {
                add_child(node, parse_expression());
                if (current_token.type == TOK_COMMA) {
                    advance_token();
                }
            }
            expect(TOK_RPAREN);
        } else if (current_token.type == TOK_INC) {
            advance_token();
            node = create_node(AST_POST_INC);
            node->name = name;
        } else {
            // Variable reference
            node = create_node(AST_IDENTIFIER);
            node->name = name;
        }
    } else if (current_token.type == TOK_AMPERSAND) { // Address of
        advance_token();
        node = create_node(AST_ADDRESS_OF);
        node->left = parse_primary(); // assume primary directly follows &
    } else if (current_token.type == TOK_LPAREN) {
        advance_token();
        node = parse_expression();
        expect(TOK_RPAREN);
    }
    return node;
}

static ASTNode *parse_term() {
    ASTNode *node = parse_primary();
    while (current_token.type == TOK_STAR || current_token.type == TOK_SLASH) {
        TokenType op = current_token.type;
        advance_token();
        ASTNode *right = parse_primary();
        ASTNode *new_node = create_node(AST_BINOP);
        new_node->op = op;
        new_node->left = node;
        new_node->right = right;
        node = new_node;
    }
    return node;
}

static ASTNode *parse_additive() {
    ASTNode *node = parse_term();
    while (current_token.type == TOK_PLUS || current_token.type == TOK_MINUS) {
        TokenType op = current_token.type;
        advance_token();
        ASTNode *right = parse_term();
        ASTNode *new_node = create_node(AST_BINOP);
        new_node->op = op;
        new_node->left = node;
        new_node->right = right;
        node = new_node;
    }
    return node;
}

static ASTNode *parse_relational() {
    ASTNode *node = parse_additive();
    while (current_token.type == TOK_LT) {
        advance_token();
        ASTNode *right = parse_additive();
        ASTNode *new_node = create_node(AST_LT);
        new_node->left = node;
        new_node->right = right;
        node = new_node;
    }
    return node;
}

static ASTNode *parse_expression() {
    // Basic assignment handling (x = 5 + 3)
    // Note: To be fully correct, we need to handle full assignment precedence.
    // For this perfect subset, we peek ahead roughly.
    // Because LL(1) requires care, let's parse LHS and check if '=' follows.
    ASTNode *node = parse_relational();
    if (current_token.type == TOK_ASSIGN) {
        advance_token();
        ASTNode *rhs = parse_expression();
        ASTNode *assign = create_node(AST_ASSIGN);
        assign->left = node;
        assign->right = rhs;
        return assign;
    }
    return node;
}

static ASTNode *parse_statement() {
    ASTNode *node = NULL;
    if (current_token.type == TOK_INT) { // Variable declaration
        advance_token();
        char *name = strdup(current_token.value);
        expect(TOK_IDENTIFIER);
        node = create_node(AST_VAR_DECL);
        node->name = name;
        if (current_token.type == TOK_ASSIGN) {
            advance_token();
            node->right = parse_expression();
        }
        expect(TOK_SEMICOLON);
    } else if (current_token.type == TOK_RETURN) {
        advance_token();
        node = create_node(AST_RETURN);
        node->left = parse_expression();
        expect(TOK_SEMICOLON);
    } else if (current_token.type == TOK_FOR) {
        advance_token();
        expect(TOK_LPAREN);
        
        ASTNode *init = NULL;
        if (current_token.type != TOK_SEMICOLON) {
            init = parse_statement(); // Consumes semicolon
        } else {
            expect(TOK_SEMICOLON);
        }
        
        ASTNode *cond = NULL;
        if (current_token.type != TOK_SEMICOLON) {
            cond = parse_expression();
        }
        expect(TOK_SEMICOLON);
        
        ASTNode *inc = NULL;
        if (current_token.type != TOK_RPAREN) {
            inc = parse_expression();
        }
        expect(TOK_RPAREN);
        
        expect(TOK_LBRACE);
        node = create_node(AST_FOR);
        add_child(node, init);
        add_child(node, cond);
        add_child(node, inc);
        
        while (current_token.type != TOK_RBRACE && current_token.type != TOK_EOF) {
            add_child(node, parse_statement());
        }
        expect(TOK_RBRACE);
    } else if (current_token.type == TOK_WHILE) {
        advance_token();
        expect(TOK_LPAREN);
        
        ASTNode *cond = parse_expression();
        expect(TOK_RPAREN);
        
        expect(TOK_LBRACE);
        node = create_node(AST_WHILE);
        add_child(node, cond);
        
        while (current_token.type != TOK_RBRACE && current_token.type != TOK_EOF) {
            add_child(node, parse_statement());
        }
        expect(TOK_RBRACE);
    } else {
        node = parse_expression();
        expect(TOK_SEMICOLON);
    }
    return node;
}

static ASTNode *parse_function() {
    expect(TOK_INT);
    char *name = strdup(current_token.value);
    expect(TOK_IDENTIFIER);
    expect(TOK_LPAREN);
    expect(TOK_RPAREN); // main() subset
    expect(TOK_LBRACE);
    
    ASTNode *func = create_node(AST_FUNCTION);
    func->name = name;
    
    while (current_token.type != TOK_RBRACE && current_token.type != TOK_EOF) {
        add_child(func, parse_statement());
    }
    expect(TOK_RBRACE);
    
    return func;
}

ASTNode *parse(char *input) {
    lexer_init(input);
    advance_token();
    
    ASTNode *prog = create_node(AST_PROGRAM);
    while (current_token.type != TOK_EOF) {
        add_child(prog, parse_function());
    }
    return prog;
}
