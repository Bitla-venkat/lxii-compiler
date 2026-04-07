#include "lexer.h"
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>

static char *src;
static int pos;

void lexer_init(char *input) {
    src = input;
    pos = 0;
}

static char peek() {
    return src[pos];
}

static char advance() {
    return src[pos++];
}

static void skip_whitespace() {
    while (isspace(peek())) {
        advance();
    }
}

static Token create_token(TokenType type, char *value) {
    Token t;
    t.type = type;
    t.value = value ? strdup(value) : NULL;
    return t;
}

Token lexer_next_token() {
    skip_whitespace();
    char c = peek();
    
    if (c == '\0') return create_token(TOK_EOF, NULL);

    if (isalpha(c) || c == '_') {
        int start = pos;
        while (isalnum(peek()) || peek() == '_') advance();
        int len = pos - start;
        char *str = malloc(len + 1);
        strncpy(str, src + start, len);
        str[len] = '\0';
        
        if (strcmp(str, "int") == 0) {
            free(str);
            return create_token(TOK_INT, NULL);
        }
        if (strcmp(str, "return") == 0) {
            free(str);
            return create_token(TOK_RETURN, NULL);
        }
        if (strcmp(str, "for") == 0) {
            free(str);
            return create_token(TOK_FOR, NULL);
        }
        if (strcmp(str, "while") == 0) {
            free(str);
            return create_token(TOK_WHILE, NULL);
        }
        
        return create_token(TOK_IDENTIFIER, str);
    }
    
    if (isdigit(c)) {
        int start = pos;
        while (isdigit(peek())) advance();
        int len = pos - start;
        char *str = malloc(len + 1);
        strncpy(str, src + start, len);
        str[len] = '\0';
        return create_token(TOK_INTEGER_LITERAL, str);
    }
    
    if (c == '"') {
        advance(); // skip quote
        int start = pos;
        while (peek() != '"' && peek() != '\0') {
            advance();
        }
        int len = pos - start;
        char *str = malloc(len + 1);
        strncpy(str, src + start, len);
        str[len] = '\0';
        if (peek() == '"') advance(); // skip closing quote
        return create_token(TOK_STRING_LITERAL, str);
    }

    advance();
    switch (c) {
        case '=': return create_token(TOK_ASSIGN, NULL);
        case '+': 
            if (peek() == '+') { advance(); return create_token(TOK_INC, NULL); }
            return create_token(TOK_PLUS, NULL);
        case '-': return create_token(TOK_MINUS, NULL);
        case '<': return create_token(TOK_LT, NULL);
        case '*': return create_token(TOK_STAR, NULL);
        case '/': return create_token(TOK_SLASH, NULL);
        case '&': return create_token(TOK_AMPERSAND, NULL);
        case ',': return create_token(TOK_COMMA, NULL);
        case ';': return create_token(TOK_SEMICOLON, NULL);
        case '{': return create_token(TOK_LBRACE, NULL);
        case '}': return create_token(TOK_RBRACE, NULL);
        case '(': return create_token(TOK_LPAREN, NULL);
        case ')': return create_token(TOK_RPAREN, NULL);
    }

    return create_token(TOK_ERROR, NULL);
}
