/*
 * Projekt: Překladač jazyka IFJ26 (IFJ/IAL 2026/2027)
 * Autor:   Samuel Zubák (xzubaks00)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "Lexer/lexer.h"
#include "expression.h"

static TokenStream *stream_ptr = NULL;
static int token_index; 
static Token current_token; // obsahuje právě zpracovávaný token


/*
 * Uvolní dosud nezpracované dynamické řetězce v proudu tokenů a ukoční s exit(num)
 * Parametr num -> Návratový chybový kód dle specifikace.
 */
void error_exit(int num){
    for (int i = token_index; i < stream_ptr->length; i++) {
        // Projde zbývající tokeny ve streamu a uvolní alokované řetězce (identifikátory a stringy)
        if (stream_ptr->tokens[i].type == TOKEN_IDENTIFIER || stream_ptr->tokens[i].type == TOKEN_LIT_STRING ) {
            free(stream_ptr->tokens[i].attribute.s_val);
        }
    }

    free(stream_ptr->tokens);
    exit(num);

}

/*
 * Posune parser na další token v proudu tokenů (aktualizuje current_token).
 * Pokud už byly vyčerpány všechny tokeny ve streamu, nastaví TOKEN_EOF.
 */
void advance(){

    //kontrola přetoku přes délku streamu
    if (token_index < stream_ptr->length) {
        current_token = stream_ptr->tokens[token_index];
        token_index++;

    }else {
        current_token.type = TOKEN_EOF;
    }
}

/*
 * Ověří, že aktuální token odpovídá očekávanému typu, a posune se na další token.
 * Parametr expected -> Očekávaný typ tokenu (TokenType).
 * Při neshodě vypíše chybové hlášení na stderr a ukončí překlad s chybou 2.
 */
void expect(TokenType expected){

    if (current_token.type == expected) {
        advance();

    }else {
        fprintf(stderr, "Neocekavany token:%d (ocekavany:%d)\n",current_token.type,expected);
        error_exit(2);
    }
}

/*
 * Ověří, že aktuální token je identifikátor a UVOLNÍ HO (rozdíl oproti expect())
 * Při neshodě ukončí překlad se syntaktickou chybou 2.
 */
void expect_identifier(){
    if (current_token.type==TOKEN_IDENTIFIER) { 
            free(current_token.attribute.s_val);
            advance();

        }else {
            fprintf(stderr, "Neocekavany token:%d (ocekavany:Token_IDENTIFIER)\n",current_token.type);
            error_exit(2);
        }


}

/*
 * Ověří korektní ukončení příkazu.
 * - TOKEN_EOL nebo TOKEN_SEMICOLON: oddělovač příkazů zkonzumuje a posune se dál.
 * - TOKEN_EOF nebo TOKEN_BLOCK_END: konec souboru/bloku příkaz také ukončuje, ale nekonzumuje
 * - Jiný token: syntaktická chyba 2.
 */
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

//přeskočení všech po sobě jdoucích EOL tokenů
void skip_EOL(){
    while (current_token.type==TOKEN_EOL) {
        advance();
    }
}

/*
 * Zpracuje povinný úvodní prolog programu ve tvaru "import ifj26.*"  EOL.
 * Před prologem povoluje prázdné řádky.
 */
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

/*
 * Funkce volaná z expression.c při analýze výrazu.
 * Posune proud tokenů o jeden krok vpřed a vrátí nový aktuální token.
 */
Token expr_get_next_token() {
    advance();
    return current_token;
}

/*
 * Zpracuje seznam formálních parametrů v hlavičce funkce uvnitř závorek '(...)'.
 * Očekávaný tvar jednoho parametru: "id: DatovýTyp", oddělené čárkou.
 * Povoluje prázdný seznam i koncovou čárku bezprostředně před ')'.
 */
void parse_params(){
    // Prázdný seznam parametrů -> rovnou vracíme řízení volajícímu
    if (current_token.type == TOKEN_RBRAC) {
        return;
    }

    while (1) {

        expect_identifier();              // Jméno parametru
        expect(TOKEN_COLON);    //očekáváme :

        //za : musí následovat int/string/double/unit
        if (current_token.type == TOKEN_KW_TYPE_INT || 
            current_token.type == TOKEN_KW_TYPE_STRING ||
            current_token.type == TOKEN_KW_TYPE_DOUBLE||
            current_token.type == TOKEN_KW_TYPE_UNIT) {
                
                advance();

        }else {
            fprintf(stderr, "Neocekavany token:%d (ocekavany:datový typ)\n",current_token.type);
            error_exit(2);
        }

        // Pokud následuje čárka, zpracujeme další parametr
        if (current_token.type == TOKEN_COMMA) {
            advance();
            if (current_token.type == TOKEN_RBRAC) {    //za "," může následovat rvovnou pravá závorka
                break;
            }
        } else {
            break; 
        }
    }
}

