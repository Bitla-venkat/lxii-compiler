#include "codegen.h"
#include <stdlib.h>
#include <string.h>

static FILE *output;
static char *strings[100];
static int num_strings = 0;
static int label_count = 0;

typedef struct {
    char *name;
    int offset;
} Symbol;

static Symbol symbols[100];
static int num_symbols = 0;

static int add_string(char *str) {
    for (int i = 0; i < num_strings; i++) {
        if (strcmp(strings[i], str) == 0) return i;
    }
    strings[num_strings] = strdup(str);
    return num_strings++;
}

static void preprocess_strings(ASTNode *node) {
    if (!node) return;
    if (node->type == AST_STRING_LITERAL) {
        node->int_val = add_string(node->name);
    }
    if (node->left) preprocess_strings(node->left);
    if (node->right) preprocess_strings(node->right);
    for (int i = 0; i < node->num_children; i++) {
        preprocess_strings(node->children[i]);
    }
}

static int get_offset(char *name) {
    for (int i = 0; i < num_symbols; i++) {
        if (strcmp(symbols[i].name, name) == 0) return symbols[i].offset;
    }
    num_symbols++;
    symbols[num_symbols - 1].name = strdup(name);
    symbols[num_symbols - 1].offset = -(num_symbols * 8);
    return symbols[num_symbols - 1].offset;
}

static char *arg_regs64[] = {"%rdi", "%rsi", "%rdx", "%rcx", "%r8", "%r9"};

// Generate expression code. The result is left in %rax.
static void gen_expr(ASTNode *node) {
    if (node->type == AST_INT_LITERAL) {
        fprintf(output, "\tmovq $%d, %%rax\n", node->int_val);
    } else if (node->type == AST_STRING_LITERAL) {
        fprintf(output, "\tleaq .LC%d(%%rip), %%rax\n", node->int_val);
    } else if (node->type == AST_IDENTIFIER) {
        int off = get_offset(node->name);
        fprintf(output, "\tmovq %d(%%rbp), %%rax\n", off);
    } else if (node->type == AST_ADDRESS_OF) {
        // assume child is identifier
        int off = get_offset(node->left->name);
        fprintf(output, "\tleaq %d(%%rbp), %%rax\n", off);
    } else if (node->type == AST_VAR_DECL) {
        int off = get_offset(node->name);
        if (node->right) {
            gen_expr(node->right);
            fprintf(output, "\tmovq %%rax, %d(%%rbp)\n", off);
        } else {
            fprintf(output, "\tmovq $0, %d(%%rbp)\n", off);
        }
    } else if (node->type == AST_ASSIGN) {
        gen_expr(node->right); // puts res in rax
        int off = get_offset(node->left->name);
        fprintf(output, "\tmovq %%rax, %d(%%rbp)\n", off);
    } else if (node->type == AST_FUNC_CALL) {
        // Evaluate arguments in reverse order, or just save them
        for (int i = 0; i < node->num_children; i++) {
            gen_expr(node->children[i]);
            fprintf(output, "\tpushq %%rax\n");
        }
        // pop into appropriate registers
        for (int i = node->num_children - 1; i >= 0; i--) {
            fprintf(output, "\tpopq %s\n", arg_regs64[i]);
        }
        fprintf(output, "\tmovq $0, %%rax\n"); // for variadic functions like printf
        fprintf(output, "\tcall %s\n", node->name);
    } else if (node->type == AST_BINOP) {
        gen_expr(node->left);
        fprintf(output, "\tpushq %%rax\n");
        gen_expr(node->right);
        fprintf(output, "\tmovq %%rax, %%rcx\n");
        fprintf(output, "\tpopq %%rax\n"); // rax = left, rcx = right
        if (node->op == TOK_PLUS) {
            fprintf(output, "\taddq %%rcx, %%rax\n");
        } else if (node->op == TOK_MINUS) {
            fprintf(output, "\tsubq %%rcx, %%rax\n");
        } else if (node->op == TOK_STAR) {
            fprintf(output, "\timulq %%rcx, %%rax\n");
        } else if (node->op == TOK_SLASH) {
            fprintf(output, "\tcqo\n");
            fprintf(output, "\tidivq %%rcx\n");
        }
    } else if (node->type == AST_LT) {
        gen_expr(node->left);
        fprintf(output, "\tpushq %%rax\n");
        gen_expr(node->right);
        fprintf(output, "\tmovq %%rax, %%rcx\n");
        fprintf(output, "\tpopq %%rax\n");
        fprintf(output, "\tcmpq %%rcx, %%rax\n");
        fprintf(output, "\tsetl %%al\n");
        fprintf(output, "\tmovzbq %%al, %%rax\n");
    } else if (node->type == AST_POST_INC) {
        int off = get_offset(node->name);
        fprintf(output, "\tmovq %d(%%rbp), %%rax\n", off);
        fprintf(output, "\tmovq %%rax, %%rcx\n");
        fprintf(output, "\taddq $1, %%rcx\n");
        fprintf(output, "\tmovq %%rcx, %d(%%rbp)\n", off);
    }
}

