%{
#include "ast.h"
#include "parser.tab.h"
#include "string_utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int show_tokens = 0;
int lexical_errors = 0;
int previous_token_line = 0;
int previous_token = 0;
int open_braces = 0;
int open_parens = 0;
int parens_before_semicolon = 0;
int current_block = 0;
static int pending_block = 0;
static int last_token_line = 0;
static int last_token = 0;

static void print_token(const char *name) {
    printf("  linea %-3d %-22s %s\n", yylineno, name, yytext);
}

#define TOKEN(t) do {                         \
        previous_token_line = last_token_line; \
        last_token_line = yylineno;            \
        previous_token = last_token;           \
        last_token = t;                        \
        if (show_tokens) print_token(#t);      \
        return t;                              \
    } while (0)

static void lexical_error(const char *message) {
    lexical_errors++;
    fprintf(stderr, "DERROTA en la linea %d: %s '%s'\n", yylineno, message, yytext);
}
%}

%option noyywrap
%option yylineno
%option 8bit

%%

[ \t\r\n]+             ; /* Skip whitespace */
"#".*                  ;

"fundar_ciudad"        { yylval.line = yylineno; TOKEN(TOKEN_PROGRAM_START); }
"victoria"             { yylval.line = yylineno; TOKEN(TOKEN_PROGRAM_END); }
"reclutar"             { yylval.line = yylineno; TOKEN(TOKEN_RECRUIT); }
"estrategia"           { pending_block = TOKEN_FUNCTION; yylval.line = yylineno; TOKEN(TOKEN_FUNCTION); }
"tributo"              { yylval.line = yylineno; TOKEN(TOKEN_RETURN); }
"nada"                 { yylval.line = yylineno; TOKEN(TOKEN_NOTHING); }
"si"                   { pending_block = TOKEN_IF; yylval.line = yylineno; TOKEN(TOKEN_IF); }
"sino"                 { pending_block = TOKEN_IF; yylval.line = yylineno; TOKEN(TOKEN_ELSE); }
"mientras"             { pending_block = TOKEN_WHILE; yylval.line = yylineno; TOKEN(TOKEN_WHILE); }
"mundo"                { pending_block = TOKEN_WORLD; yylval.line = yylineno; TOKEN(TOKEN_WORLD); }
"imperio"              { pending_block = TOKEN_EMPIRE; yylval.line = yylineno; TOKEN(TOKEN_EMPIRE); }
"tamano"               { yylval.line = yylineno; TOKEN(TOKEN_SIZE); }
"terreno"              { yylval.line = yylineno; TOKEN(TOKEN_TERRAIN); }
"agua"                 { yylval.line = yylineno; TOKEN(TOKEN_WATER); }
"poblar"               { yylval.line = yylineno; TOKEN(TOKEN_POPULATE); }
"tesoro"               { yylval.line = yylineno; TOKEN(TOKEN_TREASURE); }
"clima"                { yylval.line = yylineno; TOKEN(TOKEN_CLIMATE); }
"relieve"              { yylval.line = yylineno; TOKEN(TOKEN_RELIEF); }
"bosques"              { yylval.line = yylineno; TOKEN(TOKEN_FORESTS); }
"fieras"               { yylval.line = yylineno; TOKEN(TOKEN_ANIMAL); }
"construir"            { yylval.line = yylineno; TOKEN(TOKEN_BUILD); }
"muralla"              { yylval.line = yylineno; TOKEN(TOKEN_WALL); }
"barrio"               { pending_block = TOKEN_OUTPOST; yylval.line = yylineno; TOKEN(TOKEN_OUTPOST); }
"afueras"              { pending_block = TOKEN_OUTSKIRTS; yylval.line = yylineno; TOKEN(TOKEN_OUTSKIRTS); }
"en"                   { pending_block = TOKEN_IN; yylval.line = yylineno; TOKEN(TOKEN_IN); }

