/*
 * Projekt: Překladač jazyka IFJ26 (IFJ/IAL 2026/2027)
 * Autor:   Samuel Zubák (xzubaks00)
 */
#include <stdio.h>
#include <stdlib.h>
#include "expression.h"
#include "Lexer/lexer.h"

/*
 * Inicializuje zásobník výrazů s počáteční kapacitou 16 položek.
 * Parametr s -> Ukazatel na ExprStack.
 */
void expr_stack_init(ExprStack *s) {
    s->capacity = 16;
    s->items = malloc(s->capacity * sizeof(StackItem));
    if (s->items == NULL) {
        fprintf(stderr, "Chyba alokace pro zasobnik vyrazu\n");
        error_exit(99);
    }
    s->top_index = -1;
}

/**
 * Vloží novou položku na vrchol zásobníku (při zaplnění zdvojnásobí kapacitu).
 * parametr s -> Ukazatel na zásobník.
 * parametr type -> Typ vkládané položky (terminál, neterminál, zarážka).
 * parametr token -> Hodnota tokenu (relevantní pro ITEM_TERMINAL).
 * parametr isUnary -> Příznak unárního operátoru (1 = unární, 0 = ostatní).
 */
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

/*
 * Odstraní vrcholovou položku ze zásobníku.
 * parametr s -> Ukazatel na zásobník.
 */
void expr_stack_pop(ExprStack *s) {
    if (s->top_index >= 0) {
        s->top_index--;
    }
}

/*
 * Uvolní alokovanou paměť zásobníku a vynuluje jeho stav.
 * parametr s -> Ukazatel na zásobník.
 */
void expr_stack_free(ExprStack *s) {
    free(s->items);
    s->items = NULL;
    s->top_index = -1;
    s->capacity = 0;
}

/*
 * Vrátí ukazatel na vrcholovou položku zásobníku LIBOVOLNÉHO typu.
 * parametr s -> Ukazatel na zásobník.
 * Vrací Ukazatel na vrcholový StackItem
 */
StackItem* expr_stack_top(ExprStack *s) {
    if (s->top_index < 0) return NULL;
    return &(s->items[s->top_index]);
}

/*
 * Vyhledá a vrátí nejvyšší TERMINÁLNÍ symbol na zásobníku.
 * parametr s -> Ukazatel na zásobník.
 * Vrací ukazatel na nejvyšší TERMINÁLNÍ StackItem
 */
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

/*
 * Přeloží typ tokenu na index řádku/sloupce v precedenční tabulce.
 * Parametr type -> Typ tokenu.
 * Vrací index 1 až 8 (8 reprezentuje konec výrazu '$').
 */
int get_op_index(TokenType type){
    switch (type) {
        case TOKEN_OP_PLUS:
        case TOKEN_OP_MINUS:
            return 2;   //Binární +/-

        case TOKEN_OP_MUL:
        case TOKEN_OP_DIV:
            return 1;   //Násobení a dělení
            break;

        case TOKEN_GT:
        case TOKEN_GTE:
        case TOKEN_LT:
        case TOKEN_LTE:
            return 3;   // Relační operátory POROVNÁNÍ (<, <=, >, >=)
            break;

        case TOKEN_EQ:
        case TOKEN_NEQ:
            return 4;   //Relační operátory rovnosti a nerovnosti (==, !=)
            break;

        case TOKEN_IDENTIFIER:
        case TOKEN_LIT_STRING:
        case TOKEN_LIT_DOUBLE:
        case TOKEN_LIT_INT:
            return 5;   // Operandy (proměnné a literály)
            break;
        
        case TOKEN_LBRAC:
            return 6; // Levá závorka '('
            break;
        
        case TOKEN_RBRAC:
            return 7; // Pravá závorka ')'
            break;

        default:
            // Jakýkoli jiný token (EOL, ';', ....) ukončuje výraz ($)
            return 8;
    }
}

// Precedenční tabulka: řádek = nejvyšší terminál na zásobníku, sloupec = vstupní token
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

/*
 * Vloží zarážku (ITEM_STOP_MARK) nad nejvyšší terminál na zásobníku.
 * Parametr stack -> Ukazatel na zásobník výrazů.
 */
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
            // Posun všech prvků nad nalezeným terminálem o jednu pozici výš
            for (int new = stack->top_index; new > i; new--) {
                stack->items[new+1] = stack->items[new];
            }

            // Vložení zarážky na uvolněné místo hned nad terminálem
            stack->items[i+1].type = ITEM_STOP_MARK; 
            stack->top_index++;
            return;
        }
    }
}

/*
 * Provede redukci prvků nad nejvyšší zarážkou na neterminál E.
 * Parametr stack -> Ukazatel na zásobník výrazů.
 * Při neplatném pravidlu uvolní zásobník a ukončí program přes error_exit(2).
 */
