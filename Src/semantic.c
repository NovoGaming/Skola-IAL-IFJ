#include "semantic.h"
#include "AST.h"
#include "logger.h"
#include "sym_vstack.h"
#include <stdlib.h>
char *names[] = {
    "AST_PROGRAM",   "AST_FUNC_DEF",   "AST_PARAM",      "AST_VAR_DECL",
    "AST_ASSIGN",    "AST_IF",         "AST_WHILE",      "AST_RETURN",
    "AST_FUNC_CALL", "AST_BIN_OP",     "AST_UNARY_OP",   "AST_IDENTIFIER",
    "AST_LIT_INT",   "AST_LIT_STRING", "AST_LIT_DOUBLE", "AST_LIT_UNIT"};
char *datatypes[] = {"DATA_TYPE_EMPTY", "DATA_TYPE_INT", "DATA_TYPE_STRING",
                     "DATA_TYPE_DOUBLE", "DATA_TYPE_UNIT"};
struct BIF {
  char *name;
  ASTDataType ret_type;
  char *params;
  ASTNode *entry_mimic;
} builtin_functions[] = {{"print", DATA_TYPE_UNIT, "avalue"},
                         {"readLine", DATA_TYPE_STRING, ""},
                         {"readInt", DATA_TYPE_INT, ""},
                         {"readDouble", DATA_TYPE_DOUBLE, ""},
                         {"readBoolean", DATA_TYPE_BOOL, ""},
                         {"toStr", DATA_TYPE_STRING, "avalue"},
                         {"toInt", DATA_TYPE_INT, "avalue"},
                         {"strLength", DATA_TYPE_INT, "svalue"},
                         {"subStr", DATA_TYPE_STRING, "svalue,istart,iend"},
                         {"ord", DATA_TYPE_INT, "svalue,iindex"},
                         {"chr", DATA_TYPE_STRING, "icode"}};

typedef struct {
  ASTNode *curr_func;
  ASTNode *main_func;
  symbol_vstack vst[1];
} semantic_ctx;

void initRootSymtab(symbol_vstack *ctx) {
  for (int i = 0; i < sizeof(builtin_functions) / sizeof(*builtin_functions);
       i++) {
    struct BIF *b = builtin_functions + i;
    ASTNode *temp = NULL;
    ASTNode *last = NULL;
    char temps[32];
    int tc = 0;
    for (int j = 0; b->params[j] != 0; j++) {
      temps[tc++] = b->params[j];
      if (b->params[j + 1] == ',' || b->params[j + 1] == 0 && tc > 1) {
        if (b->params[j + 1] == ',')
          j++;
        ASTDataType type = DATA_TYPE_UNIT;
        if (temps[0] == 'a')
          type = DATA_TYPE_EMPTY; // TODO: any type?
        if (temps[0] == 's')
          type = DATA_TYPE_STRING;
        if (temps[0] == 'i')
          type = DATA_TYPE_INT;
        temps[tc++] = 0;
        // todo double etc
        ASTNode *newtemp = ast_new_param(temps + 1, type);
        tc = 0;
        if (temp == NULL) {
          temp = newtemp;
        } else
          last->next = newtemp;
        last = newtemp;
      }
    }
    b->entry_mimic = ast_new_func_def(b->name, 0, 0, temp, b->ret_type, NULL);
    vst_operate(ctx, b->name, b->entry_mimic, NULL);
  }
}

ASTDataType check_block(semantic_ctx *C, ASTNode *node);
ASTDataType check_expr(semantic_ctx *C, ASTNode *node);

#define typename(type)                                                         \
  (type >= sizeof(names) / sizeof(*names) ? "???" : names[type])
#define dataname(type)                                                         \
  (type >= sizeof(datatypes) / sizeof(*datatypes) ? "???" : datatypes[type])
#define assert_node_type(node, typ)                                            \
  if (node->type != typ)                                                       \
    print_message(99, verbosity_errors, "%s is not a " #typ "\r\n",            \
                  typename(node->type));
#define assert_last_node(node)                                                 \
  if (node->next)                                                              \
    print_message(99, verbosity_errors, "%s not at end\r\n",                   \
                  typename(node->type));
