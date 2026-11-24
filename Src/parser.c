/*
 * Projekt: Překladač jazyka IFJ26 (IFJ/IAL 2026/2027)
 * Autor:   Samuel Zubák (xzubaks00)
 */
#include "parser.h"
#include "AST.h"
#include "expression.h"
#include "lexer.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static TokenStream *stream_ptr = NULL;
static int token_index;
static Token current_token; // obsahuje právě zpracovávaný token

/*
 * Uvolní dosud nezpracované dynamické řetězce v proudu tokenů a ukoční s
 * exit(num) Parametr num -> Návratový chybový kód dle specifikace.
 */
void error_exit(int num) {
  for (int i = token_index; i < stream_ptr->length; i++) {
    // Projde zbývající tokeny ve streamu a uvolní alokované řetězce
    // (identifikátory a stringy)
    if (stream_ptr->tokens[i].type == TOKEN_IDENTIFIER ||
        stream_ptr->tokens[i].type == TOKEN_LIT_STRING) {
      free(stream_ptr->tokens[i].attribute.s_val);
    }
  }

  free(stream_ptr->tokens);
  exit(num);
}

/*
- Kontrola alokace
- Parametr *node -> uzel který chceme kontrolovat
- Vrací uzel v případě úspechu, 99 naopak
*/
static ASTNode *check_alloc(ASTNode *node) {
  if (node == NULL) {
    fprintf(stderr, "Chyba alokace AST\n");
    error_exit(99);
  }
  return node;
}

/*
 * Posune parser na další token v proudu tokenů (aktualizuje current_token).
 * Pokud už byly vyčerpány všechny tokeny ve streamu, nastaví TOKEN_EOF.
 */
void advance() {

  // kontrola přetoku přes délku streamu
  if (token_index < stream_ptr->length) {
    current_token = stream_ptr->tokens[token_index];
    token_index++;

  } else {
    current_token.type = TOKEN_EOF;
  }
}

/*
 * Ověří, že aktuální token odpovídá očekávanému typu, a posune se na další
 * token. Parametr expected -> Očekávaný typ tokenu (TokenType). Při neshodě
 * vypíše chybové hlášení na stderr a ukončí překlad s chybou 2.
 */
void expect(TokenType expected) {

  if (current_token.type == expected) {
    advance();

  } else {
    fprintf(stderr, "Neocekavany token:%d (ocekavany:%d)\n", current_token.type,
            expected);
    error_exit(2);
  }
}

/*
 * Ověří, že aktuální token je identifikátor a vrátí hodnotu (rozdíl oproti
 * expect()) Při neshodě ukončí překlad se syntaktickou chybou 2.
 */
char *expect_identifier() {
  char *string = NULL;

  if (current_token.type == TOKEN_IDENTIFIER) {
    string = current_token.attribute.s_val;
    advance();
  } else {
    fprintf(stderr, "Neocekavany token:%d (ocekavany:Token_IDENTIFIER)\n",
            current_token.type);
    error_exit(2);
  }
  return string;
}

/*
 * Ověří korektní ukončení příkazu.
 * - TOKEN_EOL nebo TOKEN_SEMICOLON: oddělovač příkazů zkonzumuje a posune se
 * dál.
 * - TOKEN_EOF nebo TOKEN_BLOCK_END: konec souboru/bloku příkaz také ukončuje,
 * ale nekonzumuje
 * - Jiný token: syntaktická chyba 2.
 */
void expect_statement_end() {
  if (current_token.type == TOKEN_EOL ||
      current_token.type == TOKEN_SEMICOLON) {
    advance();

  } else if (current_token.type == TOKEN_EOF ||
             current_token.type == TOKEN_BLOCK_END) {
    return;

  } else {
    fprintf(stderr, "Neocekavany token:%d (ocekavany:Konec výrazu ';'/EOL)\n",
            current_token.type);
    error_exit(2);
  }
}

// přeskočení všech po sobě jdoucích EOL tokenů
void skip_EOL() {
  while (current_token.type == TOKEN_EOL) {
    advance();
  }
}

/*
 * Zpracuje povinný úvodní prolog programu ve tvaru "import ifj26.*"  EOL.
 * Před prologem povoluje prázdné řádky.
 */
