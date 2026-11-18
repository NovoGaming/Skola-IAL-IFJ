#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "Lexer/lexer.h"
#include "expression.h"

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
        fprintf(stderr, "Neocekavany token:%d (ocekavany:%d)\n",current_token.type,expected);
        error_exit(2);
    }
}

void expect_identifier(){
    if (current_token.type==TOKEN_IDENTIFIER) { 
            free(current_token.attribute.s_val);
            advance();

        }else {
            fprintf(stderr, "Neocekavany token:%d (ocekavany:Token_IDENTIFIER)\n",current_token.type);
            error_exit(2);
        }


}

void expect_statement_end(){
    if (current_token.type == TOKEN_EOL || current_token.type == TOKEN_SEMICOLON) {
        advance();
    
    }else if (current_token.type == TOKEN_EOF || current_token.type == TOKEN_BLOCK_END) {
        return;
        
    }else {
        fprintf(stderr, "Neocekavany token:%d (ocekavany:Konec výrazu ';'/EOL)\n",current_token.type);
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

Token expr_get_next_token() {
    advance();
    return current_token;
}

void parse_params(){ //funkce pro parametry
    if (current_token.type == TOKEN_RBRAC) {
        return;
    }

    while (1) {

        expect_identifier();
        expect(TOKEN_COLON);    //očekáváme :
        if (current_token.type == TOKEN_KW_TYPE_INT || //za : musí následovat int/string/double/unit
            current_token.type == TOKEN_KW_TYPE_STRING ||
            current_token.type == TOKEN_KW_TYPE_DOUBLE||
            current_token.type == TOKEN_KW_TYPE_UNIT) {
                
                advance();

        }else {
            fprintf(stderr, "Neocekavany token:%d (ocekavany:datový typ)\n",current_token.type);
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

//kontrola argumentů funkce
void parse_call_args() {
    if (current_token.type == TOKEN_RBRAC){ //v případě prázdné funkce
        return; 
    }

    while (1) {
        if (current_token.type == TOKEN_OP_MINUS || current_token.type == TOKEN_OP_PLUS) {
            advance();
            if (current_token.type != TOKEN_LIT_INT && current_token.type != TOKEN_LIT_DOUBLE) {
                fprintf(stderr, "Chyba 2: Za unarnim znamenkem v argumentu musi byt cislo\n");
                error_exit(2);
            }
            advance();
        }else if(current_token.type == TOKEN_LIT_STRING || current_token.type == TOKEN_IDENTIFIER){ 
            free(current_token.attribute.s_val);
            advance();

        }else if (current_token.type == TOKEN_LIT_DOUBLE || current_token.type == TOKEN_LIT_INT) {
            advance();

        }else if (current_token.type == TOKEN_LBRAC) {
            advance();
            expect(TOKEN_RBRAC);
            
        }else {
                fprintf(stderr, "Chyba 2: argument obsahuje výraz");
                error_exit(2);
        }

            

        if (current_token.type != TOKEN_COMMA) {
            break;
        }
        advance();
        if (current_token.type == TOKEN_RBRAC) {
            break;
        }
    }
}

void parse_expression_or_call(){
    if ((current_token.type == TOKEN_IDENTIFIER) && (token_index < stream_ptr->length) && stream_ptr->tokens[token_index].type == TOKEN_LBRAC){
        free(current_token.attribute.s_val);
        advance();
        expect(TOKEN_LBRAC);
        parse_call_args();
        expect(TOKEN_RBRAC);

    }else {
        parse_expression(&current_token);
    }

    expect_statement_end();

}

void parse_variable(){
    advance(); //máme jistotu, že máme val/var, mmůžeme posunout
    expect_identifier();

    if (current_token.type == TOKEN_COLON) {
        advance();
        if (current_token.type == TOKEN_KW_TYPE_INT || //očekáván datový typ
        current_token.type == TOKEN_KW_TYPE_STRING ||
        current_token.type == TOKEN_KW_TYPE_DOUBLE ||
        current_token.type == TOKEN_KW_TYPE_UNIT) {
            
        advance();

        } else {    
        fprintf(stderr, "Neocekavany token:%d (ocekavany datovy typ)\n", current_token.type);
        error_exit(2);
        }
    }    
    
    expect(TOKEN_OP_ASSIGN);

    parse_expression_or_call();

}

// Zpracovává příkaz začínající identifikátorem. 
// Rozlišuje, zda jde o přiřazení (x = 5) nebo volání funkce ( foo() )
void parse_assignment_or_call(){     
    
    if (token_index < stream_ptr->length &&
        stream_ptr->tokens[token_index].type != TOKEN_LBRAC && 
        stream_ptr->tokens[token_index].type != TOKEN_OP_ASSIGN) {
        parse_expression(&current_token);
        expect_statement_end();

    }else{

        expect_identifier();
        
        switch (current_token.type) {
            //větev pro přiřazení do proměnné
            case TOKEN_OP_ASSIGN:
                advance();
                parse_expression_or_call();
                break;

            //větev pro volání funkce
            case TOKEN_LBRAC:
                advance();
                parse_call_args();
                expect(TOKEN_RBRAC);
                expect_statement_end();
                break;

            default:
                fprintf(stderr, "Neocekavany token:%d (ocekavany: (/=)\n", current_token.type);
                error_exit(2);
        }
    }
}

//víceřádkový blok definice funkce
void parse_block(){     

    while (current_token.type!=TOKEN_BLOCK_END && current_token.type != TOKEN_EOF) {   //dokud neskončí blok, cykluje se
        
        switch (current_token.type) {
            case TOKEN_EOL:         //EOL se skippuje
            case TOKEN_SEMICOLON:
                advance();
                break;

            case TOKEN_KW_VAL:      //pro tokeny Var/Val se řeší deklarace
            case TOKEN_KW_VAR:
                parse_variable();
                break;

            case TOKEN_IDENTIFIER:  //pro tokeny ID se řeší přiřazení/volání funkce
                parse_assignment_or_call();
                break;

            case TOKEN_KW_IF:
                advance();
                parse_expression(&current_token);
                expect(TOKEN_KW_THEN);
                expect(TOKEN_EOL);
                skip_EOL();
                expect(TOKEN_BLOCK_START);
                parse_block();

                expect(TOKEN_BLOCK_END);
                skip_EOL();
                expect(TOKEN_KW_ELSE);
                expect(TOKEN_EOL);
                skip_EOL();
                expect(TOKEN_BLOCK_START);
                parse_block();
                expect(TOKEN_BLOCK_END);
                break;

            case TOKEN_KW_WHILE:
                advance();
                parse_expression(&current_token);
                expect(TOKEN_KW_DO);
                expect(TOKEN_EOL);
                skip_EOL();
                expect(TOKEN_BLOCK_START);
                parse_block();
                expect(TOKEN_BLOCK_END);
                break;

            case TOKEN_KW_RETURN:
                advance();
                if (current_token.type == TOKEN_EOL || current_token.type == TOKEN_SEMICOLON) {
                    advance();
                    break;
                }else {
                    parse_expression_or_call();
                    break;
                }

            case TOKEN_LBRAC:
            case TOKEN_OP_MINUS:
            case TOKEN_OP_PLUS:
            case TOKEN_LIT_INT:
            case TOKEN_LIT_DOUBLE:
            case TOKEN_LIT_STRING:
                parse_expression(&current_token);
                expect_statement_end();
                break;

            default:
                fprintf(stderr, "Neocekavany token:%d (ocekavany: Prikaz bloku)\n",current_token.type);
                error_exit(2);
        }
    }
}

//funkce pro definice funkce
void parse_function(){
    expect(TOKEN_KW_DEF); //očekáváme DEF

    expect_identifier();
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

    if (current_token.type == TOKEN_EOL) {
        advance();
        skip_EOL();
        expect(TOKEN_BLOCK_START);
        parse_block();
        expect(TOKEN_BLOCK_END);

    }else {
        parse_expression_or_call();
    }
}



//hlavní funkce
void parse_program(){
    parse_prolog();

    while (current_token.type != TOKEN_EOF) {
        switch (current_token.type) {
            case TOKEN_EOL:
                skip_EOL();
                break;
            
            case TOKEN_AT:  //pro @main
                advance();
                if (current_token.type == TOKEN_IDENTIFIER && strcmp(current_token.attribute.s_val, "main") == 0) {
                    free(current_token.attribute.s_val);
                    advance();

                    skip_EOL();
                    if (current_token.type == TOKEN_KW_DEF) {
                        parse_function();
                    }else {
                        fprintf(stderr, "Ocekavan 'def' za '@main'\n");
                        error_exit(2);
                    }

                }else {
                    fprintf(stderr, "Syntakticka chyba 2: Ocekavano 'main' za '@'\n");
                    error_exit(2);
                }
                break;

            case TOKEN_KW_DEF:
                parse_function();
                break;
            
            default:
                fprintf(stderr, "Syntakticka chyba na nejvyšší úrovni\n");
                error_exit(2);
        }
    }
}

//Vstupní funkce
int parse(TokenStream *stream){
    if (stream == NULL) {
        fprintf(stderr, "Parser dostal prázdný ukazatel\n");
        error_exit(99);
    }

    stream_ptr = stream;
    token_index = 0;


    advance();
    parse_program();

    return 0;
}