void check_param(semantic_ctx *C, ASTNode *node) {
  assert_node_type(node, AST_PARAM);
  (void)vst_operate(C->vst, node->data.param.name, node, NULL);
}

void check_vardecl(semantic_ctx *C, ASTNode *node) {
  assert_node_type(node, AST_VAR_DECL);
  (void)vst_operate(C->vst, node->data.declaration.name, node, NULL);
  ASTDataType typ = check_expr(C, node->data.declaration.init);
  if (node->data.declaration.data_type == DATA_TYPE_EMPTY)
    node->data.declaration.data_type = typ;
  else if (node->data.declaration.data_type != typ)
    error_type_mismatch(
        "promenne %s: chceme %s, dostali jsme %s", node->data.declaration.name,
        dataname(node->data.declaration.data_type), dataname(typ));
}
void check_cond(semantic_ctx *C, ASTNode *cond) {
  ASTDataType t = check_expr(C, cond);
  if (t != DATA_TYPE_BOOL)
    error_type_mismatch("podminky: %s neni bool", t);
}
void check_while(semantic_ctx *C, ASTNode *node) {
  assert_node_type(node, AST_WHILE);
  check_cond(C, node->data.while_stmt.cond);
  //  DEBUG_WARN("TODO: chk while cond");
  int level = vst_push(C->vst);
  check_block(C, node->data.while_stmt.body);
  vst_restore(C->vst, level);
}
void check_if(semantic_ctx *C, ASTNode *node) {
  assert_node_type(node, AST_IF);
  check_cond(C, node->data.if_stmt.cond);
  int level = vst_push(C->vst);
  check_block(C, node->data.if_stmt.then_body);
  vst_restore(C->vst, level);

  level = vst_push(C->vst);
  check_block(C, node->data.if_stmt.else_body);
  vst_restore(C->vst, level);
}
ASTDataType get_var_type(ASTNode *node) {
  if (node == NULL)
    DEBUG_ERROR("node is null");
  else
    switch (node->type) {
    case AST_VAR_DECL:
      return node->data.declaration.data_type;
    case AST_PARAM:
      return node->data.param.data_type;
    case AST_FUNC_DEF:
      return node->data.func_def.func_return_type;
    default:
      DEBUG_ERROR("bad node %s", typename(node->type));
      return DATA_TYPE_EMPTY;
    }
  return DATA_TYPE_EMPTY; // no IMMEDIATE_ABORT compat
}
ASTDataType check_bin_op(semantic_ctx *C, ASTNode *node) {
  assert_node_type(node, AST_BIN_OP);
  ASTDataType t_l = check_expr(C, node->data.bin_op.left);
  ASTDataType t_r = check_expr(C, node->data.bin_op.right);
  switch (node->data.bin_op.op) {
  case TOKEN_OP_PLUS:
    if (t_l == DATA_TYPE_STRING && t_r == DATA_TYPE_STRING)
      return DATA_TYPE_STRING;
    /* fall through */
  case TOKEN_OP_MINUS:
  case TOKEN_OP_MUL:
  case TOKEN_OP_DIV:
    if (t_l == DATA_TYPE_INT && t_r == DATA_TYPE_INT)
      return DATA_TYPE_INT;
    if ((t_l == DATA_TYPE_INT || t_l == DATA_TYPE_DOUBLE) &&
        (t_r == DATA_TYPE_INT || t_r == DATA_TYPE_DOUBLE))
      return DATA_TYPE_DOUBLE;
    error_type_mismatch("Nelze zkombinovat %s a %s", dataname(t_l),
                        dataname(t_r));
    break;
  case TOKEN_OP_AND:
  case TOKEN_OP_OR:
    if (t_l == DATA_TYPE_BOOL && t_r == DATA_TYPE_BOOL)
      return DATA_TYPE_BOOL;
    error_type_mismatch("Nelze zkombinovat %s a %s", dataname(t_l),
                        dataname(t_r));
  case TOKEN_EQ:
  case TOKEN_NEQ:
  case TOKEN_LT:
  case TOKEN_GT:
  case TOKEN_LTE:
  case TOKEN_GTE:
    if (t_l == DATA_TYPE_STRING && t_r == DATA_TYPE_STRING)
      return DATA_TYPE_BOOL;
    if (t_l == DATA_TYPE_INT && t_r == DATA_TYPE_INT)
      return DATA_TYPE_BOOL;
    if ((t_l == DATA_TYPE_INT || t_l == DATA_TYPE_DOUBLE) &&
        (t_r == DATA_TYPE_INT || t_r == DATA_TYPE_DOUBLE))
      return DATA_TYPE_BOOL;
    error_type_mismatch("Nelze porovnat %s a %s", dataname(t_l), dataname(t_r));
  default:
    error_compilation("Necekany token BINOP\r\n");
  }
  return DATA_TYPE_EMPTY;
}
ASTDataType check_func_call(semantic_ctx *C, ASTNode *node) {
  ASTNode *def_node =
      vst_operate(C->vst, node->data.func_call.name, NULL, NULL)->node;
  if (def_node->type != AST_FUNC_DEF)
    error_type_mismatch("Pokus o volani promenne %s",
                        node->data.func_call.name);
  ASTNode *cur_ref = def_node->data.func_def.params;
  ASTNode *cur_arg = node->data.func_call.args;
  DEBUG_INFO("Processing %s", node->data.func_call.name);
  int ref = 0, argc = 0;
  while (cur_ref != 0) {
    ref++;
    cur_ref = cur_ref->next;
  }
  while (cur_arg != 0) {
    argc++;
    cur_arg = cur_arg->next;
  }
  if (argc != ref)
    error_param_count_mismatch(node->data.func_call.name, argc, ref);
  cur_ref = def_node->data.func_def.params;
  cur_arg = node->data.func_call.args;
  while (argc > 0 && ref > 0) { // Staci jeden, ale tidy si stezuje
    argc--;
    ref--;
    ASTDataType type = check_expr(C, cur_arg);
    if (cur_ref->data.param.data_type != DATA_TYPE_EMPTY &&
        cur_ref->data.param.data_type != type) {
      error_param_type_mismatch(
          node->data.func_call.name, cur_ref->data.param.name,
          dataname(cur_ref->data.param.data_type), dataname(type));
    }
    cur_ref = cur_ref->next;
    cur_arg = cur_arg->next;
  }
  return def_node->data.func_def.func_return_type;
}
ASTDataType check_expr(semantic_ctx *C, ASTNode *node) {
  switch (node->type) {
  case AST_IDENTIFIER:
    // assert_last_node(node);
    return get_var_type(
        vst_operate(C->vst, node->data.identifier_name, NULL, NULL)->node);
  case AST_FUNC_CALL:
    // assert_last_node(node);
    return check_func_call(C, node);
  case AST_LIT_UNIT:
    // assert_last_node(node);
    return DATA_TYPE_UNIT;
  case AST_LIT_INT:
    // assert_last_node(node);
    return DATA_TYPE_INT;
  case AST_LIT_STRING:
    // assert_last_node(node);
    return DATA_TYPE_STRING;
  case AST_LIT_DOUBLE:
    // assert_last_node(node);
    return DATA_TYPE_DOUBLE;
  case AST_BIN_OP:
    // assert_last_node(node);
    return check_bin_op(C, node);
  case AST_UNARY_OP:
    assert_last_node(node);
    if (node->data.un_op.op == TOKEN_OP_MINUS)
      return check_expr(C, node->data.un_op.right);
    else if (node->data.un_op.op == TOKEN_NOT)
      return check_expr(C, node->data.un_op.right);
    error_compilation("Necekany unary token %i", node->data.un_op.op);
  default:
    error_compilation("TODO expr implement %s", typename(node->type));
    return DATA_TYPE_EMPTY;
  }
}
void check_assign(semantic_ctx *C, ASTNode *node) {
  assert_node_type(node, AST_ASSIGN);
  ASTDataType typ = check_expr(C, node->data.assign.value);

  ASTNode *def_node =
      vst_operate(C->vst, node->data.assign.name, NULL, NULL)->node;
  if (def_node->type == AST_FUNC_DEF)
    error_other("Pokus o zapisu do funkce\r\n");
  if (def_node->type == AST_PARAM || (def_node->type == AST_VAR_DECL &&
                                      def_node->data.declaration.is_var == 0))
    error_bad_modify(node->data.assign.name);
  if (def_node->type != AST_VAR_DECL)
    error_compilation("AST ERROR - AST_ACCES to %s", typename(def_node->type));
  if (def_node->data.declaration.data_type != typ)
    // TODO: check err code
    error_type_mismatch(": pokus o zapis %s do %s : %s", dataname(typ),
                        node->data.assign.name,
                        dataname(def_node->data.declaration.data_type));
}