void parse_prolog() {
  skip_EOL(); // před importem

  expect(TOKEN_KW_IMPORT); // očekáváme import

  // očekáváme ID "ifj26"
  if (current_token.type != TOKEN_IDENTIFIER ||
      strcmp(current_token.attribute.s_val, "ifj26") != 0) {
    fprintf(stderr, "Syntakticka chyba 2: Ocekavan identifikator 'ifj26'\n");
    error_exit(2);
  }

  free(current_token.attribute.s_val);
  advance();

  expect(TOKEN_DOT);    // očekáváme .
  expect(TOKEN_OP_MUL); // očekáváme *
  expect(TOKEN_EOL);    // očekáváme EOL
}

/*
 * Funkce volaná z expression.c při analýze výrazu.
 * Posune proud tokenů o jeden krok vpřed a vrátí nový aktuální token.
 */
Token expr_get_next_token() {
  advance();
  return current_token;
}

/*
 * Zpracuje seznam parametrů v hlavičce funkce uvnitř závorek
 * '(...)'. Očekávaný tvar jednoho parametru: "id: DatovýTyp", oddělené čárkou.
 * Povoluje prázdný seznam i koncovou čárku bezprostředně před ')'.
 */
ASTNode *parse_params() {
  // Prázdný seznam parametrů -> rovnou vracíme řízení volajícímu
  if (current_token.type == TOKEN_RBRAC) {
    return NULL;
  }

  ASTDataType type;
  ASTNode *head = NULL;
  ASTNode *temp = NULL;

  while (1) {

    char *name = expect_identifier(); // Jméno parametru
    expect(TOKEN_COLON);              // očekáváme :

    // za : musí následovat int/string/double/unit
    type = ast_token_to_type(current_token.type);
    if (type != DATA_TYPE_EMPTY) {
      temp = check_alloc(ast_new_param(name, type));
      free(name);
      ast_append(&head, temp);
      advance();

    } else {
      free(name);
      fprintf(stderr, "Neocekavany token:%d (ocekavany:datový typ)\n",
              current_token.type);
      error_exit(2);
    }

    // Pokud následuje čárka, zpracujeme další parametr
    if (current_token.type == TOKEN_COMMA) {
      advance();
      if (current_token.type ==
          TOKEN_RBRAC) { // za "," může následovat rvovnou pravá závorka
        break;
      }
    } else {
      break;
    }
  }
  
  return head;
}

/*
 * Zpracuje seznam argumentů při volání funkce uvnitř závorek '(...)'.
 * Argumentem smí být pouze term:
 *   - identifikátor proměnné
 *   - číselný literál
 *   - String
 *   - Unit
 */
ASTNode *parse_call_args() {
  if (current_token.type == TOKEN_RBRAC) { // v případě prázdné funkce
    return NULL;
  }

  ASTNode *head = NULL;
  ASTNode *temp = NULL;
  char *name;
  TokenType op;
  int i_value;
  double d_value;

  while (1) {
    // Číselný literál s unárním znaménkem (např. -5)
    if (current_token.type == TOKEN_OP_MINUS ||
        current_token.type == TOKEN_OP_PLUS) {
          op = current_token.type;
      advance();
      if (current_token.type != TOKEN_LIT_INT &&
          current_token.type != TOKEN_LIT_DOUBLE) {
        fprintf(stderr,
                "Chyba 2: Za unarnim znamenkem v argumentu musi byt cislo\n");
        error_exit(2);
      }
      switch (current_token.type) {
        case TOKEN_LIT_INT:
          i_value = current_token.attribute.i_val;
          temp = check_alloc(ast_new_un_op(op, check_alloc(ast_new_int(i_value))));
          break;
        case TOKEN_LIT_DOUBLE:
          d_value = current_token.attribute.d_val;
          temp = check_alloc(ast_new_un_op(op, check_alloc(ast_new_double(d_value))));
          break;

        default:
          break;
      }
      advance();

      // String nebo identifikátor proměnné
    } else if (current_token.type == TOKEN_LIT_STRING ||
               current_token.type == TOKEN_IDENTIFIER) {
                name = current_token.attribute.s_val;
                switch (current_token.type) {
                  case TOKEN_LIT_STRING:
                    temp = check_alloc(ast_new_string(name));
                    free(name);
                    break;
                  case TOKEN_IDENTIFIER:
                    temp = check_alloc(ast_new_identifier(name));
                    free(name);
                    break;
                  default:
                    break;
                }
                advance();

      // Kladný číselný literál (Int / Double)
    } else if (current_token.type == TOKEN_LIT_DOUBLE ||
               current_token.type == TOKEN_LIT_INT) {
                switch (current_token.type) {
                  case TOKEN_LIT_DOUBLE:
                    d_value = current_token.attribute.d_val;
                    temp = check_alloc(ast_new_double(d_value));
                    break;
                  case TOKEN_LIT_INT:
                    i_value = current_token.attribute.i_val;
                    temp = check_alloc(ast_new_int(i_value));
                    break;
                  default:
                    break;
                }
                advance();

      // Literál hodnoty typu Unit: '()'
    } else if (current_token.type == TOKEN_LBRAC) {
      advance();
      expect(TOKEN_RBRAC);
      temp = check_alloc(ast_new_unit());

    
    } else if ((current_token.type == TOKEN_KW_TRUE ||
               current_token.type == TOKEN_KW_FALSE)) {
                temp = check_alloc(ast_new_bool(current_token.type == TOKEN_KW_TRUE));
                advance();

    }else {
      fprintf(stderr, "Chyba 2: argument obsahuje výraz");
      error_exit(2);
    }
    ast_append(&head, temp);
    // Konec seznamu argumentů, pokud nenásleduje čárka
    if (current_token.type != TOKEN_COMMA) {
      break;
    }
    advance();
    // Podpora koncové čárky před uzavírací závorkou ')'
    if (current_token.type == TOKEN_RBRAC) {
      break;
    }
  }
  return head;
}

