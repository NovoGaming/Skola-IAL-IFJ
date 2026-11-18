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
        error_exit(99);
    }
    s->top_index = -1;
}

//funkce pro vložení
void expr_stack_push(ExprStack *s, StackItemType type, Token token, int isUnary) {
    if (s->top_index + 1 >= s->capacity) {  //pokud je navržená kapaicta, navýší se
        s->capacity *= 2;
        StackItem *temp = realloc(s->items, s->capacity * sizeof(StackItem));
        if (temp == NULL) {
            fprintf(stderr, "Chyba realokace zasobniku vyrazu\n");
            expr_stack_free(s);
            error_exit(99);
        }
        s->items = temp;
    }

    s->top_index++;
    s->items[s->top_index].type = type;
    s->items[s->top_index].token = token;
    s->items[s->top_index].IsUnary = isUnary;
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
            return 2;

        case TOKEN_OP_MUL:
        case TOKEN_OP_DIV:
            return 1;
            break;

        case TOKEN_GT:
        case TOKEN_GTE:
        case TOKEN_LT:
        case TOKEN_LTE:
            return 3;
            break;

        case TOKEN_EQ:
        case TOKEN_NEQ:
            return 4;
            break;

        case TOKEN_IDENTIFIER:
        case TOKEN_LIT_STRING:
        case TOKEN_LIT_DOUBLE:
        case TOKEN_LIT_INT:
            return 5;
            break;
        
        case TOKEN_LBRAC:
            return 6;
            break;
        
        case TOKEN_RBRAC:
            return 7;
            break;

        default:
            return 8;
    }
}

int precedence_table[9][9] = {
//          u-          */          +-         rel          eq           id           (         )           $
  { SHIFT,  REDUCE, REDUCE, REDUCE, REDUCE, SHIFT,  SHIFT, REDUCE, REDUCE }, // u-
  { SHIFT,  REDUCE, REDUCE, REDUCE, REDUCE, SHIFT,  SHIFT, REDUCE, REDUCE }, // */
  { SHIFT,  SHIFT,  REDUCE, REDUCE, REDUCE, SHIFT,  SHIFT, REDUCE, REDUCE }, // +-
  { SHIFT,  SHIFT,  SHIFT,  ERROR,  REDUCE, SHIFT,  SHIFT, REDUCE, REDUCE }, // rel
  { SHIFT,  SHIFT,  SHIFT,  SHIFT,  ERROR,  SHIFT,  SHIFT, REDUCE, REDUCE }, // eq
  { ERROR,  REDUCE, REDUCE, REDUCE, REDUCE, ERROR,  ERROR, REDUCE, REDUCE }, // id
  { SHIFT,  SHIFT,  SHIFT,  SHIFT,  SHIFT,  SHIFT,  SHIFT, EQUAL,  ERROR  }, // (
  { ERROR,  REDUCE, REDUCE, REDUCE, REDUCE, ERROR,  ERROR, REDUCE, REDUCE }, // )
  { SHIFT,  SHIFT,  SHIFT,  SHIFT,  SHIFT,  SHIFT,  SHIFT, ERROR,  ERROR  }  // $
};

//vloží zarážku nad nejvyšší terminál
void stack_insert_stop_mark(ExprStack *stack){

    //konrola kapacity
    if (stack->top_index + 1 >= stack->capacity) {  //pokud je navržená kapaicta, navýší se
        stack->capacity *= 2;
        StackItem *temp = realloc(stack->items, stack->capacity * sizeof(StackItem));
        if (temp == NULL) {
            fprintf(stderr, "Chyba realokace zasobniku vyrazu\n");
            expr_stack_free(stack);
            error_exit(99);
        }
        stack->items = temp;
    }

    //najde nejvyšší terminál
    for (int i = stack->top_index ; i>=0; i--) {
        if (stack->items[i].type == ITEM_TERMINAL) {
            for (int new = stack->top_index; new > i; new--) {  //udělá místo na vložení zarážky
                stack->items[new+1] = stack->items[new];
            }

            stack->items[i+1].type = ITEM_STOP_MARK;     //vkládá zarážku
            stack->top_index++;
            return;
        }
    }
}

