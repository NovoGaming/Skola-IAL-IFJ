/**
 * Projekt: Překladač jazyka IFJ26 (IFJ/IAL 2026/2027)
 * Autor:   Samuel Zubák (xzubaks00)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "lexer.h"

//structura pro n-dlouhý string
typedef struct{
    char *str;
    int length;
    int capacity;
}DynamicString;

//Inicializuje dynamický řetězec s počáteční kapacitou 4 bajty.
//Příjmá ukazatel na strukturu DynamicString.
//Vrací 0 při úspěchu, -1 naopak
int string_init(DynamicString *s){
    s->str = malloc(4);
    if(s->str == 0)
        return -1;  //kontrola mallocu

    s->capacity=4;
    return 0;
}

//Resetování stringu
//Příjmá ukazatel na strukturu DynamicString.
//Vrací 0 při úspěchu, při neúspěchu ukončí program s kódem 99.
int string_reset(DynamicString *s){
    if (s->str == NULL) {       //pokud ještě není vytvořen => vytvoření
        if (string_init(s)!=0) {
            exit(99);
        }
    }
    s->str[0]='\0';
    s->length=0; 

    return 0;
}

/**
 * Připojí jeden znak na konec dynamického řetězce a při potřebě zdvojnásobí kapacitu.
 * Příjmá s -> Ukazatel na cílový DynamicString.
 * Příjmá c -> Přidávaný znak.
 * Vrací 0 při úspěchu, -1 při selhání realokace paměti.
 */
int string_add_character(DynamicString *s, char c){
    if(s->capacity <= s->length+1){  //kontrola dostatečné kapacity
        s->capacity = s->capacity*2;    //zvětšní kapacity v případě nedostatku
        char *string_temp = realloc(s->str, s->capacity);
        if (string_temp==NULL) {
            return -1;
        }
        s->str=string_temp;
    }

    s->str[s->length]=c;
    s->length++;        //přidání znaku
    s->str[s->length]='\0';     

    return 0;
}

//funkce kontrolující zda se jedná o keyword
//Příjmá string s textem načteného slova
//Vrací odpovídající TokenType
TokenType is_token_kw(char* str){   
    if (strcmp(str,"def")==0) return TOKEN_KW_DEF;
    if (strcmp(str,"do")==0) return TOKEN_KW_DO;
    if (strcmp(str,"else")==0) return TOKEN_KW_ELSE;
    if (strcmp(str,"if")==0) return TOKEN_KW_IF;
    if (strcmp(str,"import")==0) return TOKEN_KW_IMPORT;
    if (strcmp(str,"return")==0) return TOKEN_KW_RETURN;
    if (strcmp(str,"then")==0) return TOKEN_KW_THEN;
    if (strcmp(str,"var")==0) return TOKEN_KW_VAR;
    if (strcmp(str,"val")==0) return TOKEN_KW_VAL;
    if (strcmp(str,"while")==0) return TOKEN_KW_WHILE;
    if (strcmp(str,"Int")==0) return TOKEN_KW_TYPE_INT;
    if (strcmp(str,"String")==0) return TOKEN_KW_TYPE_STRING;
    if (strcmp(str,"Double")==0) return TOKEN_KW_TYPE_DOUBLE;
    if (strcmp(str,"Unit")==0) return TOKEN_KW_TYPE_UNIT;
    return TOKEN_IDENTIFIER;
}