/*
 * Zpracuje pravou stranu přiřazení, inicializace proměnné, příkazu return
 * nebo těla jednořádkové funkce.
 *
 * Pomocí lookaheadu rozlišuje:
 *   - volání funkce: pokud je aktuální token ID a hned za ním následuje '('
 *   - obecný výraz:  ve všech ostatních případech
 */
ASTNode *parse_expression_or_call() {
  ASTNode *head = NULL;
  char *name;

  if ((current_token.type == TOKEN_IDENTIFIER) &&
      (token_index < stream_ptr->length) &&
      stream_ptr->tokens[token_index].type == TOKEN_LBRAC) {
    // Větev pro volání funkce: id(argumenty)
    name = current_token.attribute.s_val;
    advance();
    expect(TOKEN_LBRAC);
    head = check_alloc(ast_new_func_call(name, parse_call_args()));
    free(name);
    expect(TOKEN_RBRAC);

  } else {
    // Větev pro obecný výraz
    head = parse_expression(&current_token);
  }
  expect_statement_end();
  return head;
}

/*
 * Zpracuje definici lokální proměnné:
 *   (val || var) id [: DatovýTyp] = výraz-nebo-volání
 */
ASTNode *parse_variable() {
  ASTNode *head = NULL;
  char* name;
  ASTDataType type = DATA_TYPE_EMPTY;
  bool isVar;

  if (current_token.type == TOKEN_KW_VAR) {
    isVar = 1;
  }else {
    isVar = 0;
  }

  advance(); // máme jistotu, že máme val/var, mmůžeme posunout
  name = expect_identifier();
  // Nepovinná anotace typu za dvojtečkou
  if (current_token.type == TOKEN_COLON) {
    advance();
    type = ast_token_to_type(current_token.type);
    if (type != DATA_TYPE_EMPTY) {

      advance();
    } else {
      free(name);
      fprintf(stderr, "Neocekavany token:%d (ocekavany datovy typ)\n",
              current_token.type);
      error_exit(2);
    }
  }

  expect(TOKEN_OP_ASSIGN); // poviné "="

  head = check_alloc(ast_new_var_decl(isVar, name, type, parse_expression_or_call()));
  free(name);
  return head;
}

/*
 * Zpracuje příkaz uvnitř bloku, který začíná identifikátorem.
 * Podle lookaheadu rozlišuje:
 *   1. Samostatný výraz (např. "result" na konci funkce nebo "x + 1") -> token
 * za ID není '(' ani '='
 *   2. Příkaz přiřazení ("x = výraz-nebo-volání") -> za ID je '='
 *   3. Samostatné volání funkce ("foo(arg1, arg2)") -> za ID je '('
 */
