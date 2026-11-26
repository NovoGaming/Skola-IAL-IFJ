/*
 * Projekt: Překladač jazyka IFJ26 (IFJ/IAL 2026/2027)
 * Autor:   Samuel Zubák (xzubaks00)
 * AI: Při implementaci byla využita AI, a to Gemini pro (moduly pro/neon)
 * Využita byla především na code review a debugging, dále na pochopení zadání
 */
#include "expression.h"
#include "AST.h"
#include "lexer.h"
#include "logger.h"
#include <stdio.h>
#include <stdlib.h>

/*
 * Inicializuje zásobník výrazů s počáteční kapacitou 16 položek.
 * Parametr s -> Ukazatel na ExprStack.
 */
void expr_stack_init(ExprStack *s) {
  s->capacity = 16;
  s->items = malloc(s->capacity * sizeof(StackItem));
  if (s->items == NULL) {
    print_message(99, verbosity_errors, "Chyba parseru: Chyba alokace\r\n");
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
void expr_stack_push(ExprStack *s, StackItemType type, Token token, int isUnary,
                     ASTNode *node) {
  if (s->top_index + 1 >= s->capacity) { // pokud je navržená kapaicta, navýší
                                         // se
    s->capacity *= 2;
    StackItem *temp = realloc(s->items, s->capacity * sizeof(StackItem));
    if (temp == NULL) {
      expr_stack_free(s);
      print_message(99, verbosity_errors, "Chyba parseru: Chyba alokace\r\n");
      error_exit(99);
    }
    s->items = temp;
  }

  s->top_index++;
  s->items[s->top_index].type = type;
  s->items[s->top_index].token = token;
  s->items[s->top_index].IsUnary = isUnary;
  s->items[s->top_index].node = node;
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
StackItem *expr_stack_top(ExprStack *s) {
  if (s->top_index < 0)
    return NULL;
  return &(s->items[s->top_index]);
}

/*
 * Vyhledá a vrátí nejvyšší TERMINÁLNÍ symbol na zásobníku.
 * parametr s -> Ukazatel na zásobník.
 * Vrací ukazatel na nejvyšší TERMINÁLNÍ StackItem
 */
StackItem *expr_stack_top_terminal(ExprStack *s) {
  for (int i = s->top_index; i >= 0; i--) {
    if (s->items[i].type == ITEM_TERMINAL) {
      return &(s->items[i]);
    }
  }
  return NULL; // Zásobník je prázdný nebo nemá terminál
}

// enum pro precedenční tabulku
typedef enum {
  SHIFT,  // přesun na zásobník
  REDUCE, // provedení výpočtu
  EQUAL,  // rovnost
  ERROR   // chyba
} PrecAction;

/*
 * Přeloží typ tokenu na index řádku/sloupce v precedenční tabulce.
 * Parametr type -> Typ tokenu.
 * Vrací index 1 až 11 (8 reprezentuje konec výrazu '$').
 */
int get_op_index(TokenType type) {
  switch (type) {
  case TOKEN_OP_PLUS:
  case TOKEN_OP_MINUS:
    return 2; // Binární +/-

  case TOKEN_OP_MUL:
  case TOKEN_OP_DIV:
    return 1; // Násobení a dělení
    break;

  case TOKEN_GT:
  case TOKEN_GTE:
  case TOKEN_LT:
  case TOKEN_LTE:
    return 3; // Relační operátory POROVNÁNÍ (<, <=, >, >=)
    break;

  case TOKEN_EQ:
  case TOKEN_NEQ:
    return 4; // Relační operátory rovnosti a nerovnosti (==, !=)
    break;

  case TOKEN_IDENTIFIER:
  case TOKEN_LIT_STRING:
  case TOKEN_LIT_DOUBLE:
  case TOKEN_LIT_INT:
  case TOKEN_KW_TRUE:
  case TOKEN_KW_FALSE:
    return 5; // Operandy (proměnné a literály)
    break;

  case TOKEN_LBRAC:
    return 6; // Levá závorka '('
    break;

  case TOKEN_RBRAC:
    return 7; // Pravá závorka ')'
    break;

  case TOKEN_NOT:
    return 9;
    break;

  case TOKEN_OP_AND:
    return 10;
    break;

  case TOKEN_OP_OR:
    return 11;
    break;

  default:
    // Jakýkoli jiný token (EOL, ';', ....) ukončuje výraz ($)
    return 8;
  }
}

// Precedenční tabulka: řádek = nejvyšší terminál na zásobníku, sloupec =
// vstupní token
int precedence_table[12][12] = {
    //                  u-          */          +-         rel          eq id (
    //                  )           $           !       &&      ||
    /* u- */ {SHIFT, REDUCE, REDUCE, REDUCE, REDUCE, SHIFT, SHIFT, REDUCE,
              REDUCE, SHIFT, REDUCE, REDUCE},
    /* / * */
    {SHIFT, REDUCE, REDUCE, REDUCE, REDUCE, SHIFT, SHIFT, REDUCE, REDUCE, SHIFT,
     REDUCE, REDUCE},
    /* +- */
    {SHIFT, SHIFT, REDUCE, REDUCE, REDUCE, SHIFT, SHIFT, REDUCE, REDUCE, SHIFT,
     REDUCE, REDUCE},
    /* rel*/
    {SHIFT, SHIFT, SHIFT, ERROR, REDUCE, SHIFT, SHIFT, REDUCE, REDUCE, SHIFT,
     REDUCE, REDUCE},
    /* eq */
    {SHIFT, SHIFT, SHIFT, SHIFT, ERROR, SHIFT, SHIFT, REDUCE, REDUCE, SHIFT,
     REDUCE, REDUCE},
    /* id */
    {ERROR, REDUCE, REDUCE, REDUCE, REDUCE, ERROR, ERROR, REDUCE, REDUCE, ERROR,
     REDUCE, REDUCE},
    /* (  */
    {SHIFT, SHIFT, SHIFT, SHIFT, SHIFT, SHIFT, SHIFT, EQUAL, ERROR, SHIFT,
     SHIFT, SHIFT},
    /* )  */
    {ERROR, REDUCE, REDUCE, REDUCE, REDUCE, ERROR, ERROR, REDUCE, REDUCE, ERROR,
     REDUCE, REDUCE},
    /* $  */
    {SHIFT, SHIFT, SHIFT, SHIFT, SHIFT, SHIFT, SHIFT, ERROR, ERROR, SHIFT,
     SHIFT, SHIFT},
    /* !  */
    {SHIFT, REDUCE, REDUCE, REDUCE, REDUCE, SHIFT, SHIFT, REDUCE, REDUCE, SHIFT,
     REDUCE, REDUCE},
    /* && */
    {SHIFT, SHIFT, SHIFT, SHIFT, SHIFT, SHIFT, SHIFT, REDUCE, REDUCE, SHIFT,
     REDUCE, REDUCE},
    /* || */
    {SHIFT, SHIFT, SHIFT, SHIFT, SHIFT, SHIFT, SHIFT, REDUCE, REDUCE, SHIFT,
     SHIFT, REDUCE}};

/*
 * Vloží zarážku (ITEM_STOP_MARK) nad nejvyšší terminál na zásobníku.
 * Parametr stack -> Ukazatel na zásobník výrazů.
 */
void stack_insert_stop_mark(ExprStack *stack) {

  // konrola kapacity
  if (stack->top_index + 1 >=
      stack->capacity) { // pokud je navržená kapaicta, navýší se
    stack->capacity *= 2;
    StackItem *temp =
        realloc(stack->items, stack->capacity * sizeof(StackItem));
    if (temp == NULL) {
      expr_stack_free(stack);
      print_message(99, verbosity_errors, "Chyba parseru: Chyba alokace\r\n");
      error_exit(99);
    }
    stack->items = temp;
  }

  // najde nejvyšší terminál
  for (int i = stack->top_index; i >= 0; i--) {
    if (stack->items[i].type == ITEM_TERMINAL) {
      // Posun všech prvků nad nalezeným terminálem o jednu pozici výš
      for (int new = stack->top_index; new > i; new--) {
        stack->items[new + 1] = stack->items[new];
      }

      // Vložení zarážky na uvolněné místo hned nad terminálem
      stack->items[i + 1].type = ITEM_STOP_MARK;
      stack->items[i + 1].node = NULL;
      stack->top_index++;
      return;
    }
  }
}

/*
 * Provede redukci prvků nad nejvyšší zarážkou na neterminál E.
 * Parametr stack -> Ukazatel na zásobník výrazů.
 * Při neplatném pravidlu uvolní zásobník a ukončí program přes error_exit(2).
 * Pro funkci byla využita AI na kostru funke
 * Prompt: Ahoj, dělám precedenční analýzu a chystám se udělat
 * pravidlo pro "reduce", ale vůbec nevím jak začít,
 * můžeš mi pomcot s kostrou?
 */
void reduce_rule(ExprStack *stack) {
  StackItem
      stack_used[3]; // Pole pro odebrané prvky (v obráceném pořadí od vrcholu)
  int count = 0;     // Počet odebraných prvků před zarážkou

  // Odebírání prvků ze zásobníku až po redukční zarážku
  while (1) {
    StackItem *top_item = expr_stack_top(stack);
    if (top_item == NULL) {
      // Dno zásobníku bez nalezení zarážky -> neplatný výraz
      expr_stack_free(stack);
      error_syntax("Syntakticka chyba ve vyrazu.");
      error_exit(2);
    }

    if (top_item->type == ITEM_STOP_MARK) {
      // Nalezena zarážka -> konec odebírání
      expr_stack_pop(stack);
      break;

    } else if (count >= 3) {
      // Více než 3 prvky nemohou odpovídat žádnému pravidlu -> chyba
      expr_stack_free(stack);
      error_syntax("Syntakticka chyba ve vyrazu.(více než 3 prvky)");
      error_exit(2);

    } else {
      // popneme nejvyšší prvek na zásobíku a uložíme
      stack_used[count] = *expr_stack_top(stack);
      count++;
      expr_stack_pop(stack);
    }
  }

  ASTNode *new_node = NULL;
  int valid = 0; // Příznak pro validitu odebraných prvků

  // Ověření gramatických pravidel podle počtu odebraných prvků
  switch (count) {
  case 1: // E -> id || int || double || string || true || false
    if (stack_used[0].type == ITEM_TERMINAL) {
      switch (stack_used[0].token.type) {
      case TOKEN_IDENTIFIER:
        if (stack_used[0].node != NULL) {
          new_node = stack_used[0].node;
        } else {
          new_node = ast_new_identifier(stack_used[0].token.attribute.s_val);
          free(stack_used[0].token.attribute.s_val);
        }
        valid = 1;
        break;

      case TOKEN_LIT_STRING:
        new_node = ast_new_string(stack_used[0].token.attribute.s_val);
        free(stack_used[0].token.attribute.s_val);
        valid = 1;
        break;
      case TOKEN_LIT_INT:
        new_node = ast_new_int(stack_used[0].token.attribute.i_val);
        valid = 1;
        break;

      case TOKEN_LIT_DOUBLE:
        new_node = ast_new_double(stack_used[0].token.attribute.d_val);
        valid = 1;
        break;

      case TOKEN_KW_TRUE:
        new_node = ast_new_bool(1);
        valid = 1;
        break;

      case TOKEN_KW_FALSE:
        new_node = ast_new_bool(0);
        valid = 1;
        break;

      default:
        break;
      }
    }
    break;

  case 2: // E -> u- || u+ E || E -> ()
    if (stack_used[0].type == ITEM_NON_TERMINAL &&
        stack_used[1].type == ITEM_TERMINAL && stack_used[1].IsUnary == 1) {
      // u- || u1
      new_node = ast_new_un_op(stack_used[1].token.type, stack_used[0].node);
      valid = 1;
    }
    if (stack_used[0].type == ITEM_TERMINAL &&
        stack_used[0].token.type == TOKEN_RBRAC &&
        stack_used[1].type == ITEM_TERMINAL &&
        stack_used[1].token.type == TOKEN_LBRAC) {
      // ()
      new_node = ast_new_unit();
      valid = 1;
    }
    break;

  case 3: // E -> ( E ) nebo E -> E op E nebo E || E nebo E && E
    if (stack_used[0].type == ITEM_TERMINAL &&
        stack_used[0].token.type == TOKEN_RBRAC &&
        stack_used[1].type == ITEM_NON_TERMINAL &&
        stack_used[2].type == ITEM_TERMINAL &&
        stack_used[2].token.type == TOKEN_LBRAC) {
      // (E)
      new_node = stack_used[1].node;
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
      case TOKEN_OP_AND:
      case TOKEN_OP_OR:
        // E op E
        new_node = ast_new_bin_op(stack_used[1].token.type, stack_used[2].node,
                                  stack_used[0].node);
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
    expr_stack_free(stack);
    error_syntax("Syntakticka chyba ve vyrazu.");
    error_exit(2);
  }

  if (new_node == NULL) {
    expr_stack_free(stack);
    print_message(99, verbosity_errors, "Chyba parseru: Chyba alokace\r\n");
    error_exit(99);
  }

  // Vložení zredukovaného neterminálu E zpět na zásobník
  Token token = {0};
  expr_stack_push(stack, ITEM_NON_TERMINAL, token, 0, new_node);
}

/*
 * Hlavní smyčka syntaktické analýzy (volá se z parser.c).
 * Rozlišuje unární a binární +/-, hlídá počet otevřených závorek a analyzuje
 * výraz Parametr current_token -> Ukazatel na aktuální token parseru (průběžně
 * aktualizován).
 */
ASTNode *parse_expression(Token *current_token) {
  int bracket = 0; // Počet otevřených závorek v aktuálním výrazu
  ExprStack stack;
  Token end_token; // Pomocný token reprezentující dno zásobníku
  end_token.type = TOKEN_EOL;

  expr_stack_init(&stack);
  expr_stack_push(&stack, ITEM_TERMINAL, end_token, 0, NULL);

  while (1) {
    // 1. Získání nejvyššího terminálu na zásobníku -> určení řádku tabulky
    StackItem *top_terminal = expr_stack_top_terminal(&stack);
    if (top_terminal == NULL) {
      expr_stack_free(&stack);
      print_message(99, verbosity_errors, "Chyba parseru: Chyba alokace\r\n");
      error_exit(99);
    }

    int top_idx;
    if (top_terminal->IsUnary == 1) {
      top_idx = 0; // Unarní operátor
    } else {
      top_idx = get_op_index(top_terminal->token.type);
    }

    // 2. Určení sloupce tabulky podle aktuálního vstupního tokenu
    int input_idx;

    // Zda na vrcholu zásobníkupředchází operand
    // Pokud ano -> binární, pokud ne -> unární
    StackItem *last = expr_stack_top(&stack);
    int after_operand =
        last->type == ITEM_NON_TERMINAL ||
        (last->type == ITEM_TERMINAL && (get_op_index(last->token.type) == 5 ||
                                         get_op_index(last->token.type) == 7));

    if (bracket == 0 && current_token->type == TOKEN_RBRAC) {
      // Nepárová ')' ukončuje výraz
      input_idx = 8;

    } else if ((current_token->type == TOKEN_OP_MINUS ||
                current_token->type == TOKEN_OP_PLUS) &&
               !after_operand) {
      // '+' nebo '-' bez předchozího operandu je unární operátor
      input_idx = 0;

    } else {
      input_idx = get_op_index(current_token->type);
    }

    // 3. Ukončovací podmínka: na zásobníku zbývá pouze dno '$' a nad ním
    // zredukovaný neterminál,
    //    A ZÁROVEŇ je na vstupu ukončovací token '$'
    if (top_idx == 8 && input_idx == 8) {
      if (expr_stack_top(&stack)->type != ITEM_NON_TERMINAL) {
        // Prázdný výraz (na zásobníku zbylo jen '$' bez neterminálu E) -> chyba
        expr_stack_free(&stack);
        error_syntax("Syntakticka chyba ve vyrazu.");
        error_exit(2);
      }
      break;
    }

    // 4. Provedení akce z precedenční tabulky
    PrecAction action = precedence_table[top_idx][input_idx];
    switch (action) {
    case SHIFT:
      // Vložení redukční zarážky (<) nad nejvyšší terminál
      stack_insert_stop_mark(&stack);
      ASTNode *call_node = NULL;
      if (current_token->type == TOKEN_IDENTIFIER &&
          expr_peek_next_token() == TOKEN_LBRAC) {
        // Volání funkce id(...): celé zpracuje parser (včetně posunu tokenu)
        // a na zásobník se vloží jako terminál ID
        call_node = parse_func_call();
        Token call_token = {0};
        call_token.type = TOKEN_IDENTIFIER;
        expr_stack_push(&stack, ITEM_TERMINAL, call_token, 0, call_node);
      } else {
        // Běžný přesun terminálu; příznak isUnary=1 pro unární +/- -> (0) a !
        // -> (9)
        expr_stack_push(&stack, ITEM_TERMINAL, *current_token,
                        (input_idx == 0 || input_idx == 9) ? 1 : 0, NULL);
        if (current_token->type == TOKEN_LBRAC) {
          bracket++;
        }
        *current_token = expr_get_next_token();
      }
      break;

    case EQUAL:
      // Párování '(' a ')': přesun ')' na zásobník bez nové zarážky (zarážka je
      // před '(' )
      expr_stack_push(&stack, ITEM_TERMINAL, *current_token, 0, NULL);
      bracket--;
      *current_token = expr_get_next_token();
      break;

    case REDUCE:
      // Redukce vrcholu zásobníku na neterminál E
      reduce_rule(&stack);
      break;

    case ERROR:
      expr_stack_free(&stack);
      error_syntax("Syntakticka chyba ve vyrazu.");
      error_exit(2);
      break;
    }
  }
  ASTNode *result = expr_stack_top(&stack)->node;
  expr_stack_free(&stack);
  return result;
}