// ASTDataType check_binexpr(semantic_ctx
ASTDataType check_block(semantic_ctx *C, ASTNode *node) {
  ASTNode *curr = node;
  ASTDataType type = DATA_TYPE_EMPTY; // TODO: bugs?
  while (curr) {
    switch (curr->type) {
    case AST_ASSIGN:
      check_assign(C, curr);
      break;
    case AST_VAR_DECL:
      check_vardecl(C, curr);
      break;
    case AST_WHILE:
      check_while(C, curr);
      break;
    case AST_IF:
      check_if(C, curr);
      break;
    case AST_FUNC_CALL:
      check_func_call(C, curr);
      break;
    case AST_RETURN:
      // check last node?
      if (C->curr_func == NULL) {
        error_compilation("RETURN outside func?");
        return DATA_TYPE_EMPTY; // For linter, in case IMMEDIATE_ABORT is clear
      }
      {
        ASTDataType t1 = check_expr(C, curr->data.return_stmt.return_value);
        ASTDataType t2 = C->curr_func->data.func_def.func_return_type;
        if (t1 != t2 && !(t1 == DATA_TYPE_INT && t2 == DATA_TYPE_DOUBLE))
          error_type_mismatch(
              "Spatny navratovy typ: vracime %s, funkce vraci %s", dataname(t1),
              dataname(t2));
      }
      break;
    default:
      assert_last_node(curr);
      return check_expr(C, curr);
      // print_message(99,verbosity_errors,"Unhandled type
      // %s\r\n",typename(curr->type));
    }
    curr = curr->next;
  }
  return DATA_TYPE_EMPTY;
}