ASTNode *parse_assignment_or_call() {
  ASTNode *head = NULL;
  char *name;

  // Pokud za identifikátorem nenásleduje '(' ani '=' -> samostatně stojící
  // výraz
  if (token_index < stream_ptr->length &&
      stream_ptr->tokens[token_index].type != TOKEN_LBRAC &&
      stream_ptr->tokens[token_index].type != TOKEN_OP_ASSIGN) {
    head = parse_expression(&current_token);
    expect_statement_end();

  } else {

    name = expect_identifier(); // máme jistotu ID

    switch (current_token.type) {
    // Větev pro přiřazení hodnoty do proměnné: id = ...
    case TOKEN_OP_ASSIGN:
      advance();
      head = check_alloc(ast_new_assign(name, parse_expression_or_call()));
      free(name);
      break;

    // Větev pro volání funkce: id(...)
    case TOKEN_LBRAC:
      advance();
      head = check_alloc(ast_new_func_call(name, parse_call_args()));
      free(name);
      expect(TOKEN_RBRAC);
      expect_statement_end();
      break;

    default:
      free(name);
      fprintf(stderr, "Neocekavany token:%d (ocekavany: (/=)\n",
              current_token.type);
      error_exit(2);
    }
  }
  return head;
}

/*
 * Zpracuje funkci if
 * Rozlišuje zda je fe funkci else nebo else if a rekurzivně se kdyžtak volá
 */
ASTNode *parse_if() {
      ASTNode *head = NULL;
      ASTNode *cond = NULL;
      ASTNode *body_temp = NULL;
      ASTNode *else_temp = NULL;

      advance();
      cond = parse_expression(&current_token); // Podmínka (relační výraz)
      expect(TOKEN_KW_THEN);
      expect(TOKEN_EOL);
      skip_EOL();
      expect(TOKEN_BLOCK_START); // Začátek odsazeného bloku then
      body_temp = parse_block();
      expect(TOKEN_BLOCK_END); // Konec then

      skip_EOL();

      if (current_token.type == TOKEN_KW_ELSE) {
        advance();
        if (current_token.type == TOKEN_KW_IF) { // větev "else if"
          else_temp = parse_if();
        } else {                                 // klasické "else"
          expect(TOKEN_EOL);
          skip_EOL();
          expect(TOKEN_BLOCK_START);
          else_temp = parse_block();
          expect(TOKEN_BLOCK_END);
        }
      }

      head = check_alloc(ast_new_if(cond, body_temp, else_temp));
      return head;
}

/*
 * Zpracuje odsazený blok příkazů
 * Cyklus běží, dokud nenarazí na konec bloku nebo konec souboru
 */
ASTNode *parse_block() {
  ASTNode *head = NULL;
  ASTNode *temp = NULL;
  ASTNode *body_temp = NULL;


  while (current_token.type != TOKEN_BLOCK_END &&
         current_token.type != TOKEN_EOF) {

    switch (current_token.type) {
    // Prázdné řádky a oddělovače příkazů se přeskočí
    case TOKEN_EOL:
    case TOKEN_SEMICOLON:
      advance();
      continue;

    // pro tokeny Var/Val se řeší deklarace
    case TOKEN_KW_VAL:
    case TOKEN_KW_VAR:
      temp = parse_variable();
      break;

    // pro tokeny ID se řeší přiřazení/volání funkce
    case TOKEN_IDENTIFIER:
      temp = parse_assignment_or_call();
      break;

    // Podmíněnka: if <podmínka> then <EOL> <blok> else <EOL> <blok>
    case TOKEN_KW_IF:
      temp = parse_if();
      break;

    // Cyklus while: while <podmínka> do <EOL> <blok>
    case TOKEN_KW_WHILE:
      advance();
      temp = parse_expression(&current_token); // Podmínka cyklu
      expect(TOKEN_KW_DO);
      expect(TOKEN_EOL);
      skip_EOL();
      expect(TOKEN_BLOCK_START); // Začátek odsazeného těla cyklu
      body_temp = parse_block();
      temp = check_alloc(ast_new_while(temp, body_temp));
      expect(TOKEN_BLOCK_END); // Konec těla cyklu
      break;

    // Příkaz návratu z funkce: "return" || "return <výraz-nebo-volání>"
    case TOKEN_KW_RETURN:
      advance();
      if (current_token.type == TOKEN_EOL ||
          current_token.type == TOKEN_SEMICOLON) {
            temp = check_alloc(ast_new_return(NULL));
        advance();
        break;
      } else {
        temp = check_alloc(ast_new_return(parse_expression_or_call()));
        break;
      }

    // Samostatně stojící výraz (např. union || aritmetický výraz jako výsledek
    // funkce
    case TOKEN_LBRAC:
    case TOKEN_OP_MINUS:
    case TOKEN_OP_PLUS:
    case TOKEN_LIT_INT:
    case TOKEN_LIT_DOUBLE:
    case TOKEN_LIT_STRING:
    case TOKEN_KW_TRUE:
    case TOKEN_KW_FALSE:
    case TOKEN_NOT:
      temp = parse_expression(&current_token);
      expect_statement_end();
      break;

    default:
      fprintf(stderr, "Neocekavany token:%d (ocekavany: Prikaz bloku)\n",
              current_token.type);
      error_exit(2);
    }
    ast_append(&head, temp);
  }
  return head;
}

