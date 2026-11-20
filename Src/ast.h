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
            ASTDataType data_type;  //typ parametru (int, double, ...)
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
/*
 * Přidá nový uzel identifier
 * Parametr *name -> string s názvem
 */
ASTNode *ast_new_identifier(const char *name);

/*
 * Přidá nový uzel int
 * Parametr val -> hodnota čísla
 */
ASTNode *ast_new_int(int val);

/*
 * Přidá nový uzel double
 * Parametr val -> hodnota čísla
  */
ASTNode *ast_new_double(double val);

/*
 * Přidá nový uzel string
 * Parametr *val -> obsah stringu
 */
ASTNode *ast_new_string(const char *val);

/*
 * Přidá nový uzel unit
 */
ASTNode *ast_new_unit(void);

/*
 * Přidá nový uzel program
 * Parametr *function -> ukazatel na první funkci programu
 */
ASTNode *ast_new_program(ASTNode *function);

/*
 * Přidá nový uzel definice funce
 * Parametr *name -> název funkce
 * Parametr is_main -> zda se jedná o @main
 * Parametr is_1_line -> zda se jedná o jedmořádkovou funkci
 * Parametr *params -> ukazatel na seznam oarametrů
 * Parametr ret_type -> návratový typ funkce (void, int, ....)
 * Parametr *body -> ukazatel na první/jediný příkaz
 */
ASTNode *ast_new_func_def(const char *name, bool is_main, bool is_1_line, ASTNode *params, ASTDataType ret_type, ASTNode *body);

/*
 * Přidá nový uzel parametru
 * Parametr *name -> název parametru
 * Parametr data_type -> typ parametru (int, double, ...)
 */
ASTNode *ast_new_param(const char *name, ASTDataType data_type);

/*
 * Přidá nový uzel deklaraci proměnné
 * Parametr is_var -> 1 = var, 0 = val
 * Parametr *name -> název proměnné
 * Parametr data_type -> datový typ
 * Parametr *init -> ukazatel na výraz nebo volání funkce...část za '='
 */
ASTNode *ast_new_var_decl(bool is_var, const char *name, ASTDataType data_type, ASTNode *init);

/*
 * Přidá nový uzel přiřazení
 * Parametr *name -> název proměnné
 * Parametr *value -> hodnota, kterou přiřazujeme
 */
ASTNode *ast_new_assign(const char *name, ASTNode *value);

/*
 * Přidá nový uzel if
 * Parametr *cond -> ukazatel na podmínku
 * Parametr *then_body -> ukazatel na tělo then funkce
 * Parametr *else_body -> ukazatel na tělo else funkce
 */
ASTNode *ast_new_if(ASTNode *cond, ASTNode *then_body, ASTNode *else_body);

/*
 * Přidá nový uzel while
 * Parametr *cond -> ukazatel na podmínku
 * Parametr *body -> ukazatel na tělo funkce
 */
ASTNode *ast_new_while(ASTNode *cond, ASTNode *body);

/*
 * Přidá nový uzel return
 * Parametr *return_value -> ukazatel na návratovou hodnotu
 */
ASTNode *ast_new_return(ASTNode *return_value);

/*
 * Přidá nový uzel volání funkce
 * Parametr *name -> jméno funkce
 * Parametr *args -> ukazatel na seznam argumentů
 */
ASTNode *ast_new_func_call(const char *name, ASTNode *args);

/*
 * Přidá nový uzel volání binárního operátoru
 * Parametr op -> typ operátoru (-, +, *....)
 * Parametr *left -> ukazatel na levou část výrazu
 * Parametr *right -> ukazatel na pravou část výrazu
 */
ASTNode *ast_new_bin_op(TokenType op, ASTNode *left, ASTNode *right);

/*
 * Přidá nový uzel volání unárního operátoru
 * Parametr op -> typ operátoru (-, +)
 * Parametr *right -> ukazatel na pravou část výrazu
 */
ASTNode *ast_new_un_op(TokenType op, ASTNode *right);

/*
 * Přidá nový uzel na konec seznamu sourozenců (přes ukazatel next)
 * Parametr **head -> adresa ukazatele na začátek seznamu
 * Parametr *new_node -> uzel, který se má připojit na konec
 */
void ast_append(ASTNode **head, ASTNode *new_node);

/*
 * Převede typ tokenu z lexeru na datový typ AST
 * Parametr token_type -> typ tokenu (Int, Double, String, Unit, Empty)
 */
ASTDataType ast_token_to_type(TokenType token_type);

/*
 * Rekurzivně uvolní celý podstrom, jeho sourozence i alokované řetězce
 * Parametr *node -> ukazatel na kořen od kterého chceme mazat
 */
void ast_free(ASTNode *node);

/*
 * Vypíše strukturu AST s odsazením
 * Parametr *node -> ukazatel na uzel
 * Parametr indent -> aktuální úroveň odsazení
 */
void ast_print(const ASTNode *node, int indent);

#endif
