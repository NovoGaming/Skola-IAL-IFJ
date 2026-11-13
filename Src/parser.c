#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "Lexer/lexer.h"

static TokenStream *stream_ptr = NULL;
static int token_index;
static Token current_token;

void error_exit(int num){
    for (int i = token_index; i < stream_ptr->length; i++) {

        if (stream_ptr->tokens[i].type == TOKEN_IDENTIFIER || stream_ptr->tokens[i].type == TOKEN_LIT_STRING ) {
            free(stream_ptr->tokens[i].attribute.s_val);
        }
    }

    free(stream_ptr->tokens);
    exit(num);

}
//posun dopředu v token streamu
void advance(){

    //kontrola přetoku přes délku streamu
    if (token_index < stream_ptr->length) {
        current_token = stream_ptr->tokens[token_index];
        token_index++;

    }else {
        current_token.type = TOKEN_EOF;
    }
}

//kontorla očekávaného typu
void expect(TokenType expected){

    if (current_token.type == expected) {
        advance();

    }else {
        fprintf(stderr, "Neocekavany token:%d (ocekavany:%d)",current_token.type,expected);
        error_exit(2);
    }
}

//přeskočení EOL tokenů
void skip_EOL(){
    while (current_token.type==TOKEN_EOL) {
        advance();
    }
}

//Počátek -> očekává se "import ifj2026.*"
void parse_prolog(){
    skip_EOL();//před importem

    expect(TOKEN_KW_IMPORT);    //očekáváme import

    //očekáváme ID "ifj26"
    if (current_token.type != TOKEN_IDENTIFIER || strcmp(current_token.attribute.s_val,"ifj26")!=0) {
        fprintf(stderr, "Syntakticka chyba 2: Ocekavan identifikator 'ifj26'\n");
        error_exit(2);
    }

    free(current_token.attribute.s_val);
    advance();

    expect(TOKEN_DOT);      //očekáváme .
    expect(TOKEN_OP_MUL);   //očekáváme *
    expect(TOKEN_EOL);      //očekáváme EOL

}

void parse_params(){
    if (current_token.type == TOKEN_RBRAC) {
        return;
    }

    while (1) {

        if (current_token.type==TOKEN_IDENTIFIER) {
            free(current_token.attribute.s_val);
            advance();

        }else {
            fprintf(stderr, "Neocekavany token:%d (ocekavany:Token_IDENTIFIER)",current_token.type);
            error_exit(2);
        }

        expect(TOKEN_COLON);    //očekáváme :
        if (current_token.type == TOKEN_KW_TYPE_INT || //za : musí následovat int/string/double/unit
            current_token.type == TOKEN_KW_TYPE_STRING ||
            current_token.type == TOKEN_KW_TYPE_DOUBLE||
            current_token.type == TOKEN_KW_TYPE_UNIT) {
                
                advance();

        }else {
            fprintf(stderr, "Neocekavany token:%d (ocekavany:datový typ)",current_token.type);
            error_exit(2);
        }

        if (current_token.type == TOKEN_COMMA) {    //pokud je token "," pokračujeme dál, jinak končíme
            advance();
            if (current_token.type == TOKEN_RBRAC) {    //za "," může následovat rvovnou pravá závorka
                break;
            }
        } else {
            break; 
        }
    }
}

//funkce pro definice funkce
void parse_function(){
    expect(TOKEN_KW_DEF); //očekáváme DEF

    if (current_token.type==TOKEN_IDENTIFIER) { //očekáváme ID
        free(current_token.attribute.s_val);
        advance();

    }else {
        fprintf(stderr, "Neocekavany token:%d (ocekavany:Token_IDENTIFIER)",current_token.type);
        error_exit(2);
    }

    expect(TOKEN_LBRAC);    //očekáváme (
    parse_params();
    expect(TOKEN_RBRAC);    //očekáváme )

    if (current_token.type == TOKEN_COLON) {    //za závorkou může, ALE NEMUSÍ následovat : a typ funkce
    advance();
        if (current_token.type == TOKEN_KW_TYPE_INT || 
            current_token.type == TOKEN_KW_TYPE_STRING ||
            current_token.type == TOKEN_KW_TYPE_DOUBLE ||
            current_token.type == TOKEN_KW_TYPE_UNIT) {
            
            advance();
        } else {    //pokud je : musí následovat typ funkce
            fprintf(stderr, "Neocekavany token:%d (ocekavany datovy typ)\n", current_token.type);
            error_exit(2);
        }
    }

    expect(TOKEN_OP_ASSIGN); //očekáváme =


}

//hlavní funkce
void parse_program(){
    parse_prolog();

    //pouze dočasné
    while (current_token.type != TOKEN_EOF) {
        
        if (current_token.type == TOKEN_EOL) {
            advance();
            
        } else if (current_token.type == TOKEN_KW_DEF) {
            parse_function();
            
        } else {
            fprintf(stderr, "Syntakticka chyba 2: Neocekavany token na nejvyssi urovni (%d)\n", current_token.type);
            error_exit(2);
        }
    }
}

//Vstupní funkce
int parse(TokenStream *stream){
    if (stream == NULL) {
        fprintf(stderr, "Parser dostal prázdný ukazatel");
        error_exit(99);
    }

    stream_ptr = stream;
    token_index = 0;


    advance();
    parse_program();

    return 0;
}