/*
 * Zpracuje definici funkce
 *   - jednořádková:  def id(parametry) [: typ] = výraz-nebo-volání
 *   - víceřádková:   def id(parametry) [: typ] = <EOL> <odsazený-blok>
 *  Parametr ismain -> příznak zda se jedná o @main
 */
ASTNode *parse_function(bool ismain) {
  ASTNode *node = NULL;
  ASTNode *params = NULL;
  ASTDataType type = DATA_TYPE_EMPTY;
  char *name;

  expect(TOKEN_KW_DEF); // očekáváme DEF

  name = expect_identifier();
  expect(TOKEN_LBRAC); // očekáváme (
  params = parse_params();
  expect(TOKEN_RBRAC); // očekáváme )

  // za závorkou může, ALE NEMUSÍ následovat : a typ funkce
  if (current_token.type == TOKEN_COLON) {
    advance();
    type = ast_token_to_type(current_token.type);
    if (type != DATA_TYPE_EMPTY) {
      
      advance();
    } else { // pokud je : musí následovat typ funkce
      free(name);
      fprintf(stderr, "Neocekavany token:%d (ocekavany datovy typ)\n",
              current_token.type);
      error_exit(2);
    }
  }

  // Povinné '=' před tělem funkce
  expect(TOKEN_OP_ASSIGN);

  // Pokud za '=' následuje konec řádku, jde o víceřádkové tělo (odsazený blok);
  // jinak jde o jednořádkovou definici funkce s jedním výrazem či voláním.
  if (current_token.type == TOKEN_EOL) {
    advance();
    skip_EOL();
    expect(TOKEN_BLOCK_START);
    node = check_alloc(ast_new_func_def(name, ismain, 0, params, type, parse_block()));
    free(name);
    expect(TOKEN_BLOCK_END);

  } else {
    node = check_alloc(ast_new_func_def(name, ismain, 1, params, type, parse_expression_or_call()));
    free(name);
  }
  return node;
}

/*
 * Zpracuje vstupní program
 * povinný prolog následovaný libovolným počtem globálních definic funkcí
 * (vstupní funkce může být uvozena anotací @main na stejném nebo předchozím
 * řádku).
 */
ASTNode *parse_program() {
  ASTNode *head = NULL;
  
  parse_prolog();

  while (current_token.type != TOKEN_EOF) {
    switch (current_token.type) {
    case TOKEN_EOL:
      skip_EOL();
      break;

    // Anotace vstupní funkce '@main' následovaná definicí 'def ...'
    case TOKEN_AT:
      advance();
      if (current_token.type == TOKEN_IDENTIFIER &&
          strcmp(current_token.attribute.s_val, "main") == 0) {
        free(current_token.attribute.s_val);
        advance();

        // '@main' může být na samostatném řádku před 'def'
        skip_EOL();
        if (current_token.type == TOKEN_KW_DEF) {
          ast_append(&head, parse_function(1));
        } else {
          fprintf(stderr, "Ocekavan 'def' za '@main'\n");
          error_exit(2);
        }

      } else {
        fprintf(stderr, "Syntakticka chyba 2: Ocekavano 'main' za '@'\n");
        error_exit(2);
      }
      break;

    case TOKEN_KW_DEF:
      ast_append(&head, parse_function(0));
      break;

    default:
      fprintf(stderr, "Syntakticka chyba na nejvyšší úrovni\n");
      error_exit(2);
    }
  }
  return check_alloc(ast_new_program(head));
}

/*
 * Vstupní bod parseru
 * Parametr stream -> Ukazatel na naplněný TokenStream z lexeru
 * Vrací 0, pokud je celý vstupní program syntakticky platný; při chybě volá
 * error_exit().
 */
ASTNode *parse(TokenStream *stream) {
  if (stream == NULL) {
    fprintf(stderr, "Parser dostal prázdný ukazatel\n");
    error_exit(99);
  }

  stream_ptr = stream;
  token_index = 0;

  advance();
  return parse_program();


}
