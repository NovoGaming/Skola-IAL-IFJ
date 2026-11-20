/*
 * Projekt: Překladač jazyka IFJ26 (IFJ/IAL 2026/2027)
 * Soubor:  AST.c
 * Autor:   Samuel Zubák (xzubaks00)
 */
#include "AST.h"
#include "lexer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * Alokuje a vynuluje nový uzel AST a nastaví jeho typ
 * Parametr type -> typ vytvářeného uzlu
 * Vrací ukazatel na nový uzel, nebo NULL při chybě alokace
 */
static ASTNode *ast_alloc_node(ASTNodeType type) {
  ASTNode *node = calloc(1, sizeof(ASTNode));
  if (node == NULL)
    return NULL;

  node->type = type;
  return node;
}

/*
- Vytvoří kopii řetězce
- Parametr *str -> řetězec ke zkopírování
- Vrací ukazatel na kopii, nebo NULL při chybě
 */
static char *ast_strdup(const char *str) {
    if (str == NULL) {
        return NULL;
    }
    int len = strlen(str) + 1;  //+1 za '\0'
    char *copy = malloc(sizeof(char) * len);

    if (copy == NULL) {
        return NULL;
    }
    memcpy(copy, str, len);

    return copy;
}

ASTNode *ast_new_int(int val){
    ASTNode *node;
    node = ast_alloc_node(AST_LIT_INT);
    if (node == NULL) return NULL;

    node->data.int_val = val;

    return node;
}

ASTNode *ast_new_double(double val){
    ASTNode *node;
    node = ast_alloc_node(AST_LIT_DOUBLE);
    if (node == NULL) return NULL;

    node->data.double_val = val;

    return node;
}

ASTNode *ast_new_unit(void){
    ASTNode *node;
    node = ast_alloc_node(AST_LIT_UNIT);
    if (node == NULL) return NULL;

    return node;
}

ASTNode *ast_new_identifier(const char *name){
    ASTNode *node;
    node = ast_alloc_node(AST_IDENTIFIER);
    if (node == NULL) return NULL;

    if (name != NULL) {
        node->data.identifier_name = ast_strdup(name);
        if (node->data.identifier_name == NULL) {
            free(node);
            return NULL;
        }
    }

    return node;
}

ASTNode *ast_new_string(const char *name){
    ASTNode *node;
    node = ast_alloc_node(AST_LIT_STRING);
    if (node == NULL) return NULL;

    if (name != NULL) {
        node->data.string_val = ast_strdup(name);
        if (node->data.string_val == NULL) {
            free(node);
            return NULL;
        }
    }

    return node;
}

ASTNode *ast_new_assign(const char *name, ASTNode *value){
    ASTNode *node;
    node = ast_alloc_node(AST_ASSIGN);
    if (node == NULL) return NULL;

    if (name != NULL) {
        node->data.assign.name = ast_strdup(name);
        if (node->data.assign.name == NULL) {
            free(node);
            return NULL;
        }
    }

    node->data.assign.value = value;
    return node;

}

ASTNode *ast_new_bin_op(TokenType op, ASTNode *left, ASTNode *right){
    ASTNode *node;
    node = ast_alloc_node(AST_BIN_OP);
    if (node == NULL) return NULL;

    node->data.bin_op.op = op;
    node->data.bin_op.left = left;
    node->data.bin_op.right = right;

    return node;
}

ASTNode *ast_new_un_op(TokenType op, ASTNode *right){
    ASTNode *node;
    node = ast_alloc_node(AST_UNARY_OP);
    if (node == NULL) return NULL;

    node->data.un_op.op = op;
    node->data.un_op.right = right;

    return node;
}

ASTNode *ast_new_func_call(const char *name, ASTNode *args){
    ASTNode *node;
    node = ast_alloc_node(AST_FUNC_CALL);
    if (node == NULL) return NULL;

    if (name != NULL) {
        node->data.func_call.name = ast_strdup(name);
        if (node->data.func_call.name == NULL) {
            free(node);
            return NULL;
        }
    }

    node->data.func_call.args = args;
    return node;
}

ASTNode *ast_new_func_def(const char *name, bool is_main, bool is_1_line, ASTNode *params, ASTDataType ret_type, ASTNode *body){
    ASTNode *node;
    node = ast_alloc_node(AST_FUNC_DEF);
    if (node == NULL) return NULL;

    if (name != NULL) {
        node->data.func_def.name = ast_strdup(name);
        if (node->data.func_def.name == NULL) {
            free(node);
            return NULL;
        }
    }

    node->data.func_def.is_main = is_main;
    node->data.func_def.is_1_line = is_1_line;
    node->data.func_def.params = params;
    node->data.func_def.func_return_type = ret_type;
    node->data.func_def.body = body;

    return node;
}