//pravidlo pro reduce
void reduce_rule(ExprStack *stack){
    StackItem stack_used[3];    //pole s prvky, které jsme "popli"
    int count = 0;              //počet "popnutých" prvků

    while (1) {
        StackItem *top_item = expr_stack_top(stack);
        if (top_item == NULL) {     
            fprintf(stderr, "Syntakticka chyba ve vyrazu.\n");
            expr_stack_free(stack);
            error_exit(2);
        }

        if (top_item->type == ITEM_STOP_MARK) { //pokud je zarážka, končíme
            expr_stack_pop(stack);
            break;

        }else if (count >= 3) { //pokud máme už 3 popped bez zarážky = chyba
            fprintf(stderr, "Syntakticka chyba ve vyrazu (více než 3 prvky).\n");
            expr_stack_free(stack);
            error_exit(2);
        
        }else { //popneme nejvyšší a uložíme
            stack_used[count] = *expr_stack_top(stack);
            count++;
            expr_stack_pop(stack);
        }
    }

    int valid = 0;

    switch (count) {
        case 1:
            if (stack_used[0].type==ITEM_TERMINAL) {
                switch (stack_used[0].token.type) {
                    case TOKEN_IDENTIFIER:
                    case TOKEN_LIT_STRING:
                        free(stack_used[0].token.attribute.s_val);
                        valid = 1;
                        break;

                    case TOKEN_LIT_INT:
                    case TOKEN_LIT_DOUBLE:
                        valid = 1;
                        break;

                    default:
                        break;
                }
            }
            break;
        
        case 2:
            if (stack_used[0].type == ITEM_NON_TERMINAL && stack_used[1].type == ITEM_TERMINAL && stack_used[1].IsUnary == 1) {
                valid = 1;
            }
            if (stack_used[0].type == ITEM_TERMINAL && stack_used[0].token.type == TOKEN_RBRAC &&
                stack_used[1].type == ITEM_TERMINAL && stack_used[1].token.type == TOKEN_LBRAC) {
                valid = 1;
            }
            break;

        case 3:
            if (stack_used[0].type == ITEM_TERMINAL && stack_used[0].token.type == TOKEN_RBRAC &&
                stack_used[1].type == ITEM_NON_TERMINAL &&
                stack_used[2].type == ITEM_TERMINAL && stack_used[2].token.type == TOKEN_LBRAC) {
                    valid = 1;
            }

            if (stack_used[0].type == ITEM_NON_TERMINAL &&
                stack_used[2].type == ITEM_NON_TERMINAL &&
                stack_used[1].type == ITEM_TERMINAL) {
                    switch (stack_used[1].token.type) {
                        case TOKEN_EQ:
                        case TOKEN_NEQ:
                        case TOKEN_OP_DIV:
                        case TOKEN_OP_MINUS:
                        case TOKEN_OP_MUL:
                        case TOKEN_OP_PLUS:
                        case TOKEN_LT:
                        case TOKEN_LTE:
                        case TOKEN_GT:
                        case TOKEN_GTE:
                            valid = 1;
                            break;

                        default:
                            break;
                    }
            }
            break;

        default:
            break;
    }
    if (valid == 0) {
        fprintf(stderr, "Syntakticka chyba ve vyrazu.\n");
        expr_stack_free(stack);
        error_exit(2);
    }

    Token token = {0};
    expr_stack_push(stack, ITEM_NON_TERMINAL, token, 0);
}

// Vstupní bod, který se napojí na tvůj parser.c
void parse_expression(Token *current_token) {
    int bracket = 0;
    ExprStack stack;
    Token end_token;    //pomocný token pro pushnutí konce zásobníku
    end_token.type = TOKEN_EOL;

    expr_stack_init(&stack);
    expr_stack_push(&stack, ITEM_TERMINAL, end_token, 0);

    while (1) {
        StackItem *top_terminal = expr_stack_top_terminal(&stack);
        if (top_terminal == NULL) {
            fprintf(stderr, "Chyba: Ztracen terminal na zasobniku.\n");
            expr_stack_free(&stack);
            error_exit(99); 
        }

        int top_idx;
        if (top_terminal->IsUnary == 1) {
            top_idx = 0;
        }else {
            top_idx = get_op_index(top_terminal->token.type);
        }
        
        int input_idx;

        StackItem *last = expr_stack_top(&stack);
        int after_operand = last->type == ITEM_NON_TERMINAL ||
            (last->type == ITEM_TERMINAL &&
             (get_op_index(last->token.type) == 5 || get_op_index(last->token.type) == 7));

        if (bracket == 0 && current_token->type == TOKEN_RBRAC) {
            input_idx = 8;

        }else if ((current_token->type == TOKEN_OP_MINUS || current_token->type == TOKEN_OP_PLUS) && !after_operand) {
            input_idx = 0;

        }else{
            input_idx = get_op_index(current_token->type);
        }
        
        if (top_idx == 8 && input_idx == 8) {
            if (expr_stack_top(&stack)->type != ITEM_NON_TERMINAL) {
                fprintf(stderr, "Syntakticka chyba ve vyrazu.\n");
                expr_stack_free(&stack);
                error_exit(2);
            }
            break;
        }

        PrecAction action = precedence_table[top_idx][input_idx];
        switch (action) {
            case SHIFT:
                if (input_idx == 0) {
                    stack_insert_stop_mark(&stack);
                    expr_stack_push(&stack, ITEM_TERMINAL, *current_token,1);
                    if (current_token->type == TOKEN_LBRAC) {
                        bracket++;
                }
                *current_token = expr_get_next_token();
                break;

                }else {
                    stack_insert_stop_mark(&stack);
                    expr_stack_push(&stack, ITEM_TERMINAL, *current_token,0);
                    if (current_token->type == TOKEN_LBRAC) {
                        bracket++;
                    }
                    *current_token = expr_get_next_token();
                    break;
                }

                stack_insert_stop_mark(&stack);
                expr_stack_push(&stack, ITEM_TERMINAL, *current_token, 0);
                if (current_token->type == TOKEN_LBRAC) {
                    bracket++;
                }
                *current_token = expr_get_next_token();
                break;

            case EQUAL:
                expr_stack_push(&stack, ITEM_TERMINAL, *current_token, 0);
                bracket--;
                *current_token = expr_get_next_token();
                break;

            case REDUCE:
                reduce_rule(&stack);
                break;

            case ERROR:
                fprintf(stderr, "Syntakticka chyba ve vyrazu.\n");
                    expr_stack_free(&stack);
                    error_exit(2);
                    break;
        }
    }
    expr_stack_free(&stack);
}
