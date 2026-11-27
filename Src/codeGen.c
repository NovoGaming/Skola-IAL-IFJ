/*
* Projekt: Překladač jazyka IFJ26 (IFJ/IAL 2026/2027)
 * Autor:   Michal holoubek (x247006)
 */

#include "codeGen.h"
// #include "Common/SymTable/symtable.h"
// Include pres sym_vstack.h
#include "AST.h"
#include "logger.h"
#include "sym_vstack.h"
#include <errno.h>
#include <stdlib.h>
#include <string.h>

#define F_BIF_IN 1
#define F_BIF_OUT 2
#define F_BIF_BARE 4
#define F_BIF_IN_USE 8
#define F_BIF_CALL 16

#define BIF_SUBSTR 0
#define BIF_TOSTR 1
#define CRLF "\r\n"
// Kontrola navratove hodnoty: R1 obsahuje hodnotu nebo nil, nacti vychozi
// hodnotu do R2
#define RETCHECK(retval) CRLF "MOVE GF@temp2 " retval CRLF "CALL _IREADFIXRETV"
struct {
  char *name;
  int flags;
  ASTDataType ret_type;
  char *opcode;
} cg_builtin_functions[] = {
    {"subStr", F_BIF_CALL, DATA_TYPE_STRING, ""},
    {"toStr", F_BIF_CALL, DATA_TYPE_STRING, ""},
    {"print", F_BIF_IN, DATA_TYPE_EMPTY, "WRITE GF@temp1"},
    {"readLine", F_BIF_OUT, DATA_TYPE_STRING,
     "READ GF@temp1 string" RETCHECK("string@")},
    {"readInt", F_BIF_OUT, DATA_TYPE_INT,
     "READ GF@temp1 int" RETCHECK("int@0")},
    {"readDouble", F_BIF_OUT, DATA_TYPE_DOUBLE,
     "READ GF@temp1 float" RETCHECK("double@0")},
    {"readBoolean", F_BIF_OUT, DATA_TYPE_BOOL,
     "READ GF@temp1 bool" RETCHECK("bool@false")},
    {"ord", F_BIF_IN | F_BIF_OUT, DATA_TYPE_INT,
     "POPS GF@temp2" CRLF "STRI2INT GF@temp1 GF@temp2 GF@temp1" CRLF},
    {"toInt", F_BIF_BARE, DATA_TYPE_INT, "INT2FLOAT"},
    {"strLength", F_BIF_IN | F_BIF_OUT, DATA_TYPE_INT,
     "STRLEN GF@temp1 GF@temp1"},
    {"chr", F_BIF_BARE, DATA_TYPE_STRING, "INT2CHARS"},
};

#define EMIT(ctx, fmt, ...)                                                    \
  add_func_part(ctx, fmt "\r\n" __VA_OPT__(, ) __VA_ARGS__)

typedef struct {
  int level;
  char F_need_str;
  ASTNode *curr_func;
  int var_counter;
  int label_counter;
  Symtab *func_symtab;
  char *out_buf;
  int outb_limit;
  int outb_count;
  symbol_vstack vst[1];
} codegen_ctx;
// Inicializuj tabulku kontextu.
void clear_codegen_ctx(codegen_ctx *ctx) {
  ctx->F_need_str = 0;
  ctx->level = 0;
  ctx->curr_func = NULL;
  ctx->var_counter = 0;
  ctx->label_counter = 0;
  ctx->func_symtab = symtab_init(free);
  ctx->out_buf = NULL;
  ctx->outb_count = 0;
  ctx->outb_limit = 0;
  ctx->vst[0].level = 0;
}
#define WORKAHEAD_BUFFER 256
#define ALLOCAHEAD_CT 1024
// Pridej text do pracovniho bufferu.
//(Viz generovani fce).
void add_func_part(codegen_ctx *ctx, const char *fmt, ...) {
  va_list vfp_args;
  va_start(vfp_args, fmt);
  if (ctx->outb_count + WORKAHEAD_BUFFER > ctx->outb_limit) {
    ctx->out_buf = realloc(ctx->out_buf, ctx->outb_limit += ALLOCAHEAD_CT);
    if (ctx->out_buf == NULL)
      error_compilation("Out of memory");
  }
  int ct = vsnprintf(ctx->out_buf + ctx->outb_count, WORKAHEAD_BUFFER, fmt,
                     vfp_args);
  if (ct < 0) {
    if (ctx->out_buf == NULL)
      error_compilation("vsnprintf:%s", strerror(errno));
  }
  ctx->outb_count += ct;
  va_end(vfp_args);
}
// Posli obsah bufferu ven.
void fpart_flush(codegen_ctx *ctx) {
  fwrite(ctx->out_buf, 1, ctx->outb_count, stdout);
  ctx->outb_count = 0;
}