/*
 * Zpracuje seznam argumentů při volání funkce uvnitř závorek '(...)'.
 * Argumentem smí být pouze term:
 *   - identifikátor proměnné
 *   - číselný literál
 *   - String
 *   - Unit
 */
void parse_call_args() {
    if (current_token.type == TOKEN_RBRAC){ //v případě prázdné funkce
        return; 
    }

    while (1) {
        // Číselný literál s unárním znaménkem (např. -5)
        if (current_token.type == TOKEN_OP_MINUS || current_token.type == TOKEN_OP_PLUS) {
            advance();
            if (current_token.type != TOKEN_LIT_INT && current_token.type != TOKEN_LIT_DOUBLE) {
                fprintf(stderr, "Chyba 2: Za unarnim znamenkem v argumentu musi byt cislo\n");
                error_exit(2);
            }
            advance();
        // String nebo identifikátor proměnné    
        }else if(current_token.type == TOKEN_LIT_STRING || current_token.type == TOKEN_IDENTIFIER){ 
            free(current_token.attribute.s_val);
            advance();

        // Kladný číselný literál (Int / Double)    
        }else if (current_token.type == TOKEN_LIT_DOUBLE || current_token.type == TOKEN_LIT_INT) {
            advance();
        
        // Literál hodnoty typu Unit: '()'    
        }else if (current_token.type == TOKEN_LBRAC) {
            advance();
            expect(TOKEN_RBRAC);
           
        }else {
                fprintf(stderr, "Chyba 2: argument obsahuje výraz");
                error_exit(2);
        }

            
        // Konec seznamu argumentů, pokud nenásleduje čárka 
        if (current_token.type != TOKEN_COMMA) {
            break;
        }
        advance();
        // Podpora koncové čárky před uzavírací závorkou ')'
        if (current_token.type == TOKEN_RBRAC) {
            break;
        }
    }
}

/*
 * Zpracuje pravou stranu přiřazení, inicializace proměnné, příkazu return
 * nebo těla jednořádkové funkce.
 *
 * Pomocí lookaheadu rozlišuje:
 *   - volání funkce: pokud je aktuální token ID a hned za ním následuje '('
 *   - obecný výraz:  ve všech ostatních případech
 */
void parse_expression_or_call(){
    if ((current_token.type == TOKEN_IDENTIFIER) && (token_index < stream_ptr->length) && stream_ptr->tokens[token_index].type == TOKEN_LBRAC){
        // Větev pro volání funkce: id(argumenty)
        free(current_token.attribute.s_val);
        advance();
        expect(TOKEN_LBRAC);
        parse_call_args();
        expect(TOKEN_RBRAC);

    }else {
        // Větev pro obecný výraz
        parse_expression(&current_token);
    }

    expect_statement_end();

}

/*
 * Zpracuje definici lokální proměnné:
 *   (val || var) id [: DatovýTyp] = výraz-nebo-volání
 */
void parse_variable(){
    advance(); //máme jistotu, že máme val/var, mmůžeme posunout
    expect_identifier();

    // Nepovinná anotace typu za dvojtečkou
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
    
    expect(TOKEN_OP_ASSIGN);    //poviné "="

    parse_expression_or_call();

}

/*
 * Zpracuje příkaz uvnitř bloku, který začíná identifikátorem.
 * Podle lookaheadu rozlišuje:
 *   1. Samostatný výraz (např. "result" na konci funkce nebo "x + 1") -> token za ID není '(' ani '='
 *   2. Příkaz přiřazení ("x = výraz-nebo-volání") -> za ID je '='
 *   3. Samostatné volání funkce ("foo(arg1, arg2)") -> za ID je '('
 */
