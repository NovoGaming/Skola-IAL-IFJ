#include "../Common/AST/AST.h"

typedef ASTNode SymtabEntry;

//	Najdi leaf uzel stromu.
//	Pokud existuje, vrat ho.
//	Pokud neexistuje a "entry" != NULL,
//		uloz ho.
//	Pokud neexistuje a "entry" == NULL,
//		vrat NULL.
SymtabEntry* symtab_access(struct symtab* table,char* name,SymtabEntry* entry);


//	Najdi uzel stromu, odstran ho a vrat jeho predchozi hodnotu (pro uvolneni)
SymtabEntry* symtab_remove(struct symtab* table,char* name);

// Uvolni vsechny uzly v tabulce; na polozky zavolej "entry_destructor"
void symtab_destruct(struct symtab* table,void (entry_destructor*)(SymtabEntry*));

//Opt.

// Check AST tree and crash on fault
void checkSemantics(ASTNode *node);