// Preved volani vestavene fce na retez instrukci
ASTDataType emitBIF(codegen_ctx *C, const char *s) {
  for (int i = 0;
       i < sizeof(cg_builtin_functions) / sizeof(*cg_builtin_functions); i++) {
    if (strcmp(cg_builtin_functions[i].name, s) == 0) {
      cg_builtin_functions[i].flags |= F_BIF_IN_USE;
      int flags = cg_builtin_functions[i].flags;
      if (flags & F_BIF_CALL) {
        EMIT(C, "CALL _I%s", s);
      } else {
        if (flags & F_BIF_IN)
          EMIT(C, "POPS GF@temp1");
        EMIT(C, "%s", cg_builtin_functions[i].opcode);
        if (flags & F_BIF_OUT)
          EMIT(C, "PUSHS GF@temp1");
      }
      DEBUG_ERR("activated BIF %i: %s", i, s);
      return cg_builtin_functions[i].ret_type;
    }
  }
  error_compilation("Missing BIF %s\r\n", s);
  return DATA_TYPE_EMPTY;
}

// Problem: IFJcode26 nepodporuje pristup do ramcu nad nami.
// Tzn. vytvoreni ramce zrusi pristup do ramce, ktery se presunul na LF zasobnik
// (pres PUSHFRAME). Reseni: Lokalni ramec se pouziva pouze pro funkce. Promenne
// se behem prekladu prejmenuji na automaticky nazev. Vsechny promenne
// nadefinujeme na zacatku funkce. (protoze definovat ve smycce zpusobi pad)
char *codegen_symtab_rename_and_store(codegen_ctx *ct, char *name,
                                      ASTNode *se) {
  char temp[64];
  snprintf(temp, 64, "var%i", ct->var_counter++);
  DEBUG_INFO("Installing %s as %s", name, temp);
  // vst_operate si udela kopii temp uvnitr
  vst_operate(ct->vst, name, se, temp);
  // vracime o uroven nahoru
  return strdup(temp);
}

void generate_block(codegen_ctx *C, ASTNode *node, int in_func);
ASTDataType generate_expr(codegen_ctx *C, ASTNode *node);

void generate_vardecl(codegen_ctx *C, ASTNode *node) {
  char *new_sym =
      codegen_symtab_rename_and_store(C, node->data.declaration.name, node);
  if (node->data.declaration.init) {
    generate_expr(C, node->data.declaration.init);
    EMIT(C, "POPS LF@%s", new_sym);
  }
  free(new_sym);
}

const char *binops[] = {"ADDS", "SUBS", "MULS", "DIVS", "ANDS", "ORS"};