void check_funcdef(semantic_ctx *C, ASTNode *node) {
  assert_node_type(node, AST_FUNC_DEF);
  C->curr_func = node;
  vst_operate(C->vst, node->data.func_def.name, node, NULL);
  if (node->data.func_def.is_main) {
    C->main_func = node;
    if (node->data.func_def.params != NULL)
      error_param_in_main(node->data.func_def.name);
  }
  DEBUG_INFO("Processing %s", node->data.func_def.name);
  int level = vst_push(C->vst);
  ASTNode *curr = node->data.func_def.params;
  while (curr) {
    check_param(C, curr);
    curr = curr->next;
  }
  // SymtabEntry *last = curr;
  check_block(C, node->data.func_def.body);
  // restore
  C->curr_func = NULL;
  vst_restore(C->vst, level);
}

void check_program(semantic_ctx *C, ASTNode *node) {
  assert_node_type(node, AST_PROGRAM);
  ASTNode *nd = node->data.program.function;
  while (nd) {
    check_funcdef(C, nd);
    nd = nd->next;
  }
}
/*
ASTDataType check_function(struct
        ASTNode *curr = node;
        SymtabEntry* ste = NULL;
        while(curr){
                switch (curr->type) {
                case AST_FUNC_CALL:
                        recur_print(curr->data.func_call.args,depth+1);
                        break;
                case AST_LIT_STRING:
                        break;
                case AST_LIT_UNIT:
                        break;
                case AST_LIT_DOUBLE:
                        break;
                case AST_LIT_INT:
                        break;
                case AST_IDENTIFIER:
                        break;
                case AST_RETURN:
                        if(curr->data.return_stmt.return_value)
                                recur_print(curr->data.return_stmt.return_value,depth+1);
                        break;
                case AST_VAR_DECL:
                        recur_print(curr->data.declaration.init,depth+1);
                        break;
                case AST_IF:
                        recur_print(curr->data.if_stmt.cond,depth+1);
                        recur_print(curr->data.if_stmt.then_body,depth+1);
                        recur_print(curr->data.if_stmt.else_body,depth+1);
                        break;
                case AST_WHILE:
                        recur_print(curr->data.while_stmt.cond,depth+1);
                        recur_print(curr->data.while_stmt.body,depth+1);
                        break;
                case AST_BIN_OP:
                        recur_print(curr->data.bin_op.left,depth+1);
                        recur_print(curr->data.bin_op.right,depth+1);
                        break;
                case AST_UNARY_OP:
                        recur_print(curr->data.un_op.right,depth+1);
                        break;
                case AST_ASSIGN:
                        recur_print(curr->data.assign.value,depth+1);
                        break;
                case AST_PARAM:
                        break;
                default:
                        error_compilation("Necekany token %s", curr->type >=
sizeof(names)/sizeof(*names)?"???" : names[curr->type]);
                }
                curr = curr->next;
        }
        return -1; //todo
}*/