void parse_assignment_or_call(){     
    
    // Pokud za identifikátorem nenásleduje '(' ani '=' -> samostatně stojící výraz
    if (token_index < stream_ptr->length &&
        stream_ptr->tokens[token_index].type != TOKEN_LBRAC && 
        stream_ptr->tokens[token_index].type != TOKEN_OP_ASSIGN) {
        parse_expression(&current_token);
        expect_statement_end();

    }else{

        expect_identifier();    //máme jistotu ID
        
        switch (current_token.type) {
            // Větev pro přiřazení hodnoty do proměnné: id = ...
            case TOKEN_OP_ASSIGN:
                advance();
                parse_expression_or_call();
                break;

            // Větev pro volání funkce: id(...)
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

/*
 * Zpracuje odsazený blok příkazů
 * Cyklus běží, dokud nenarazí na konec bloku nebo konec souboru
 */
void parse_block(){     

    while (current_token.type!=TOKEN_BLOCK_END && current_token.type != TOKEN_EOF) {
        
        switch (current_token.type) {
            // Prázdné řádky a oddělovače příkazů se přeskočí
            case TOKEN_EOL:         
            case TOKEN_SEMICOLON:
                advance();
                break;

            //pro tokeny Var/Val se řeší deklarace
            case TOKEN_KW_VAL:     
            case TOKEN_KW_VAR:
                parse_variable();
                break;

            //pro tokeny ID se řeší přiřazení/volání funkce
            case TOKEN_IDENTIFIER:
                parse_assignment_or_call();
                break;

            // Podmíněnka: if <podmínka> then <EOL> <blok> else <EOL> <blok>
            case TOKEN_KW_IF:
                advance();
                parse_expression(&current_token); // Podmínka (relační výraz)
                expect(TOKEN_KW_THEN);
                expect(TOKEN_EOL);
                skip_EOL();
                expect(TOKEN_BLOCK_START);        // Začátek odsazeného bloku then
                parse_block();
                expect(TOKEN_BLOCK_END);          // Konec then

                skip_EOL();
                expect(TOKEN_KW_ELSE);            // Else na stejné úrovni odsazení
                expect(TOKEN_EOL);
                skip_EOL();
                expect(TOKEN_BLOCK_START);        // Začátek odsazeného bloku else
                parse_block();
                expect(TOKEN_BLOCK_END);          // Konec else
                break;

            // Cyklus while: while <podmínka> do <EOL> <blok>
            case TOKEN_KW_WHILE:
                advance();
                parse_expression(&current_token); // Podmínka cyklu
                expect(TOKEN_KW_DO);
                expect(TOKEN_EOL);
                skip_EOL();
                expect(TOKEN_BLOCK_START);        // Začátek odsazeného těla cyklu
                parse_block();
                expect(TOKEN_BLOCK_END);          // Konec těla cyklu
                break;

            // Příkaz návratu z funkce: "return" || "return <výraz-nebo-volání>"
            case TOKEN_KW_RETURN:
                advance();
                if (current_token.type == TOKEN_EOL || current_token.type == TOKEN_SEMICOLON) {
                    advance();
                    break;
                }else {
                    parse_expression_or_call();
                    break;
                }

            // Samostatně stojící výraz (např. union || aritmetický výraz jako výsledek funkce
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

/*
 * Zpracuje definici funkce
 *   - jednořádková:  def id(parametry) [: typ] = výraz-nebo-volání
 *   - víceřádková:   def id(parametry) [: typ] = <EOL> <odsazený-blok>
 */
void parse_function(){
    expect(TOKEN_KW_DEF); //očekáváme DEF

    expect_identifier();
    expect(TOKEN_LBRAC);    //očekáváme (
    parse_params();
    expect(TOKEN_RBRAC);    //očekáváme )

    //za závorkou může, ALE NEMUSÍ následovat : a typ funkce
    if (current_token.type == TOKEN_COLON) {    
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

    // Povinné '=' před tělem funkce
    expect(TOKEN_OP_ASSIGN);

    // Pokud za '=' následuje konec řádku, jde o víceřádkové tělo (odsazený blok);
    // jinak jde o jednořádkovou definici funkce s jedním výrazem či voláním.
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



/*
 * Zpracuje vstupní program
 * povinný prolog následovaný libovolným počtem globálních definic funkcí
 * (vstupní funkce může být uvozena anotací @main na stejném nebo předchozím řádku).
 */
void parse_program(){
    parse_prolog();

    while (current_token.type != TOKEN_EOF) {
        switch (current_token.type) {
            case TOKEN_EOL:
                skip_EOL();
                break;
            
            // Anotace vstupní funkce '@main' následovaná definicí 'def ...'
            case TOKEN_AT:
                advance();
                if (current_token.type == TOKEN_IDENTIFIER && strcmp(current_token.attribute.s_val, "main") == 0) {
                    free(current_token.attribute.s_val);
                    advance();

                    // '@main' může být na samostatném řádku před 'def'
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

/*
 * Vstupní bod parseru
 * Parametr stream -> Ukazatel na naplněný TokenStream z lexeru
 * Vrací 0, pokud je celý vstupní program syntakticky platný; při chybě volá error_exit().
 */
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