// Vygeneruj vyraz a vrat typ.
ASTDataType generate_expr(codegen_ctx *C, ASTNode *node) {
  ASTDataType typ = DATA_TYPE_EMPTY, typ2;
  switch (node->type) {
  case AST_LIT_INT:
    EMIT(C, "PUSHS int@%i", node->data.int_val);
    return DATA_TYPE_INT;
  case AST_LIT_UNIT:
    // nedela nic
    return DATA_TYPE_UNIT;
  case AST_LIT_STRING:
    // Misto EMIT pouzivame add_func_part, protoze EMIT ukoncuje novym radkem
    add_func_part(C, "PUSHS string@");
    for (int i = 0; node->data.string_val[i] != 0; i++) {
      char ch = node->data.string_val[i];
      if (ch >= 0x21 && ch < 0x7f && ch != '\\' && ch != '#')
        add_func_part(C, "%c", ch);
      else
        add_func_part(C, "\\%03i", (unsigned char)ch);
    }
    add_func_part(C, "\r\n");
    return DATA_TYPE_STRING;
  case AST_LIT_DOUBLE:
    EMIT(C, "PUSHS float@%a", node->data.double_val);
    return DATA_TYPE_DOUBLE;
    break;
  case AST_BOOL_TRUE:
    EMIT(C, "PUSHS bool@true");
    return DATA_TYPE_BOOL;
  case AST_BOOL_FALSE:
    EMIT(C, "PUSHS bool@false");
    return DATA_TYPE_BOOL;
    // Binarni operace
  case AST_BIN_OP: {
    TokenType tok = node->data.bin_op.op;
    typ = generate_expr(C, node->data.bin_op.left);
    //"Zkratujici" (short-circuit) logicke operace:
    // EXPR 1 na zasobniku.
    // Presun do R1; pokud zrychlujeme, preskocime cely expr2.
    // Expr2 si hodnotu ulozi taky do R1, aby se po preskoceni hodnota vratila
    // na zasobnik
    if (tok == TOKEN_OP_AND) {
      EMIT(C, "POPS GF@temp1");
      int ix = C->label_counter++;
      EMIT(C, "JUMPIFEQ _COP_%i GF@temp1 bool@false", ix);
      generate_expr(C, node->data.bin_op.right);
      EMIT(C, "POPS GF@temp1");
      EMIT(C, "LABEL _COP_%i", ix);
      EMIT(C, "PUSHS GF@temp1");
      return typ;
    }
    if (tok == TOKEN_OP_OR) {
      EMIT(C, "POPS GF@temp1");
      int ix = C->label_counter++;
      EMIT(C, "JUMPIFEQ _COP_%i GF@temp1 bool@true", ix);
      generate_expr(C, node->data.bin_op.right);
      EMIT(C, "POPS GF@temp1");
      EMIT(C, "LABEL _COP_%i", ix);
      EMIT(C, "PUSHS GF@temp1");
      return typ;
    }
    // Deleni bere jen plovouci carku.

    if (tok == TOKEN_OP_DIV && typ == DATA_TYPE_INT) {
      EMIT(C, "INT2FLOATS");
      typ = DATA_TYPE_DOUBLE;
    }
    typ2 = generate_expr(C, node->data.bin_op.right);
    if (tok == TOKEN_OP_DIV && typ2 == DATA_TYPE_INT) {
      EMIT(C, "INT2FLOATS");
      typ2 = DATA_TYPE_DOUBLE;
    }
    DEBUG_INFO("%i\r\n", typ);
    if (typ == DATA_TYPE_INT && typ2 == DATA_TYPE_DOUBLE) {
      // potreba upravit prvek pod vrchem zasobniku. Schovame do R1
      EMIT(C, "POPS GF@temp1");
      EMIT(C, "INT2FLOATS");
      EMIT(C, "PUSHS GF@temp1");
      typ = DATA_TYPE_DOUBLE;
    }
    // upravujeme vrchol zasobniku
    if (typ == DATA_TYPE_DOUBLE && typ2 == DATA_TYPE_INT) {
      EMIT(C, "INT2FLOATS");
    }
    // CONCAT neumi zasobnikovou verzi :(
    if (tok == TOKEN_OP_PLUS && typ == DATA_TYPE_STRING) {
      EMIT(C, "CALL CONCATS");
      C->F_need_str = 1;
      // Normalni operace
    } else if (tok >= TOKEN_OP_PLUS && tok <= TOKEN_OP_DIV) {
      EMIT(C, "%s", binops[tok - TOKEN_OP_PLUS]);
    } else {
      // Porovnavaci operace.
      switch (tok) {
      case TOKEN_EQ:
        EMIT(C, "EQS");
        break;
      case TOKEN_NEQ:
        EMIT(C, "EQS");
        EMIT(C, "NOTS");
        break;
      case TOKEN_LT:
        EMIT(C, "LTS");
        break;
      case TOKEN_GTE:
        EMIT(C, "LTS");
        EMIT(C, "NOTS");
        break;
      case TOKEN_GT:
        EMIT(C, "GTS");
        break;
      case TOKEN_LTE:
        EMIT(C, "GTS");
        EMIT(C, "NOTS");
        break;
      default:
        error_compilation("Unexpected token %i\r\n", tok);
      }
    }
  }
    return typ;
    break;
  case AST_UNARY_OP:
    if (node->data.un_op.op == TOKEN_OP_MINUS) {
      // a = -b; implementujeme a = 0 - b
      EMIT(C, "PUSHS int@0");
      typ = generate_expr(C, node->data.un_op.right); // TODO
      EMIT(C, "SUBS");
    } else if (node->data.un_op.op == TOKEN_NOT) {
      // token NOT
      typ = generate_expr(C, node->data.un_op.right); // TODO
      EMIT(C, "NOTS");
    }
    return typ;
  case AST_IDENTIFIER: {
    SymtabEntry *se =
        vst_operate(C->vst, node->data.identifier_name, NULL, NULL);
    EMIT(C, "PUSHS LF@%s", se->name);
    if (se->node->type == AST_PARAM) {
      return se->node->data.param.data_type;
    } else { // mela by byt definice
      return se->node->data.declaration.data_type;
    }
  } break;
  // volani
  case AST_FUNC_CALL: {
    // vsechno na zasobnik
    ASTNode *cur = node->data.func_call.args;
    while (cur) {
      generate_expr(C, cur);
      cur = cur->next;
    }
    DEBUG_INFO("calling %s", node->data.func_call.name);
    // Codegen nema vestavene funkce v tabulce. Takze pokud kod prosel
    // semantikou a chybi polozka, jde o VF
    SymtabEntry *se =
        symtab_access(C->func_symtab, node->data.func_call.name, NULL);
    if (se == NULL) {
      return emitBIF(C, node->data.func_call.name);
    } else
      EMIT(C, "CALL _F%s", node->data.func_call.name);
    return se->node->data.func_def.func_return_type;
  } break;
  default:
    error_compilation("TODO expr implement %i", node->type);
    return DATA_TYPE_EMPTY;
  }
}

