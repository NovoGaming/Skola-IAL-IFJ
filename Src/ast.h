/*
 * Projekt: Překladač jazyka IFJ26 (IFJ/IAL 2026/2027)
 * Soubor:  AST.h
 * Autor:   Samuel Zubák (xzubaks00)
 */
#ifndef AST_H
#define AST_H

#include "lexer.h"
#include <stdbool.h>

//Typ uložených dat (i prázdné)
typedef enum{
    DATA_TYPE_EMPTY,
    DATA_TYPE_INT,
    DATA_TYPE_STRING,
    DATA_TYPE_DOUBLE,
    DATA_TYPE_UNIT
}ASTDataType;

//Typ daného uzlu
typedef enum{
    AST_PROGRAM,
    AST_FUNC_DEF,
    AST_PARAM,
    AST_VAR_DECL,
    AST_ASSIGN,
    AST_IF,
    AST_WHILE,
    AST_RETURN,
    AST_FUNC_CALL,
    AST_BIN_OP,
    AST_UNARY_OP,
    AST_IDENTIFIER,
    AST_LIT_INT,
    AST_LIT_STRING,
    AST_LIT_DOUBLE,
    AST_LIT_UNIT
}ASTNodeType;

typedef struct ASTNode_tag ASTNode;

//struktura pro uzel stromu
struct ASTNode_tag {
    ASTNodeType type;
    ASTNode *next;

    union{
        char *identifier_name;  // pro AST_IDENTIFIER
        int int_val;            // pro AST_LIT_INT
        double double_val;      // pro AST_LIT_DOUBLE
        char *string_val;       // pro AST_LIT_STRING

        //začátek programu
        struct{
            ASTNode *function;  //ukazatel na první funkci (pouze při začátku souboru)
        
        }program;

        //definice funkce
        struct{
            char *name;
            bool is_main;
            bool is_1_line;
            ASTNode *params;                //seznam AST_PARAM
            ASTNode *body;                  //ukazuje na první/jediný příkaz
            ASTDataType func_return_type;   //Návratový typ (void, int, double...)
            
        }func_def;

        //parametr funkce
        struct{
            char *name;
            ASTDataType data_type;
        }param;

        //deklarace
        struct{
            char *name;
            bool is_var;            //1 = var, 0 = val
            ASTDataType data_type;  //Datový typ (int, double...)
            ASTNode *init;          // výraz nebo volání funkce...část za '='

        }declaration;

        //funkce přiřazení
        struct {
            char *name;
            ASTNode *value;     // výraz nebo volání funkce...část za '='

        } assign;

        //funkce if
        struct {
            ASTNode *cond;      // ukazatel na uzel s podmínkou
            ASTNode *then_body; // ukazatel na seznam příkazů then větve
            ASTNode *else_body; // ukazatel na seznam příkazů else větve
        } if_stmt;

        //funkce while
        struct {
            ASTNode *cond;      // ukazatel na uzel s podmínkou
            ASTNode *body;      // ukazatel na seznam příkazů
        } while_stmt;

        //návrat funkce
        struct {
            ASTNode *return_value;      // může být i null
        } return_stmt;

        //volání funkce
        struct {
            char *name;
            ASTNode *args;      // seznam argumentů
        } func_call;

        //binární operátor
        struct {
            TokenType op;
            ASTNode *left;      //levá čáast výrazu
            ASTNode *right;     //pravá část výrazu
        } bin_op;

        //unární operátor
        struct {
            TokenType op;
            ASTNode *right;     //pravá část výrazu
        } un_op;

    }data;
};



#endif