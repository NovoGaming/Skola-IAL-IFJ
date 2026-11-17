#ifndef EXPRESSION_H
#define EXPRESSION_H

#include "Lexer/lexer.h"

typedef enum {
    ITEM_TERMINAL,     // Klasický token (číslo, +, *, (, identifikátor)
    ITEM_NON_TERMINAL, // Zredukovaný výraz 
    ITEM_STOP_MARK     // Zarážka pro redukci
} StackItemType;

// Samotná položka na zásobníku
typedef struct {
    StackItemType type;
    Token token;       // Hodnota tokenu (jen pokud je type == ITEM_TERMINAL)
    int IsUnary;
} StackItem;

// Dynamický zásobník pro výrazy
typedef struct {
    StackItem *items;
    int capacity;
    int top_index;     // Ukazuje na vrchol zásobníku
} ExprStack;

// Základní funkce pro zásobník
void expr_stack_init(ExprStack *s);
void expr_stack_push(ExprStack *s, StackItemType type, Token token, int isUnary);
void expr_stack_pop(ExprStack *s);
void expr_stack_free(ExprStack *s);

Token expr_get_next_token();

// Čtecí funkce pro zásobník
StackItem* expr_stack_top(ExprStack *s);
StackItem* expr_stack_top_terminal(ExprStack *s);

// Hlavní funkce pro spuštění precedenční analýzy (volá se z parser.c)
void parse_expression(Token *current_token);

void error_exit(int num);

#endif
