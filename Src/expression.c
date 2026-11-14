#include <stdio.h>
#include <stdlib.h>
#include "expression.h"
#include "Lexer/lexer.h"

//vytvoří místo pro prvních 16 a nastaví vrchol na -1
void expr_stack_init(ExprStack *s) {
    s->capacity = 16;
    s->items = malloc(s->capacity * sizeof(StackItem));
    if (s->items == NULL) {
        fprintf(stderr, "Chyba alokace pro zasobnik vyrazu\n");
        exit(99);
    }
    s->top_index = -1;
}

//funkce pro vložení
void expr_stack_push(ExprStack *s, StackItemType type, Token token) {
    if (s->top_index + 1 >= s->capacity) {  //pokud je navržená kapaicta, navýší se
        s->capacity *= 2;
        StackItem *temp = realloc(s->items, s->capacity * sizeof(StackItem));
        if (temp == NULL) {
            fprintf(stderr, "Chyba realokace zasobniku vyrazu\n");
            exit(99);
        }
        s->items = temp;
    }
    s->top_index++;
    s->items[s->top_index].type = type;
    s->items[s->top_index].token = token;
}

//maže vrchní prvek (pouze posune index o -1)
void expr_stack_pop(ExprStack *s) {
    if (s->top_index >= 0) {
        s->top_index--;
    }
}

// vyčistí pole 
void expr_stack_free(ExprStack *s) {
    free(s->items);
    s->items = NULL;
    s->top_index = -1;
    s->capacity = 0;
}

//Vrací vrchní prvek ať to je cokoli
StackItem* expr_stack_top(ExprStack *s) {
    if (s->top_index < 0) return NULL;
    return &(s->items[s->top_index]);
}

// Klíčová funkce: Najde vrchní TERMINÁL a ignoruje neterminály
StackItem* expr_stack_top_terminal(ExprStack *s) {
    for (int i = s->top_index; i >= 0; i--) {
        if (s->items[i].type == ITEM_TERMINAL) {
            return &(s->items[i]);
        }
    }
    return NULL; // Zásobník je prázdný nebo nemá terminál
}

//enum pro precedenční tabulku
typedef enum {
    SHIFT,      //přesun na zásobník
    REDUCE,     //provedení výpočtu
    EQUAL,      //rovnost
    ERROR       //chyba 
} PrecAction;

int get_op_index(TokenType type){
    switch (type) {
        case TOKEN_OP_PLUS:
        case TOKEN_OP_MINUS:
            return 0;
            break;

        case TOKEN_OP_MUL:
        case TOKEN_OP_DIV:
            return 1;
            break;

        case TOKEN_EQ:
        case TOKEN_NEQ:
        case TOKEN_LT:
        case TOKEN_LTE:
        case TOKEN_GT:
        case TOKEN_GTE:
            return 2;
            break;

        case TOKEN_IDENTIFIER:
        case TOKEN_LIT_STRING:
        case TOKEN_LIT_DOUBLE:
        case TOKEN_LIT_INT:
            return 3;
            break;
        
        case TOKEN_LBRAC:
            return 4;
            break;
        
        case TOKEN_RBRAC:
            return 5;
            break;

        default:
            return 6;
    }
}

int precedence_table[7][7] = {
//          +-          */          rel         id          (           )           $
  { REDUCE, SHIFT,  REDUCE, SHIFT,  SHIFT,  REDUCE, REDUCE }, // +-
  { REDUCE, REDUCE, REDUCE, SHIFT,  SHIFT,  REDUCE, REDUCE }, // */
  { SHIFT,  SHIFT,  ERROR,  SHIFT,  SHIFT,  REDUCE, REDUCE }, // rel
  { REDUCE, REDUCE, REDUCE, ERROR,  ERROR,  REDUCE, REDUCE }, // id (i)
  { SHIFT,  SHIFT,  SHIFT,  SHIFT,  SHIFT,  EQUAL,  ERROR  }, // (
  { REDUCE, REDUCE, REDUCE, ERROR,  ERROR,  REDUCE, REDUCE }, // )
  { SHIFT,  SHIFT,  SHIFT,  SHIFT,  SHIFT,  ERROR,  ERROR  }  // $
};

// Vstupní bod, který se napojí na tvůj parser.c
void parse_expression(Token current_token) {
    ExprStack stack;
    Token end_token;    //pomocný token pro pushnutí konce zásobníku
    end_token.type = TOKEN_EOL;

    expr_stack_init(&stack);
    expr_stack_push(&stack, ITEM_TERMINAL, end_token);

    while (1) {
        StackItem *top_terminal = expr_stack_top_terminal(&stack);
        if (top_terminal == NULL) {
            fprintf(stderr, "Chyba: Ztracen terminal na zasobniku.\n");
            exit(99); 
        }

        int top_idx = get_op_index(top_terminal->token.type);
        int input_idx = get_op_index(current_token.type);

        if (top_idx == 6 && input_idx == 6) {
            break;
        }

        PrecAction action = precedence_table[top_idx][input_idx];
        switch (action) {
            case SHIFT:
                break;

            case EQUAL:
                break;

            case REDUCE:
                break;

            case ERROR:
                fprintf(stderr, "Syntakticka chyba ve vyrazu.\n");
                    exit(2);
                    break;
        }
    }
    expr_stack_free(&stack);
}
