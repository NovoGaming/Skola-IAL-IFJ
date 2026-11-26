#include "sym_vstack.h"
#include "logger.h"
#include "semantic.h"
#include <stdlib.h>

void symtab_entry_destructor(SymtabEntry *se) {} // noop

int vst_push(symbol_vstack *C) {
  int lv = C->level++;
  C->symtabs[lv] = symtab_alloc();
  return lv;
}

void vst_restore(symbol_vstack *C, int lv) {
  DEBUG_INFO("restoring to level %i", lv);
  while (C->level > lv) {
    C->level--;
    DEBUG_INFO("restoring at %i:%p", C->level, C->symtabs[C->level]);
    symtab_destruct(C->symtabs[C->level], &symtab_entry_destructor);
  }
}
// Operace nad symboly
// se = NULL: rezim hledani
// 	Najdi hodnotu v tabulkach (nejhlubsi nejdriv) a vrat hodnotu
// 	Pokud nenajdes, selzi
// se != NULL: rezim ukladani
// 	Pokud jiz existuje, selzi
// 	Pokud ne, uloz do nejhlubsi urovne

SymtabEntry *vst_operate(symbol_vstack *ctx, char *name, SymtabEntry *se) {
  DEBUG_INFO("operating over %s", name);
  SymtabEntry *e;
  for (int i = ctx->level - 1; i >= 0; i--) {
    e = symtab_access(ctx->symtabs[i], name, NULL);
    if (e != NULL) {
      if (se == NULL)
        return e;
      else
        error_redefined_symbol("symbol", name);
    }
  }
  if (se == NULL)
    error_missing_symbol("symbol", name);
  if (ctx->level <= 0) {
    error_compilation("Podtekl zasobnik symbolovych");
    return NULL;
  }
  symtab_access(ctx->symtabs[ctx->level - 1], name, se);
  return NULL;
}
