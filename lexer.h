#ifndef LEXER_H
#define LEXER_H

#include "ast.h"

void lexer_init(char *input);
Token lexer_next_token();

#endif