static void gen_statement(ASTNode *node) {
    if (node->type == AST_RETURN) {
        gen_expr(node->left);
        // Epilogue generated handled by program end or return jumping
        fprintf(output, "\tmovq %%rbp, %%rsp\n");
        fprintf(output, "\tpopq %%rbp\n");
        fprintf(output, "\tret\n");
    } else if (node->type == AST_FOR) {
        int l_start = label_count++;
        int l_end = label_count++;
        
        ASTNode *init = node->children[0];
        ASTNode *cond = node->children[1];
        ASTNode *inc = node->children[2];
        
        if (init) gen_statement(init);
        fprintf(output, ".L%d:\n", l_start);
        if (cond) {
            gen_expr(cond);
            fprintf(output, "\tcmpq $0, %%rax\n");
            fprintf(output, "\tje .L%d\n", l_end);
        }
        
        for (int i = 3; i < node->num_children; i++) {
            gen_statement(node->children[i]);
        }
        
        if (inc) gen_expr(inc);
        fprintf(output, "\tjmp .L%d\n", l_start);
        fprintf(output, ".L%d:\n", l_end);
    } else if (node->type == AST_WHILE) {
        int l_start = label_count++;
        int l_end = label_count++;
        
        ASTNode *cond = node->children[0];
        
        fprintf(output, ".L%d:\n", l_start);
        if (cond) {
            gen_expr(cond);
            fprintf(output, "\tcmpq $0, %%rax\n");
            fprintf(output, "\tje .L%d\n", l_end);
        }
        
        for (int i = 1; i < node->num_children; i++) {
            gen_statement(node->children[i]);
        }
        
        fprintf(output, "\tjmp .L%d\n", l_start);
        fprintf(output, ".L%d:\n", l_end);
    } else {
        gen_expr(node);
    }
}

static void gen_function(ASTNode *node) {
    // We only have main, but let's be general
    fprintf(output, "\t.globl %s\n", node->name);
    fprintf(output, "\t.type %s, @function\n", node->name);
    fprintf(output, "%s:\n", node->name);
    
    // Prologue
    fprintf(output, "\tpushq %%rbp\n");
    fprintf(output, "\tmovq %%rsp, %%rbp\n");
    
    // Reserve stack space for 100 symbols (max 800 bytes)
    fprintf(output, "\tsubq $800, %%rsp\n");
    
    for (int i = 0; i < node->num_children; i++) {
        gen_statement(node->children[i]);
    }
    
    // Epilogue just in case no return statement is given
    fprintf(output, "\tmovq $0, %%rax\n");
    fprintf(output, "\tmovq %%rbp, %%rsp\n");
    fprintf(output, "\tpopq %%rbp\n");
    fprintf(output, "\tret\n");
}

void codegen(ASTNode *prog, FILE *out) {
    output = out;
    preprocess_strings(prog);
    
    // write rodata
    if (num_strings > 0) {
        fprintf(output, "\t.section .rodata\n");
        for (int i = 0; i < num_strings; i++) {
            fprintf(output, ".LC%d:\n", i);
            fprintf(output, "\t.string \"%s\"\n", strings[i]);
        }
    }
    
    fprintf(output, "\t.text\n");
    for (int i = 0; i < prog->num_children; i++) {
        gen_function(prog->children[i]);
    }
}