//Hlavní funkce
//Vrací token, v případě chyby exit(1)
Token get_next_token(){
    static DynamicString word = {NULL, 0, 0};
    string_reset(&word);
    
    int c = fgetc(stdin);
    static int bracket = 0;         //počet otevřených závorek (při >0 se neřeší odřádkování)
    static int start_of_line = 1;   //1 = čtení mezer, 2 = generování odsazení, 0 = není začátek
    static int block_stack[100];    //pole s hodnotami odsazení
    static int block_top = 0;       //úroven nejvyššího odsazení (bloku) 
    static int space_count = 0;     //počet mezer při odsazení

    int is_double = 0;              //pro ukončení double číslá

    // 1. Zpracování odsazení na začátku řádku mimo závork
    if (start_of_line > 0 && bracket == 0) {
        
        if (start_of_line == 1) {       
            space_count = 0;        //zjišění počtu mezer
            while (c == ' ') {
                space_count++;
                c = fgetc(stdin);
            }
            
            if (c == '\t') {
                fprintf(stderr, "Lexikalni chyba 1: Tabulator v odsazeni\n");
                exit(1);
            }

            //prázdné řádky a komentáře se ignorují
            if (c != '\n' && c != EOF && c != '/') {

                //Kontrola zda není odazení jiné než máme uložené
                if (space_count < block_stack[block_top]) {
                    int valid = 0;
                    for (int i = 0; i <= block_top; i++) {
                        if (block_stack[i] == space_count) valid = 1;
                    }
                    if (!valid) {   
                        fprintf(stderr, "Lexikalni chyba 1: Neplatna uroven odsazeni\n");
                        exit(1);
                    }
                }
                start_of_line = 2;      //Přechod do fáze generování tokenů odsazení
            }
        }

        if (start_of_line == 2) {
            if (space_count > block_stack[block_top]) { //vstup do vyššího bloku
                block_top++;
                block_stack[block_top] = space_count;
                start_of_line = 0;
                ungetc(c, stdin);
                
                Token token;
                token.type = TOKEN_BLOCK_START;
                return token;
                
            } else if (space_count < block_stack[block_top]) {  //výstup z nejvyššího bloku
                block_top--;
                ungetc(c, stdin);
            
                Token token;
                token.type = TOKEN_BLOCK_END;
                return token; 
                
            } else {    //setrvání ve stejném bloku
                start_of_line = 0; 
            }
        }

    } else {          
        while (isspace(c) && c != '\n') {   //mazání mezer uporstřed řádku   
            c = fgetc(stdin);
        }
    }

    // 2. Identifikátory a klíčová slova
    if (isalpha(c) || c == '_') {
        
        while (isalnum(c) || c == '_') {
            string_add_character(&word, c);
            c=fgetc(stdin);
        }ungetc(c, stdin);
        Token token;
        token.type = is_token_kw(word.str);
        if (token.type == TOKEN_IDENTIFIER) {
            token.attribute.s_val=strdup(word.str);
        }
        return token;
    }   

    // 3. Celočíselné a desetinné literály (případně samostatná tečka)
    else if (isdigit(c) || c == '.') {   
        int E_char = 0;     // Zda již číslo obsahuje exponent 'e'/'E'

        // Rozlišení mezi operátorem '.' a desetinným číslem začínajícím tečkou (např. '.5')
        if (c == '.') {
            c = fgetc(stdin);
            if (isdigit(c)==0) {
                ungetc(c, stdin);
                Token token;
                token.type = TOKEN_DOT;
                return token;
            }
            ungetc(c, stdin);
            c = '.';
        }

        // Nenulové číslo nesmí začínat úvodní nulou
        if (c == '0') {
            c = fgetc(stdin);
            if (isdigit(c) || c == '_') {
                fprintf(stderr,"Lexikální chyba 1: 0 na začátku nenulového čísla  \n");   
                exit(1);
            }
            ungetc(c, stdin);
            c = '0';
        }

        while (isdigit(c) || c =='.' || c=='_' || c=='e' || c=='E' || c=='d' || c=='D') {      

            switch (c) {

                // Oddělovač číslic '_' se do výsledné hodnoty neukládá
                case '_':
                    c = fgetc(stdin);
                    if (!isdigit(c) && c != '_') {  //za '_' musí následovat číslo nebo další '_'
                        fprintf(stderr,"Lexikální chyba 1: Za '_' v číslé nenásleduje číslo ani '_' \n");   
                        exit(1);
                    }
                    continue;
                
                case '.':
                    if (is_double != 0) {   //získáme druhou "." => číslo skončilo
                        ungetc(c, stdin);
                        Token token;
                        token.type = TOKEN_LIT_DOUBLE;
                        char* end;
                        token.attribute.d_val=strtod(word.str, &end);
                        return token;

                    }else {
                        is_double++;    //první tečka => změna na double
                        c = fgetc(stdin);
                        
                        if (!isdigit(c)) {  //kontrola zda za '.' následuje číslice
                            ungetc(c, stdin);
                            c = '.';
                            ungetc(c, stdin);
                            Token token;
                            token.type = TOKEN_LIT_INT;
                            token.attribute.i_val = atoi(word.str);
                            return token;
                        }
                        string_add_character(&word, '.');
                        continue;
                    }
                    break;
                    

                case 'e':
                case 'E':

                    if (E_char == 0){   //číslo může obsahovat jen jedno E/e
                        E_char++;
                        is_double = 1;
                        string_add_character(&word, c);
                        c=fgetc(stdin);

                        //za E/e může nasledovat +/-
                        if (c=='+' || c=='-') {
                            string_add_character(&word, c);
                            c=fgetc(stdin);
                        }

                        //za "E/e" musí náalsedovat číslo
                        if (!isdigit(c)) {  
                            fprintf(stderr,"Lexikální chyba 1: Nepllatný exponent \n");   
                            exit(1);
                        }
                        string_add_character(&word, c);
                        c = fgetc(stdin);
                        continue;

                    }else {
                       fprintf(stderr,"Lexikální chyba 1:Více než 1 'E/e' v čísle \n");   
                        exit(1);
                    }

                // Nepovinná přípona 'd'/'D' pro typ Double (číslo tim automaticky končí)
                case 'D':
                case 'd':
                    string_add_character(&word, c);

                    Token token;
                    token.type = TOKEN_LIT_DOUBLE;
                    char* end;
                    token.attribute.d_val=strtod(word.str, &end);
                    return token;
                
                default:
                    string_add_character(&word, c);
                    c=fgetc(stdin);
            }
        }
        ungetc(c, stdin);

        //Rozhodnutí zda se jedná o double nebo int
        if (is_double !=0) {
                Token token;
                token.type = TOKEN_LIT_DOUBLE;
                char* end;
                token.attribute.d_val=strtod(word.str, &end);
                return token;
        }

        Token token;
        token.type = TOKEN_LIT_INT;
        token.attribute.i_val = atoi(word.str);
        return token;
        


    //4. Čtení stringů
    }else if (c == '"') {           

        c = fgetc(stdin);

        if (c == '"') {             
            c = fgetc(stdin);

            //větev pro prázdný string ""
            if (c != '"') {         
                ungetc(c, stdin);
                Token token;
                token.type = TOKEN_LIT_STRING;
                token.attribute.s_val=strdup(word.str);
                return token;
            }

            // Víceřádkový řetězec """..."""
            c = fgetc(stdin);
            int quot=0; //počet po sobě jdoucích uvozovek (3 po sobě ukončují)
           
            while (1) {
                if (c == EOF) {
                fprintf(stderr, "Lexikalni chyba 1: Neukonceny vicekradkovy string\n");
                exit(1);
                }

                if (c=='"') {       
                    quot++;

                    if (quot>2) {   //pokud jsou 3 uvozovky za sebou, string končí
                        Token token;
                        token.type = TOKEN_LIT_STRING;
                        token.attribute.s_val=strdup(word.str);
                        return token;
                    }

                }else {
                    //vypíše uvozovky, pokud nejsou 3 za sebou a resetuje počítadlo
                    for (int i = 0; i<quot; i++) {  
                        string_add_character(&word, '"');
                    }

                    quot = 0;
                    string_add_character(&word, c);
                }
                c=fgetc(stdin);
            }

        }else {

            //Větev pro jednořádkový string
            while (c!='"') {       
                if (c=='\n'||c==EOF) {
                    fprintf(stderr, "Lexikální chyba 1: Jednořádkový string obsahuje EOL/EOF\n");
                    exit(1);
                }
                //podporují se určité escape sekvence
                if (c=='\\') {
                    c=fgetc(stdin);
                    switch (c) {    
                        case '\\':
                            string_add_character(&word, '\\');
                            break;
                        case '"':
                            string_add_character(&word, '"');
                            break;
                        case 'n':
                            string_add_character(&word, '\n');
                            break;
                        case 'r':
                            string_add_character(&word, '\r');
                            break;
                        case 't':
                            string_add_character(&word, '\t');
                            break;
                        default:
                            fprintf(stderr, "Lexikální chyba 1: Nepodporovaná escape sekvence\n");
                            exit(1);
                            break;
                    }
                }else { //pro obyčejné znaky
                    string_add_character(&word, c);
                }
                c=fgetc(stdin);
            }
            Token token;
            token.type = TOKEN_LIT_STRING;
            token.attribute.s_val=strdup(word.str);
            return token;
        }



    }
    //speciální znaky
    else {                       
        Token token;
        //swicth pro všechny podporované speciální znaky
        switch (c) {
            case '=':
                c = fgetc(stdin);

                if (c=='=') {
                    token.type = TOKEN_EQ;
                    return token;
                }
                ungetc(c, stdin);
                token.type = TOKEN_OP_ASSIGN;
                return token;

            case '+':
                token.type = TOKEN_OP_PLUS;
                return token;

            case '-':
                token.type = TOKEN_OP_MINUS;
                return token;

            case '*':
                token.type = TOKEN_OP_MUL;
                return token;

            case '/':   //case kde se řeší komentáře
                c = fgetc(stdin);
                int star = 0;       //počítadlo "otevření" komentáře
                int new_line = 0;   // Počet znaků '\n' uvnitř blokového komentáře

                //jendořádkový komentář
                if (c=='/') {   
                    while (c!='\n' && c!=EOF) {
                        c = fgetc(stdin);
                    }
                    ungetc(c,stdin);
                    return get_next_token();

                //víceřádkový komentář
                }else if (c=='*') {
                    star++;
                    while (star>0) {
                        c = fgetc(stdin);
                        
                        //switch pro zjištění konce komentáře
                        switch (c) {
                            //hledání /*
                            case '/':
                                c = fgetc(stdin);
                                if (c=='*') {
                                    star++;
                                }else {
                                    ungetc(c, stdin);
                                }
                                break;

                            //hledání */
                            case '*':
                                c = fgetc(stdin);
                                if (c=='/') {
                                    star--;
                                }else {
                                    ungetc(c, stdin);
                                }
                                break;

                            case '\n':
                                new_line++;
                                break;

                            case EOF:
                                fprintf(stderr, "Lexikalni chyba 1: Neukonceny blokovy komentar\n");
                                exit(1);
                        }
                    }

                    //pokud komentář obsahuje \n, chová se jako EOL
                    if (new_line > 0 && bracket == 0) { 
                        start_of_line = 1;
                        token.type = TOKEN_EOL;
                        return token;

                    }else {
                        return get_next_token();
                    }
                }
                ungetc(c, stdin);
                token.type = TOKEN_OP_DIV;
                return token;

            case '<':
                c = fgetc(stdin);
                if (c=='=') {
                    token.type = TOKEN_LTE;
                    return token;
                }ungetc(c, stdin);
                token.type = TOKEN_LT;
                return token;

            case '>':
                c = fgetc(stdin);
                if (c=='=') {
                    token.type = TOKEN_GTE;
                    return token;
                }ungetc(c, stdin);
                token.type = TOKEN_GT;
                return token;

            case '(':
                bracket++;
                token.type = TOKEN_LBRAC;
                return token;
            
            case ')':
                bracket--;
                token.type = TOKEN_RBRAC;
                return token;
            
            case ':':
                token.type = TOKEN_COLON;
                return token;
            
            case ',':
                token.type = TOKEN_COMMA;
                return token;
            
            case '@':
                token.type = TOKEN_AT;
                return token;

            case ';':
                token.type = TOKEN_SEMICOLON;
                return token;
            
            case '!':
                c = fgetc(stdin);
                if (c=='=') {
                    token.type = TOKEN_NEQ;
                    return token;
                }ungetc(c, stdin);
                    fprintf(stderr, "Lexikální chyba 1:Neplatný znak\n");
                    exit(1);

            // Před koncem souboru uzavřeme všechny otevřené odsazené bloky
            case EOF:
                if (block_top > 0) {
                    block_top--;
                    token.type = TOKEN_BLOCK_END;
                    return token;
                }
                token.type = TOKEN_EOF;
                return token;
            
            case '\n':
                //pokud jsme v závorce, EOL se nepočítá
                if (bracket > 0 ) { 
                    return get_next_token();
                }
                start_of_line = 1;
                token.type = TOKEN_EOL;
                return token;
            
            default:
                fprintf(stderr, "Lexikalni chyba 1: Neznamy znak '%c'\n", c);
                exit(1);
        }
    }
    Token end;
    end.type = TOKEN_EOF;
    return end;
}