ASTNode *ast_new_if(ASTNode *cond, ASTNode *then_body, ASTNode *else_body){
    ASTNode *node;
    node = ast_alloc_node(AST_IF);
    if (node == NULL) return NULL;

    node->data.if_stmt.cond = cond;
    node->data.if_stmt.then_body = then_body;
    node->data.if_stmt.else_body = else_body;

    return node;
}

ASTNode *ast_new_param(const char *name, ASTDataType data_type){
    ASTNode *node;
    node = ast_alloc_node(AST_PARAM);
    if (node == NULL) return NULL;

    if (name != NULL) {
        node->data.param.name = ast_strdup(name);
        if (node->data.param.name == NULL) {
            free(node);
            return NULL;
        }
    }

    node->data.param.data_type = data_type;
    return node;
}

ASTNode *ast_new_program(ASTNode *function){
    ASTNode *node;
    node = ast_alloc_node(AST_PROGRAM);
    if (node == NULL) return NULL;

    node->data.program.function = function;
    return node;
}

ASTNode *ast_new_return(ASTNode *return_value){
    ASTNode *node;
    node = ast_alloc_node(AST_RETURN);
    if (node == NULL) return NULL;

    node->data.return_stmt.return_value = return_value;
    return node;
}

ASTNode *ast_new_var_decl(bool is_var, const char *name, ASTDataType data_type, ASTNode *init){
    ASTNode *node;
    node = ast_alloc_node(AST_VAR_DECL);
    if (node == NULL) return NULL;

    if (name != NULL) {
        node->data.declaration.name = ast_strdup(name);
        if (node->data.declaration.name == NULL) {
            free(node);
            return NULL;
        }
    }

    node->data.declaration.is_var = is_var;
    node->data.declaration.data_type = data_type;
    node->data.declaration.init = init;
    return node;
}

ASTNode *ast_new_while(ASTNode *cond, ASTNode *body){
    ASTNode *node;
    node = ast_alloc_node(AST_WHILE);
    if (node == NULL) return NULL;

    node->data.while_stmt.cond = cond;
    node->data.while_stmt.body = body;
    return node;
}

void ast_append(ASTNode **head, ASTNode *new_node){
    if (head == NULL || new_node == NULL) {
        return;

    }

    if (*head == NULL) {
        *head = new_node;
        return;

    }

    ASTNode *current = *head;
    while (current->next != NULL){
        current = current->next;
    }

    current->next = new_node;
}

ASTDataType ast_token_to_type(TokenType token_type){
    switch (token_type) {
        case TOKEN_KW_TYPE_INT:
            return DATA_TYPE_INT;

        case TOKEN_KW_TYPE_DOUBLE:
            return DATA_TYPE_DOUBLE;

        case TOKEN_KW_TYPE_STRING:
            return DATA_TYPE_STRING;

        case TOKEN_KW_TYPE_UNIT:
            return DATA_TYPE_UNIT;

        default:
            return DATA_TYPE_EMPTY;
    }

}

void ast_free(ASTNode *node){
    ASTNode *next;

    while (node != NULL) {

        switch (node->type) {
            case AST_ASSIGN:
                ast_free(node->data.assign.value);
                free(node->data.assign.name);
                break;

            case AST_BIN_OP:
                ast_free(node->data.bin_op.left);
                ast_free(node->data.bin_op.right);
                break;

            case AST_UNARY_OP:
                ast_free(node->data.un_op.right);
                break;
            
            case AST_FUNC_CALL:
                ast_free(node->data.func_call.args);
                free(node->data.func_call.name);
                break;

            case AST_FUNC_DEF:
                ast_free(node->data.func_def.body);
                ast_free(node->data.func_def.params);
                free(node->data.func_def.name);
                break;

            case AST_IDENTIFIER:
                free(node->data.identifier_name);
                break;

            case AST_IF:
                ast_free(node->data.if_stmt.cond);
                ast_free(node->data.if_stmt.else_body);
                ast_free(node->data.if_stmt.then_body);
                break;

            case AST_LIT_DOUBLE:
            case AST_LIT_INT:
            case AST_LIT_UNIT:
                break;

            case AST_LIT_STRING:
                free(node->data.string_val);
                break;

            case AST_PARAM:
                free(node->data.param.name);
                break;

            case AST_PROGRAM:
                ast_free(node->data.program.function);
                break;

            case AST_RETURN:
                ast_free(node->data.return_stmt.return_value);
                break;

            case AST_VAR_DECL:
                ast_free(node->data.declaration.init);
                free(node->data.declaration.name);
                break;

            case AST_WHILE:
                ast_free(node->data.while_stmt.body);
                ast_free(node->data.while_stmt.cond);
                break;
        }


        next = node->next;
        free(node);
        node = next;
    }
}