void generate_block(codegen_ctx *C, ASTNode *node, int in_func) {
  ASTNode *curr = node;
  ASTDataType type = DATA_TYPE_EMPTY;
  while (curr) {
    switch (curr->type) {
    case AST_VAR_DECL:
      generate_vardecl(C, curr);
      break;
    case AST_ASSIGN: {
      generate_expr(C, curr->data.assign.value);
      EMIT(C, "POPS LF@%s",
           vst_operate(C->vst, curr->data.assign.name, NULL, NULL)->name);
    } break;
    case AST_WHILE: {
      int L = vst_push(C->vst);
      int ix = C->label_counter++;
      EMIT(C, "JUMP _EIPT%i", ix);
      EMIT(C, "LABEL _LOOP%i", ix);
      generate_block(C, curr->data.if_stmt.then_body, 0);
      EMIT(C, "LABEL _EIPT%i", ix);
      generate_expr(C, curr->data.if_stmt.cond);
      EMIT(C, "PUSHS bool@true");
      EMIT(C, "JUMPIFEQS _LOOP%i", ix);

      vst_restore(C->vst, L);
    } break;
    case AST_IF:
      // Jednoduche - podminka, skok-na-nepravdu, PAK blok, skok-na-konec, JINAK
      // blok
      {
        int L = vst_push(C->vst);
        int ix = C->label_counter++;
        generate_expr(C, curr->data.if_stmt.cond);
        EMIT(C, "PUSHS bool@true");
        EMIT(C, "JUMPIFNEQS _IFLF%i", ix);
        generate_block(C, curr->data.if_stmt.then_body, 0);
        EMIT(C, "JUMP _IFLN%i", ix);
        EMIT(C, "LABEL _IFLF%i", ix);
        generate_block(C, curr->data.if_stmt.else_body, 0);
        EMIT(C, "LABEL _IFLN%i", ix);

        vst_restore(C->vst, L);
      }
      break;
    case AST_RETURN:
      //"Insanity check" - pokud tato podminka spusti, neco je velmi, velmi
      // spatne
      if (C->curr_func == NULL)
        error_compilation("RETURN outside func?");
      {
        generate_expr(C, curr->data.return_stmt.return_value);
      }
      break;
    case AST_LIT_UNIT:
      break;
    default:
      // Nemelo by spustit
      if (!in_func && curr->type != AST_FUNC_CALL)
        error_compilation("Not last-node return?? %i", curr->type);
      generate_expr(C, curr);
    }
    curr = curr->next;
  }
}
// Generovani funkci
// Protoze vsechny promenne definujeme na zacatku fce, potrebujeme nejdriv
// vsechny najit. Reseni: vygenerujeme kod do bufferu, vygenerujeme zbytek fce a
// vysypeme buffer do vystupu
void generate_funcdef(codegen_ctx *C, ASTNode *node) {
  // assert
  ASTNode *pv_func = C->curr_func;
  C->curr_func = node;
  int L = vst_push(C->vst);
  DEBUG_INFO("Declaring %s", node->data.func_def.name);
  SymtabEntry *se = malloc(sizeof(*se));
  se->name = NULL;
  se->node = node;
  symtab_access(C->func_symtab, node->data.func_def.name, se);
  // zahlavi funkce (navesti, ramec, promenne pozdeji)
  printf("LABEL _F%s\r\n", node->data.func_def.name);
  printf("CREATEFRAME\r\n");
  printf("PUSHFRAME\r\n");
  // Definujeme parametry jako promenne
  ASTNode *param = node->data.func_def.params;
  while (param) {
    // generate_vardecl(C, param);
    DEBUG_WARN("def %s", param->data.param.name);
    char *name =
        codegen_symtab_rename_and_store(C, param->data.param.name, param);
    //    EMIT(C, "DEFVAR LF@%s", param->data.param.name);
    EMIT(C, "POPS LF@%s", name);
    free(name);
    param = param->next;
  }
  // Blok se pres EMIT posle do bufferu v codegen_ctx
  generate_block(C, node->data.func_def.body, 1);
  // Mame vse: vygenerujeme promenne
  for (int i = 0; i < C->var_counter; i++) {
    printf("DEFVAR LF@var%i\r\n", i);
  }
  C->var_counter = 0;
  vst_restore(C->vst, L);
  // pripojime na konec bufferu zapati fce
  if (node->data.func_def.is_main) {
    EMIT(C, "EXIT int@0");
  } else {
    EMIT(C, "POPFRAME");
    EMIT(C, "RETURN");
    EMIT(C, "");
  }
  // a vysypeme
  fpart_flush(C);
  C->curr_func = pv_func; // Priprava pro zanorene fce
}
// Progam je seznam fci - vyuzijeme
void generate_program(codegen_ctx *C, ASTNode *node) {
  ASTNode *nd = node->data.program.function;
  while (nd) {
    generate_funcdef(C, nd);
    nd = nd->next;
  }
}
// Vygeneruj nebo skonci
void generate_code(ASTNode *node, char *main_name) {
  codegen_ctx context;
  codegen_ctx *C = &context;
  clear_codegen_ctx(C);
  // Vygeneruj zahlavi souboru: priznak architektury, definice R1/R2 a skok na
  // @main
  printf(
      ".IFJcode26\r\n\r\nDEFVAR GF@temp1\r\nDEFVAR GF@temp2\r\nJUMP _F%s\r\n",
      main_name);
  // program
  generate_program(&context, node);
  // Vestavene fce:
  if (cg_builtin_functions[BIF_SUBSTR].flags &
      F_BIF_IN_USE) {          // Potrebujeme subStr?
    EMIT(C, "LABEL _IsubStr"); // ano, navesti
    EMIT(C, "CREATEFRAME");    // a ramec: nepotrebujeme ukladat na zasobnik
    EMIT(C, "DEFVAR TF@end");  // Prolog funkce
    EMIT(C, "DEFVAR TF@start");
    EMIT(C, "DEFVAR TF@value");
    EMIT(C, "POPS TF@end");
    EMIT(C, "POPS TF@start"); // Poznamka: pokud start >0 a end >= start, end >=
                              // 0. Nemusime testovat.
    EMIT(C, "POPS TF@value");
    EMIT(C, "STRLEN GF@temp1 TF@value");
    EMIT(C, "GT GF@temp2 TF@end GF@temp1");   // end > #n
    EMIT(C, "LT GF@temp1 TF@start GF@temp1"); // start >= #n
    EMIT(C, "NOT GF@temp1 GF@temp1");
    EMIT(C, "OR GF@temp2 GF@temp2 GF@temp1");
    EMIT(C, "LT GF@temp1 TF@start int@0"); // start < 0
    EMIT(C, "OR GF@temp2 GF@temp2 GF@temp1");
    EMIT(C, "LT GF@temp1 TF@end TF@start");   // end < start
    EMIT(C, "OR GF@temp2 GF@temp2 GF@temp1"); // Pokud jedna z podminek
                                              // spustila, jeden z parametru je
                                              // spatny a R2 obsahuje TRUE.
    EMIT(C, "MOVE GF@temp1 string@"); // Pripravime R1 bude vystupni retezec
    EMIT(C, "JUMPIFNEQ _IsubStr_LOOP_EP GF@temp2 bool@true"); // R2 = false ->
                                                              // Zacneme smycku
                                                              // podminkou pro
                                                              // start = end
    EMIT(C, "EXIT int@40"); // Doslo k chybe, panika!

    EMIT(C, "LABEL _IsubStr_LOOP");                // Smycka
    EMIT(C, "GETCHAR GF@temp2 TF@value TF@start"); // Vezmeme znak z value na
                                                   // pozici start
    EMIT(C, "CONCAT GF@temp1 GF@temp1 GF@temp2");  // a pripojime na konec R1
    EMIT(C, "ADD TF@start TF@start int@1"); // Posuneme pozici start doprava
    EMIT(C, "LABEL _IsubStr_LOOP_EP");      // (zaciname podminkou)
    EMIT(C, "JUMPIFNEQ _IsubStr_LOOP TF@start TF@end"); // Lisi se -> opakovat
    EMIT(C, "PUSHS GF@temp1"); // Dej retezec (R1) na zasobnik a skonci
    EMIT(C, "RETURN");
    // T1 = start < 0 || start > end ->!T = end >= start >= 0
    // T2 = end > start
    // T2 = #value
    // T2 = end > #value
  }
  if (cg_builtin_functions[BIF_TOSTR].flags & F_BIF_IN_USE) {
    EMIT(C, "LABEL _ItoStr");
    EMIT(C, "CREATEFRAME");
    EMIT(C, "DEFVAR TF@value");
    EMIT(C, "DEFVAR TF@typval");
    EMIT(C, "POPS TF@value");
    EMIT(C, "PUSHS TF@value"); // Typ -> typval; projdi vsecnhy typy a neco
                               // vyber
    EMIT(C, "TYPE TF@typval TF@value");
    //	EMIT(C,"DPRINT TF@typval");				//Retezec "Pokud
    // typ = X, vrat Y".
    EMIT(C, "JUMPIFEQ _ItoStr_INT TF@typval string@int");
    EMIT(C, "JUMPIFEQ _ItoStr_FLT TF@typval string@float");
    EMIT(C, "JUMPIFEQ _ItoStr_STR TF@typval string@string");
    EMIT(C, "POPS TF@value"); // zahodit
    EMIT(C, "JUMPIFEQ _ItoStr_NIL TF@typval string@nil");
    // assert BOOL
    EMIT(C, "JUMPIFEQ _ItoStr_FALSE TF@value bool@false");
    EMIT(C, "PUSHS string@true");
    EMIT(C, "RETURN");
    EMIT(C, "LABEL _ItoStr_INT");
    EMIT(C, "INT2STRS");
    EMIT(C, "RETURN");
    EMIT(C, "LABEL _ItoStr_FLT");
    EMIT(C, "FLOAT2STRS");
    EMIT(C, "LABEL _ItoStr_STR");
    EMIT(C, "RETURN");
    EMIT(C, "LABEL _ItoStr_NIL");
    EMIT(C, "PUSHS string@nil");
    EMIT(C, "RETURN");
    EMIT(C, "LABEL _ItoStr_FALSE");
    EMIT(C, "PUSHS string@false");
    EMIT(C, "RETURN");
    // T1 = start < 0 || start > end ->!T = end >= start >= 0
    // T2 = end > start
    // T2 = #value
    // T2 = end > #value
  }
  if (context.F_need_str) {
    EMIT(C, "LABEL CONCATS");
    EMIT(C, "POPS GF@temp2");
    EMIT(C, "POPS GF@temp1");
    EMIT(C, "CONCAT GF@temp1 GF@temp1 GF@temp2");
    EMIT(C, "PUSHS GF@temp1");
    EMIT(C, "RETURN");
  }
  // READ instrukce vraci nil, ne vychozi hodnotu.
  // Subrutina: pokud R1 = null, R2 -> R1.
  EMIT(C, "LABEL _IREADFIXRETV");
  EMIT(C, "JUMPIFNEQ _IREADFIXRETV_RET GF@temp1 nil@nil");
  EMIT(C, "MOVE GF@temp1 GF@temp2");
  EMIT(C, "LABEL _IREADFIXRETV_RET");
  EMIT(C, "RETURN");
  symtab_destruct(C->func_symtab);
  // vypust vestavene fce a uvolni buffer
  fpart_flush(C);
  free(C->out_buf);
}