#ifdef DEBUG
// TODO: Multi-function recursion? (symtab notes)
void recur_print(ASTNode *node, int depth) {
  ASTNode *curr = node;
  while (curr) {
    printf("%*s %s\r\n", depth, "", typename(curr->type));
    switch (curr->type) {
    case AST_PROGRAM:
      recur_print(curr->data.program.function, depth + 1); //...
      break;
    case AST_FUNC_DEF:
      recur_print(curr->data.func_def.params, depth + 1);
      recur_print(curr->data.func_def.body, depth + 1);
      break;
    case AST_FUNC_CALL:
      recur_print(curr->data.func_call.args, depth + 1);
      break;
    case AST_LIT_STRING:
      break;
    case AST_LIT_UNIT:
      break;
    case AST_LIT_DOUBLE:
      break;
    case AST_LIT_INT:
      break;
    case AST_IDENTIFIER:
      break;
    case AST_RETURN:
      if (curr->data.return_stmt.return_value)
        recur_print(curr->data.return_stmt.return_value, depth + 1);
      break;
    case AST_VAR_DECL:
      recur_print(curr->data.declaration.init, depth + 1);
      break;
    case AST_IF:
      recur_print(curr->data.if_stmt.cond, depth + 1);
      recur_print(curr->data.if_stmt.then_body, depth + 1);
      recur_print(curr->data.if_stmt.else_body, depth + 1);
      break;
    case AST_WHILE:
      recur_print(curr->data.while_stmt.cond, depth + 1);
      recur_print(curr->data.while_stmt.body, depth + 1);
      break;
    case AST_BIN_OP:
      recur_print(curr->data.bin_op.left, depth + 1);
      recur_print(curr->data.bin_op.right, depth + 1);
      break;
    case AST_UNARY_OP:
      recur_print(curr->data.un_op.right, depth + 1);
      break;
    case AST_ASSIGN:
      recur_print(curr->data.assign.value, depth + 1);
      break;
    case AST_PARAM:
      break;
    default:
      error_compilation("Necekany token %s",
                        curr->type >= sizeof(names) / sizeof(*names)
                            ? "???"
                            : names[curr->type]);
    }
    curr = curr->next;
  }
  return;
}
#endif

// Check AST tree and exit on fault
// Returns main function name on success.
char *checkSemantics(ASTNode *node) {
#ifdef DEBUG
  // recur_print(node, 0);
#endif
  semantic_ctx context = {
      .vst = {{.level = 0}}, .curr_func = NULL, .main_func = NULL};
  (void)vst_push(context.vst);
  initRootSymtab(context.vst);
  check_program(&context, node);
  vst_restore(context.vst, 0);
  // chk missing main
  if (context.main_func == NULL) {
    error_missing_symbol("function", "main");
    return NULL;
  }
  return context.main_func->data.func_def.name;
}