/* 
* Načte všechny tokeny ze vstupu do TokenStream
* Paremetr stream -> Ukazatel na strukturu TokenStream pro uložení tokenů.
* Vrací 0 při úspěšné lexikální analýze, při interní chybě volá exit(99).
*/
int lexer(TokenStream* stream){
    if(stream==NULL){
        fprintf(stderr, "Main předal prázdný ukazatel\n");
        exit(99);
    }

    //inicializace streamu při prvníím použití
    if (stream->tokens==NULL) {
        stream->capacity = 128;
        stream->length = 0;
        stream->tokens = malloc(stream->capacity*sizeof(Token));
        if (stream->tokens==NULL) {
            fprintf(stderr, "Chyba alokace\n");
            exit(99);
        }
    }

    Token currentToken;

    //while cyklus dookud se neprojdou všechny tokeny (Do cyklu EOF)
    do {
        currentToken = get_next_token();

        //kontrola kapacity a její případné navýšení
        if (stream->length >= stream->capacity) {
            stream->capacity *= 2;
            Token *temp = realloc(stream->tokens, stream->capacity * sizeof(Token));
            if (temp == NULL) {
                fprintf(stderr, "Chyba alokace\n");
                exit(99);
            }
            stream->tokens = temp;
        }

        //uložení tokeknu na daklší místo ve streamu
        stream->tokens[stream->length]=currentToken;
        stream->length++;

    }while (currentToken.type!=TOKEN_EOF);

    return 0;
}