void reduce_rule(ExprStack *stack){
    StackItem stack_used[3];    // Pole pro odebrané prvky (v obráceném pořadí od vrcholu)
    int count = 0;              // Počet odebraných prvků před zarážkou

    // Odebírání prvků ze zásobníku až po redukční zarážku
    while (1) {
        StackItem *top_item = expr_stack_top(stack);
        if (top_item == NULL) {   
            // Dno zásobníku bez nalezení zarážky -> neplatný výraz  
            fprintf(stderr, "Syntakticka chyba ve vyrazu.\n");
            expr_stack_free(stack);
            error_exit(2);
        }

        if (top_item->type == ITEM_STOP_MARK) { 
            // Nalezena zarážka -> konec odebírání
            expr_stack_pop(stack);
            break;

        }else if (count >= 3) { 
            // Více než 3 prvky nemohou odpovídat žádnému pravidlu -> chyba
            fprintf(stderr, "Syntakticka chyba ve vyrazu (více než 3 prvky).\n");
            expr_stack_free(stack);
            error_exit(2);
        
        }else { 
            //popneme nejvyšší prvek na zásobíku a uložíme
            stack_used[count] = *expr_stack_top(stack);
            count++;
            expr_stack_pop(stack);
        }
    }

    int valid = 0; //Příznak pro validitu odebraných prvků

    // Ověření gramatických pravidel podle počtu odebraných prvků
    switch (count) {
        case 1: // E -> id || int || double || string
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
        
        case 2: // E -> u- || u+ E || E -> ()
            if (stack_used[0].type == ITEM_NON_TERMINAL && stack_used[1].type == ITEM_TERMINAL && stack_used[1].IsUnary == 1) {
                //u- || u1
                valid = 1;
            }
            if (stack_used[0].type == ITEM_TERMINAL && stack_used[0].token.type == TOKEN_RBRAC &&
                stack_used[1].type == ITEM_TERMINAL && stack_used[1].token.type == TOKEN_LBRAC) {
                // ()
                valid = 1;
            }
            break;

        case 3: // E -> ( E ) nebo E -> E op E
            if (stack_used[0].type == ITEM_TERMINAL && stack_used[0].token.type == TOKEN_RBRAC &&
                stack_used[1].type == ITEM_NON_TERMINAL &&
                stack_used[2].type == ITEM_TERMINAL && stack_used[2].token.type == TOKEN_LBRAC) {
                    // (E)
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
                            // E op E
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

    // Vložení zredukovaného neterminálu E zpět na zásobník
    Token token = {0};
    expr_stack_push(stack, ITEM_NON_TERMINAL, token, 0);
}

/*
 * Hlavní smyčka syntaktické analýzy (volá se z parser.c).
 * Rozlišuje unární a binární +/-, hlídá počet otevřených závorek a analyzuje výraz
 * Parametr current_token -> Ukazatel na aktuální token parseru (průběžně aktualizován).
 */
void parse_expression(Token *current_token) {
    int bracket = 0;    // Počet otevřených závorek v aktuálním výrazu
    ExprStack stack;
    Token end_token;    // Pomocný token reprezentující dno zásobníku
    end_token.type = TOKEN_EOL;

    expr_stack_init(&stack);
    expr_stack_push(&stack, ITEM_TERMINAL, end_token, 0);

    while (1) {
        // 1. Získání nejvyššího terminálu na zásobníku -> určení řádku tabulky
        StackItem *top_terminal = expr_stack_top_terminal(&stack);
        if (top_terminal == NULL) {
            fprintf(stderr, "Chyba: Ztracen terminal na zasobniku.\n");
            expr_stack_free(&stack);
            error_exit(99); 
        }

        int top_idx;
        if (top_terminal->IsUnary == 1) {
            top_idx = 0;    //Unarní operátor
        }else {
            top_idx = get_op_index(top_terminal->token.type);
        }
        
        // 2. Určení sloupce tabulky podle aktuálního vstupního tokenu
        int input_idx;

        // Zda na vrcholu zásobníkupředchází operand
        // Pokud ano -> binární, pokud ne -> unární
        StackItem *last = expr_stack_top(&stack);
        int after_operand = last->type == ITEM_NON_TERMINAL ||
            (last->type == ITEM_TERMINAL &&
             (get_op_index(last->token.type) == 5 || get_op_index(last->token.type) == 7));

        if (bracket == 0 && current_token->type == TOKEN_RBRAC) {
            // Nepárová ')' ukončuje výraz
            input_idx = 8;

        }else if ((current_token->type == TOKEN_OP_MINUS || current_token->type == TOKEN_OP_PLUS) && !after_operand) {
            // '+' nebo '-' bez předchozího operandu je unární operátor
            input_idx = 0;

        }else{
            input_idx = get_op_index(current_token->type);
        }
        
        // 3. Ukončovací podmínka: na zásobníku zbývá pouze dno '$' a nad ním zredukovaný neterminál,
        //    A ZÁROVEŇ je na vstupu ukončovací token '$'
        if (top_idx == 8 && input_idx == 8) {
            if (expr_stack_top(&stack)->type != ITEM_NON_TERMINAL) {
                // Prázdný výraz (na zásobníku zbylo jen '$' bez neterminálu E) -> chyba
                fprintf(stderr, "Syntakticka chyba ve vyrazu.\n");
                expr_stack_free(&stack);
                error_exit(2);
            }
            break;
        }

        // 4. Provedení akce z precedenční tabulky
        PrecAction action = precedence_table[top_idx][input_idx];
        switch (action) {
            case SHIFT:
                // Vložení zarážky '<', přesun tokenu na zásobník a načtení dalšího tokenu
                if (input_idx == 0) {
                    // Unární operátor uložíme s příznakem IsUnary = 1
                    stack_insert_stop_mark(&stack);
                    expr_stack_push(&stack, ITEM_TERMINAL, *current_token,1);
                    if (current_token->type == TOKEN_LBRAC) {
                        bracket++;
                }
                *current_token = expr_get_next_token();
                break;

                }else {
                    // Běžný token uložíme s příznakem IsUnary = 0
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
                // Párování '(' a ')': přesun ')' na zásobník bez nové zarážky (zarážka je před '(' )
                expr_stack_push(&stack, ITEM_TERMINAL, *current_token, 0);
                bracket--;
                *current_token = expr_get_next_token();
                break;

            case REDUCE:
                // Redukce vrcholu zásobníku na neterminál E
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