"recurso"              { yylval.type.value = TYPE_RECURSO; yylval.type.line = yylineno; TOKEN(TOKEN_TYPE); }
"epoca"                { yylval.type.value = TYPE_EPOCA;   yylval.type.line = yylineno; TOKEN(TOKEN_TYPE); }
"moral"                { yylval.type.value = TYPE_MORAL;   yylval.type.line = yylineno; TOKEN(TOKEN_TYPE); }
"heroe"                { yylval.type.value = TYPE_HEROE;   yylval.type.line = yylineno; TOKEN(TOKEN_TYPE); }
"aliado"               { yylval.type.value = TYPE_ALIADO;  yylval.type.line = yylineno; TOKEN(TOKEN_TYPE); }

"paz"                  { yylval.boolean.value = 1; yylval.boolean.line = yylineno; TOKEN(TOKEN_BOOL_LITERAL); }
"guerra"               { yylval.boolean.value = 0; yylval.boolean.line = yylineno; TOKEN(TOKEN_BOOL_LITERAL); }

"<-"                   { yylval.line = yylineno; TOKEN(TOKEN_ARROW); }
"=="                   { TOKEN(TOKEN_EQ); }
"!="                   { TOKEN(TOKEN_NE); }
"<="                   { TOKEN(TOKEN_LE); }
">="                   { TOKEN(TOKEN_GE); }
"<"                    { TOKEN('<'); }
">"                    { TOKEN('>'); }
";"                    { parens_before_semicolon = open_parens; open_parens = 0; TOKEN(';'); }
"="                    { TOKEN('='); }
","                    { TOKEN(','); }
":"                    { TOKEN(':'); }
"("                    { open_parens++; TOKEN('('); }
")"                    { open_parens--; TOKEN(')'); }
"{"                    { open_braces++; current_block = pending_block; TOKEN('{'); }
"}"                    { open_braces--; TOKEN('}'); }
"["                    { TOKEN('['); }
"]"                    { TOKEN(']'); }
"."                    { TOKEN('.'); }
"+"                    { TOKEN('+'); }
"-"                    { TOKEN('-'); }
"*"                    { TOKEN('*'); }
"/"                    { TOKEN('/'); }

\"[^"\n]*\"            {
                         /* Strip quotes */
                         yytext[yyleng - 1] = '\0';
                         yylval.str.text = string_copy(yytext + 1);
                         yylval.str.line = yylineno;
                         yytext[yyleng - 1] = '"';
                         TOKEN(TOKEN_STRING_LITERAL);
                       }
\"[^"\n]*              {
                         lexical_error("el texto no tiene comillas de cierre:");
                         yylval.str.text = string_copy(yytext + 1);
                         yylval.str.line = yylineno;
                         TOKEN(TOKEN_STRING_LITERAL);
                       }

[0-9]+\.[0-9]+         { yylval.dec.value = atof(yytext); yylval.dec.line = yylineno; TOKEN(TOKEN_FLOAT_LITERAL); }
[0-9]+                 { yylval.num.value = atol(yytext); yylval.num.line = yylineno; TOKEN(TOKEN_INT_LITERAL); }

[0-9]+[a-zA-Z_][a-zA-Z0-9_]*  {
                         lexical_error("un nombre no puede empezar con numero:");
                         yylval.str.text = string_copy(yytext);
                         yylval.str.line = yylineno;
                         TOKEN(TOKEN_IDENTIFIER);
                       }
[a-zA-Z_][a-zA-Z0-9_]* { yylval.str.text = string_copy(yytext); yylval.str.line = yylineno; TOKEN(TOKEN_IDENTIFIER); }

[a-zA-Z0-9_\x80-\xff]*[\x80-\xff][a-zA-Z0-9_\x80-\xff]*  {
                         lexical_error("los nombres no llevan tildes ni ene:");
                         yylval.str.text = string_copy(yytext);
                         yylval.str.line = yylineno;
                         TOKEN(TOKEN_IDENTIFIER);
                       }

.                      { lexical_error("simbolo no reconocido:"); }

%%
