/*
* Projekt: Překladač jazyka IFJ26 (IFJ/IAL 2026/2027)
 * Soubor:  BST.c
 * Autor:   Radovan Hrůza (xhruzar00)
 * IA: Pri implementaci byla použita IA pro objasnění zadání a specifických vlastností C kódu
 */

#ifndef SKOLA_IAL_IFJ_SYMTABLE_H
#define SKOLA_IAL_IFJ_SYMTABLE_H

#endif //SKOLA_IAL_IFJ_SYMTABLE_H
#include "AST.h"
typedef struct {
	ASTNode* node;
	char* name;
} SymtabEntry;

typedef struct SYMTAB Symtab;



Symtab* symtab_init(void (*entry_destructor)(void*));

//	Najdi leaf uzel stromu.
//	Pokud existuje, vrat ho.
//	Pokud neexistuje a "entry" != NULL,
//		uloz ho.
//	Pokud neexistuje a "entry" == NULL, vrat NULL.
SymtabEntry* symtab_access(Symtab *table,char* name,SymtabEntry* entry);



//	Najdi uzel stromu, odstran ho a vrat jeho predchozi hodnotu (pro uvolneni)
SymtabEntry* symtab_remove(Symtab *table, char* name);

// Uvolni vsechny uzly v tabulce; na polozky zavolej "entry_destructor"
void symtab_destruct(Symtab *table);
