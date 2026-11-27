/// Modified semantic routine,
#include "codeGen.h"
// #include "Common/SymTable/symtable.h"
// Included via vstack
#include "AST.h"
#include "logger.h"
#include "sym_vstack.h"
#include <errno.h>
#include <stdlib.h>
#include <string.h>

#define F_BIF_IN 1
#define F_BIF_OUT 2
// Bare has been replaced with "CPU registers" (globals temp1 / temp2)
#define F_BIF_BARE 4
#define F_BIF_IN_USE 8
#define F_BIF_CALL 16



#define BIF_SUBSTR 0
#define BIF_TOSTR 1
#define CRLF "\r\n"
#define RETCHECK(retval) CRLF "MOVE GF@temp2 " retval CRLF "CALL _IREADFIXRETV"
struct {
  char *name;
  int flags;
  ASTDataType ret_type;
  char *opcode;
} cg_builtin_functions[] = {
    {"subStr", F_BIF_CALL, DATA_TYPE_STRING, ""},           // 7
    {"toStr", F_BIF_CALL, DATA_TYPE_STRING, ""},            // 8
    {"print", F_BIF_IN, DATA_TYPE_EMPTY, "WRITE GF@temp1"}, // 0
    {"readLine", F_BIF_OUT, DATA_TYPE_STRING,
     "READ GF@temp1 string" RETCHECK("string@")}, // 1
    {"readInt", F_BIF_OUT, DATA_TYPE_INT,
     "READ GF@temp1 int" RETCHECK("int@0")}, // 2
    {"readDouble", F_BIF_OUT, DATA_TYPE_DOUBLE,
     "READ GF@temp1 float" RETCHECK("double@0")}, // 3
    {"readBoolean", F_BIF_OUT, DATA_TYPE_BOOL,
     "READ GF@temp1 bool" RETCHECK("bool@false")}, // 4
    {"ord", F_BIF_IN | F_BIF_OUT, DATA_TYPE_INT,
     "POPS GF@temp2" CRLF "STRI2INT GF@temp1 GF@temp2 GF@temp1" CRLF},
    {"toInt", F_BIF_BARE, DATA_TYPE_INT, "INT2FLOAT"}, // 5
    {"strLength", F_BIF_IN | F_BIF_OUT, DATA_TYPE_INT,
     "STRLEN GF@temp1 GF@temp1"},                       // 6
    {"chr", F_BIF_BARE, DATA_TYPE_STRING, "INT2CHARS"}, // 5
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

void fpart_flush(codegen_ctx *ctx) {
  fwrite(ctx->out_buf, 1, ctx->outb_count, stdout);
  ctx->outb_count = 0;
}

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

char *codegen_symtab_rename_and_store(codegen_ctx *ct, char *name,
                                      ASTNode *se) {
  //  char *T1 = *name;
  char temp[64];
  snprintf(temp, 64, "var%i", ct->var_counter++);
  DEBUG_INFO("Installing %s as %s", name, temp);
  // strdup(temp) uvnitr
  vst_operate(ct->vst, name, se, temp);
  return strdup(temp);
}

void generate_block(codegen_ctx *C, ASTNode *node, int in_func);
ASTDataType generate_expr(codegen_ctx *C, ASTNode *node);

void generate_vardecl(codegen_ctx *C, ASTNode *node) {
  // assert_node_type(node, AST_VAR_DECL);
  char *new_sym =
      codegen_symtab_rename_and_store(C, node->data.declaration.name, node);
  //  EMIT(C,"DEFVAR LF@%s", node->data.declaration.name);
  if (node->data.declaration.init) {
    generate_expr(C, node->data.declaration.init);
    EMIT(C, "POPS LF@%s", new_sym);
  }
  free(new_sym);
}

const char *binops[] = {"ADDS", "SUBS", "MULS", "DIVS","ANDS","ORS"};
/*
const char *getvar(codegen_ctx *C, char *nd) {
  SymtabEntry *se = vst_operate(C->vst, nd, NULL);
  if (se == NULL)
    error_compilation("Name lookup error???");
  else
    return se->data.declaration.name;
  return NULL;
}*/

ASTDataType generate_expr(codegen_ctx *C, ASTNode *node) {
  ASTDataType typ, typ2;
  switch (node->type) {
  case AST_LIT_INT:
    EMIT(C, "PUSHS int@%i", node->data.int_val);
    return DATA_TYPE_INT;
  case AST_LIT_UNIT:
    // no-op
    return DATA_TYPE_UNIT;
  case AST_LIT_STRING:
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
  case AST_BIN_OP: {
    TokenType tok = node->data.bin_op.op;
    typ = generate_expr(C, node->data.bin_op.left);
    if(tok == TOKEN_OP_AND){
	    EMIT(C,"POPS GF@temp1");
      	int ix = C->label_counter++;
	    EMIT(C,"JUMPIFEQ _COP_%i GF@temp1 bool@false",ix);
    	    typ2 = generate_expr(C, node->data.bin_op.right);
	    EMIT(C,"POPS GF@temp1");
	    EMIT(C,"LABEL _COP_%i",ix);
	    EMIT(C,"PUSHS GF@temp1");
	    return typ;
    }
    if(tok == TOKEN_OP_OR){
	    EMIT(C,"POPS GF@temp1");
      	int ix = C->label_counter++;
	    EMIT(C,"JUMPIFEQ _COP_%i GF@temp1 bool@true",ix);
    	    typ2 = generate_expr(C, node->data.bin_op.right);
	    EMIT(C,"POPS GF@temp1");
	    EMIT(C,"LABEL _COP_%i",ix);
	    EMIT(C,"PUSHS GF@temp1");
	    return typ;
    }

    if(tok == TOKEN_OP_DIV && typ == DATA_TYPE_INT){
	    EMIT(C,"INT2FLOATS");
	    typ = DATA_TYPE_DOUBLE;
    }
    typ2 = generate_expr(C, node->data.bin_op.right);
    if(tok == TOKEN_OP_DIV && typ2 == DATA_TYPE_INT){
	    EMIT(C,"INT2FLOATS");
	    typ2 = DATA_TYPE_DOUBLE;
    }
    DEBUG_INFO("%i\r\n", typ);
    if (typ == DATA_TYPE_INT && typ2 == DATA_TYPE_DOUBLE) {
      // potreba prevest a prohodit. Pouzijeme R1
      EMIT(C, "POPS GF@temp1");
      EMIT(C, "INT2FLOATS");
      EMIT(C, "PUSHS GF@temp1");
      tok = DATA_TYPE_DOUBLE;
    }
    if (typ == DATA_TYPE_DOUBLE && typ2 == DATA_TYPE_INT) {
      EMIT(C, "INT2FLOATS");
    }
    if (tok == TOKEN_OP_PLUS && typ == DATA_TYPE_STRING) {
      EMIT(C, "CALL CONCATS");
      C->F_need_str = 1;
    } else if (tok >= TOKEN_OP_PLUS && tok <= TOKEN_OP_DIV) {
      EMIT(C, "%s", binops[tok - TOKEN_OP_PLUS]);
    } else {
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
    // emit_stackop(node->data.bin_op.op);
    break;
  case AST_UNARY_OP:
    if(node->data.un_op.op == TOKEN_OP_MINUS){
	    // assert_last_node(node);
	    EMIT(C, "PUSHS int@0");
	    typ = generate_expr(C, node->data.un_op.right); // TODO
	    EMIT(C, "SUBS");
    }else if(node->data.un_op.op == TOKEN_NOT){ // token NOT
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
    } else { // assume == vardef
      return se->node->data.declaration.data_type;
    }
  } break;
    // assert_last_node(node);
    //    return get_var_type(frame_operate(C, node->data.identifier_name,
    //    NULL));
  case AST_FUNC_CALL: {
    ASTNode *cur = node->data.func_call.args;
    while (cur) {
      generate_expr(C, cur);
      cur = cur->next;
    }
    DEBUG_INFO("calling %s", node->data.func_call.name);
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
  ASTDataType type = DATA_TYPE_EMPTY; // TODO: bugs?
  while (curr) {
    switch (curr->type) {
    case AST_VAR_DECL:
      generate_vardecl(C, curr);
      break;
    case AST_ASSIGN: {
      // check_assign(C, curr);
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
      //      check_if(C, curr);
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
      // check last node?
      if (C->curr_func == NULL)
        error_compilation("RETURN outside func?");
      {
        generate_expr(C, curr->data.return_stmt.return_value);
        // ASTDataType t2 = C->curr_func->data.func_def.func_return_type;
        // if (t1 != t2 && !(t1 == DATA_TYPE_INT && t2 == DATA_TYPE_DOUBLE))
        // error_type_mismatch(
        //     "Spatny navratovy typ: vracime %s, funkce vraci %s",
        //     dataname(t1), dataname(t2));
      }
      break;
    case AST_LIT_UNIT:
      break;
    default:
      //       assert_last_node(curr);
      if (!in_func && curr->type != AST_FUNC_CALL)
        error_compilation("Not last-node return?? %i", curr->type);
      generate_expr(C, curr);
      // print_message(99, verbosity_errors, "gblk: Unhandled type %i\r\n",
      // curr->type);
    }
    curr = curr->next;
  }
}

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
  printf("LABEL _F%s\r\n", node->data.func_def.name);
  printf("CREATEFRAME\r\n");
  printf("PUSHFRAME\r\n");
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
  generate_block(C, node->data.func_def.body, 1);
  for (int i = 0; i < C->var_counter; i++) {
    printf("DEFVAR LF@var%i\r\n", i);
  }
  C->var_counter = 0;
  vst_restore(C->vst, L);
  if (node->data.func_def.is_main) {
    EMIT(C, "EXIT int@0");
  } else {
    EMIT(C, "POPFRAME");
    EMIT(C, "RETURN");
    EMIT(C, "");
  }
  fpart_flush(C);
  C->curr_func = pv_func;
}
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
  printf(
      ".IFJcode26\r\n\r\nDEFVAR GF@temp1\r\nDEFVAR GF@temp2\r\nJUMP _F%s\r\n",
      main_name);
  generate_program(&context, node);
  // emit BIFs
  if (cg_builtin_functions[BIF_SUBSTR].flags & F_BIF_IN_USE) {
    EMIT(C, "LABEL _IsubStr");
    EMIT(C, "CREATEFRAME");
    EMIT(C, "DEFVAR TF@end");
    EMIT(C, "DEFVAR TF@start");
    EMIT(C, "DEFVAR TF@value");
    EMIT(C, "POPS TF@end");
    EMIT(C, "POPS TF@start");
    EMIT(C, "POPS TF@value");
    EMIT(C, "STRLEN GF@temp1 TF@value");
    EMIT(C, "GT GF@temp2 TF@end GF@temp1");   // t2 = end > #n
    EMIT(C, "LT GF@temp1 TF@start GF@temp1"); // t1 = start < #n
    EMIT(C, "NOT GF@temp1 GF@temp1");         // T1 = !T1 = start >= #n
    EMIT(C, "OR GF@temp2 GF@temp2 GF@temp1"); // T2 |= T1
    EMIT(C, "LT GF@temp1 TF@start int@0");
    EMIT(C, "OR GF@temp2 GF@temp2 GF@temp1");
    EMIT(C, "LT GF@temp1 TF@end TF@start");
    EMIT(C, "OR GF@temp2 GF@temp2 GF@temp1");
    EMIT(C, "MOVE GF@temp1 string@"); // t1 = empty str
    EMIT(C, "JUMPIFNEQ _IsubStr_LOOP_EP GF@temp2 bool@true");
    EMIT(C, "EXIT int@40");
    EMIT(C, "LABEL _IsubStr_LOOP");
    EMIT(C, "GETCHAR GF@temp2 TF@value TF@start");
    EMIT(C, "CONCAT GF@temp1 GF@temp1 GF@temp2");
    EMIT(C, "ADD TF@start TF@start int@1");
    EMIT(C, "LABEL _IsubStr_LOOP_EP");
    EMIT(C, "JUMPIFNEQ _IsubStr_LOOP TF@start TF@end");
    EMIT(C, "PUSHS GF@temp1");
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
    EMIT(C, "PUSHS TF@value");
    EMIT(C, "TYPE TF@typval TF@value");
    //	EMIT(C,"DPRINT TF@typval");
    EMIT(C, "JUMPIFEQ _ItoStr_INT TF@typval string@int");
    EMIT(C, "JUMPIFEQ _ItoStr_FLT TF@typval string@float");
    EMIT(C, "JUMPIFEQ _ItoStr_STR TF@typval string@string");
    EMIT(C, "POPS TF@value"); // zahodit
    EMIT(C, "JUMPIFEQ _ItoStr_NIL TF@typval string@nil");
    // assert BOOL
    EMIT(C, "JUMPIFEQ _ItoStr_FALSE TF@typval bool@false");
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
  EMIT(C, "LABEL _IREADFIXRETV");
  EMIT(C, "JUMPIFNEQ _IREADFIXRETV_RET GF@temp1 nil@nil");
  EMIT(C, "MOVE GF@temp1 GF@temp2");
  EMIT(C, "LABEL _IREADFIXRETV_RET");
  EMIT(C, "RETURN");
  symtab_destruct(C->func_symtab);
  // free
  fpart_flush(C);
  free(C->out_buf);
}
