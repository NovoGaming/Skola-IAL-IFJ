#include <stdio.h>

#include "Logger/logger.h"
#include "../AST.h"
// Check AST tree and crash on fault
void checkSemantics(ASTNode *node) {
	ASTNode* curr = node;
	switch (node->type) {
	case AST_PROGRAM:
		if(node->next != NULL){
			DEBUG_ERROR("PROGRAM OBSAHUJE NASLEDNY TOKEN");
		}
		return checkSemantics(node->data.program.function);//...
	case AST_FUNC_DEF:
		if(node->next != NULL){
			DEBUG_ERROR("FUNCDEF OBSAHUJE NASLEDNY TOKEN");
		}
		//TODO
	case AST_PARAM:
		//TODO
	case AST_VAR_DECL:
		//
	case AST_ASSIGN:

	default:
		error_compilation("Necekany token %i",node->type);
	}
	return;
}
