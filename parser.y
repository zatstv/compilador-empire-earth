%{
#include "ast.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern int yylex();
extern int yylineno;
extern char *yytext;
extern int previous_token_line;
extern int previous_token;
extern int open_braces;
extern int parens_before_semicolon;
extern int current_block;
void yyerror(const char *s);

ASTNode *ast_root = NULL;
int syntax_errors = 0;

static void syntax_defeat(int line, const char *message, const char *name) {
    syntax_errors++;
    fprintf(stderr, "DERROTA en la linea %d: %s '%s'\n", line, message, name);
}
%}

%code requires {
#include "ast.h"
}

%union {
    int line;
    struct { long value; int line; } num;
    struct { double value; int line; } dec;
    struct { char *text; int line; } str;
    struct { int value; int line; } boolean;
    struct { DataType value; int line; } type;
    struct ASTNode *node;
    struct FunctionParameter *parameter;
    DataType data_type;
}

%token <line> TOKEN_PROGRAM_START TOKEN_PROGRAM_END TOKEN_RECRUIT TOKEN_ARROW
%token <line> TOKEN_FUNCTION TOKEN_RETURN TOKEN_NOTHING
%token <line> TOKEN_WORLD TOKEN_EMPIRE TOKEN_SIZE TOKEN_TERRAIN TOKEN_WATER
%token <line> TOKEN_POPULATE TOKEN_TREASURE TOKEN_IN
%token <line> TOKEN_CLIMATE TOKEN_ANIMAL TOKEN_BUILD TOKEN_RELIEF TOKEN_FORESTS TOKEN_WALL TOKEN_OUTPOST TOKEN_OUTSKIRTS
%token <line> TOKEN_IF TOKEN_ELSE TOKEN_WHILE
%token TOKEN_EQ TOKEN_NE TOKEN_LE TOKEN_GE
%token <type> TOKEN_TYPE
%token <str> TOKEN_IDENTIFIER
%token <str> TOKEN_STRING_LITERAL
%token <num> TOKEN_INT_LITERAL
%token <dec> TOKEN_FLOAT_LITERAL
%token <boolean> TOKEN_BOOL_LITERAL

%destructor { free($$.text); } <str>
%destructor { free_ast($$); } <node>
%destructor { free_parameters($$); } <parameter>

%nonassoc TOKEN_EQ TOKEN_NE '<' '>' TOKEN_LE TOKEN_GE
%left '+' '-'
%left '*' '/'

//any of these non-terminal rules produce a result
%type <node> statement_list statement var_declaration identifier_list assignment expression
%type <node> function_declaration function_statement_list function_statement return_statement
%type <node> function_call optional_arguments argument_list
%type <node> world_declaration world_setting_list world_setting
%type <node> empire_declaration empire_statement_list empire_statement
%type <node> empire_item epoch_block outpost_block outskirts_block epoch_statement_list epoch_statement
%type <node> if_statement block optional_else_block while_statement
%type <node> array_method_call
%type <parameter> optional_parameters parameter_list parameter
%type <data_type> return_type value_type

%%

program:
    TOKEN_PROGRAM_START statement_list TOKEN_PROGRAM_END {
        ast_root = $2;
    }
    | TOKEN_PROGRAM_START TOKEN_PROGRAM_END {
        ast_root = NULL;
    }
    ;

statement_list:
    statement {
        $$ = $1;
    }
    | statement_list statement {
        /* Append to linked list */
        $$ = append_statement($1, $2);
    }
    ;

statement:
    var_declaration ';' {
        $$ = $1;
    }
    | assignment ';' {
        $$ = $1;
    }
    | function_declaration {
        $$ = $1;
    }
    | function_call ';' {
        $$ = $1;
    }
    | array_method_call ';' {
        $$ = $1;
    }
    | world_declaration {
        $$ = $1;
    }
    | empire_declaration {
        $$ = $1;
    }
    | if_statement {
        $$ = $1;
    }
    | while_statement {
        $$ = $1;
    }
    | error ';' {
        yyerrok;
        $$ = NULL;
    }
    ;

world_declaration:
    TOKEN_WORLD TOKEN_STRING_LITERAL '{' world_setting_list '}' {
        $$ = create_block_decl(WORLD_DECL, $2.text, $4, $1);
        free($2.text);
    }
    | TOKEN_WORLD error '}' {
        yyerrok;
        $$ = NULL;
    }
    ;

world_setting_list:
    { $$ = NULL; }
    | world_setting_list world_setting {
        $$ = append_statement($1, $2);
    }
    ;

world_setting:
    TOKEN_SIZE TOKEN_IDENTIFIER ';' {
        $$ = create_world_item(SIZE_STMT, $2.text, NULL, $1);
        free($2.text);
    }
    | TOKEN_TERRAIN TOKEN_IDENTIFIER ';' {
        $$ = create_world_item(TERRAIN_STMT, $2.text, NULL, $1);
        free($2.text);
    }
    | TOKEN_WATER expression ';' {
        $$ = create_world_item(WATER_STMT, NULL, $2, $1);
    }
    | TOKEN_CLIMATE TOKEN_IDENTIFIER ';' {
        $$ = create_world_item(CLIMATE_STMT, $2.text, NULL, $1);
        free($2.text);
    }
    | TOKEN_RELIEF TOKEN_IDENTIFIER ';' {
        $$ = create_world_item(RELIEF_STMT, $2.text, NULL, $1);
        free($2.text);
    }
    | TOKEN_FORESTS TOKEN_IDENTIFIER ';' {
        $$ = create_world_item(FOREST_STMT, $2.text, NULL, $1);
        free($2.text);
    }
    | error ';' {
        yyerrok;
        $$ = NULL;
    }
    ;

empire_declaration:
    TOKEN_EMPIRE TOKEN_IDENTIFIER '{' empire_statement_list '}' {
        $$ = create_block_decl(EMPIRE_DECL, $2.text, $4, $1);
        free($2.text);
    }
    | TOKEN_EMPIRE error '}' {
        yyerrok;
        $$ = NULL;
    }
    ;

empire_statement_list:
    { $$ = NULL; }
    | empire_statement_list empire_statement {
        $$ = append_statement($1, $2);
    }
    ;

empire_statement:
    empire_item { $$ = $1; }
    | epoch_block { $$ = $1; }
    | outpost_block { $$ = $1; }
    | outskirts_block { $$ = $1; }
    | error ';' {
        yyerrok;
        $$ = NULL;
    }
    ;

epoch_block:
    TOKEN_IN TOKEN_TYPE expression '{' epoch_statement_list '}' {
        if ($2.value != TYPE_EPOCA) {
            syntax_defeat($2.line, "despues de 'en' va la palabra epoca, no", data_type_name($2.value));
        }
        $$ = create_epoch_block($3, $5, $1);
    }
    | TOKEN_IN error '}' {
        yyerrok;
        $$ = NULL;
    }
    ;

outpost_block:
    TOKEN_OUTPOST TOKEN_IDENTIFIER '{' epoch_statement_list '}' {
        $$ = create_block_decl(OUTPOST_BLOCK, $2.text, $4, $1);
        free($2.text);
    }
    | TOKEN_OUTPOST error '}' {
        yyerrok;
        $$ = NULL;
    }
    ;

outskirts_block:
    TOKEN_OUTSKIRTS '{' epoch_statement_list '}' {
        $$ = create_block_decl(OUTSKIRTS_BLOCK, "afueras", $3, $1);
    }
    | TOKEN_OUTSKIRTS error '}' {
        yyerrok;
        $$ = NULL;
    }
    ;

epoch_statement_list:
    { $$ = NULL; }
    | epoch_statement_list epoch_statement {
        $$ = append_statement($1, $2);
    }
    ;

epoch_statement:
    empire_item { $$ = $1; }
    | error ';' {
        yyerrok;
        $$ = NULL;
    }
    ;

empire_item:
    TOKEN_POPULATE TOKEN_IDENTIFIER expression ';' {
        $$ = create_world_item(POPULATE_STMT, $2.text, $3, $1);
        free($2.text);
    }
    | TOKEN_TREASURE TOKEN_IDENTIFIER expression ';' {
        $$ = create_world_item(TREASURE_STMT, $2.text, $3, $1);
        free($2.text);
    }
    | TOKEN_ANIMAL TOKEN_IDENTIFIER expression ';' {
        $$ = create_world_item(ANIMAL_STMT, $2.text, $3, $1);
        free($2.text);
    }
    | TOKEN_BUILD TOKEN_IDENTIFIER expression ';' {
        $$ = create_world_item(BUILD_STMT, $2.text, $3, $1);
        free($2.text);
    }
    | TOKEN_WALL TOKEN_IDENTIFIER ';' {
        $$ = create_world_item(WALL_STMT, $2.text, NULL, $1);
        free($2.text);
    }
    ;

function_declaration:
    TOKEN_FUNCTION TOKEN_IDENTIFIER '(' optional_parameters ')' ':' return_type '{' function_statement_list '}' {
        $$ = create_function_decl($7, $2.text, $4, $9, $2.line);
        free($2.text);
    }
    | TOKEN_FUNCTION error '}' {
        yyerrok;
        $$ = NULL;
    }
    ;

return_type:
    value_type { $$ = $1; }
    | TOKEN_NOTHING { $$ = TYPE_NADA; }
    ;

value_type:
    TOKEN_TYPE { $$ = $1.value; }
    | TOKEN_TYPE '[' ']' { $$ = array_type_of($1.value); }
    ;

optional_parameters:
    { $$ = NULL; }
    | parameter_list { $$ = $1; }
    ;

parameter_list:
    parameter { $$ = $1; }
    | parameter ',' parameter_list {
        $1->next = $3;
        $$ = $1;
    }
    ;

parameter:
    value_type TOKEN_IDENTIFIER {
        $$ = create_function_parameter($1, $2.text, $2.line);
        free($2.text);
    }
    ;

function_statement_list:
    { $$ = NULL; }
    | function_statement_list function_statement {
        $$ = append_statement($1, $2);
    }
    ;

function_statement:
    var_declaration ';' { $$ = $1; }
    | assignment ';' { $$ = $1; }
    | return_statement { $$ = $1; }
    | function_call ';' { $$ = $1; }
    | array_method_call ';' { $$ = $1; }
    | if_statement { $$ = $1; }
    | while_statement { $$ = $1; }
    | error ';' {
        yyerrok;
        $$ = NULL;
    }
    ;

return_statement:
    TOKEN_RETURN expression ';' { $$ = create_return_node($2, $1); }
    | TOKEN_RETURN ';' { $$ = create_return_node(NULL, $1); }
    ;

if_statement:
    TOKEN_IF '(' expression ')' block optional_else_block {
        $$ = create_if_node($3, $5, $6, $1);
    }
    | TOKEN_IF error '}' {
        yyerrok;
        $$ = NULL;
    }
    ;

while_statement:
    TOKEN_WHILE '(' expression ')' block {
        $$ = create_while_node($3, $5, $1);
    }
    | TOKEN_WHILE error '}' {
        yyerrok;
        $$ = NULL;
    }
    ;

block:
    '{' function_statement_list '}' {
        $$ = $2;
    }
    ;

optional_else_block:
    { $$ = NULL; }
    | TOKEN_ELSE block { $$ = $2; }
    ;

function_call:
    TOKEN_IDENTIFIER '(' optional_arguments ')' {
        $$ = create_function_call($1.text, $3, $1.line);
        free($1.text);
    }
    ;

array_method_call:
    TOKEN_IDENTIFIER '.' TOKEN_IDENTIFIER '(' optional_arguments ')' {
        $$ = create_array_method_call($1.text, $3.text, $5, $1.line);
        free($1.text);
        free($3.text);
    }
    ;

optional_arguments:
    { $$ = NULL; }
    | argument_list { $$ = $1; }
    ;

argument_list:
    expression { $$ = $1; }
    | expression ',' argument_list {
        $1->next = $3;
        $$ = $1;
    }
    ;

var_declaration:
    TOKEN_RECRUIT value_type identifier_list {
        for (ASTNode *decl = $3; decl != NULL; decl = decl->next) {
            decl->data.varDeclaration.dataType = $2;
        }
        $$ = $3;
    }
    | TOKEN_RECRUIT value_type TOKEN_IDENTIFIER TOKEN_ARROW expression {
        $$ = create_var_decl($2, $3.text, $5, $3.line);
        free($3.text);
    }
    | TOKEN_RECRUIT identifier_list {
        syntax_defeat($2->line, "le falta el tipo a la unidad", $2->data.varDeclaration.identifier);
        free_ast($2);
        $$ = NULL;
    }
    | TOKEN_TYPE identifier_list {
        syntax_defeat($2->line, "falta la palabra reclutar antes de", $2->data.varDeclaration.identifier);
        free_ast($2);
        $$ = NULL;
    }
    ;

identifier_list:
    TOKEN_IDENTIFIER {
        $$ = create_var_decl(TYPE_UNKNOWN, $1.text, NULL, $1.line);
        free($1.text);
    }
    | identifier_list ',' TOKEN_IDENTIFIER {
        $$ = append_statement($1, create_var_decl(TYPE_UNKNOWN, $3.text, NULL, $3.line));
        free($3.text);
    }
    ;

assignment:
    TOKEN_IDENTIFIER TOKEN_ARROW expression {
        $$ = create_assignment($1.text, $3, $1.line);
        free($1.text);
    }
    | TOKEN_IDENTIFIER '=' expression {
        syntax_defeat($1.line, "para asignar se usa <- y no =, revisa", $1.text);
        free($1.text);
        free_ast($3);
        $$ = NULL;
    }
    ;

expression:
    TOKEN_INT_LITERAL {
        $$ = create_int_node($1.value, $1.line);
    }
    | TOKEN_FLOAT_LITERAL {
        $$ = create_float_node($1.value, $1.line);
    }
    | TOKEN_STRING_LITERAL {
        $$ = create_str_node($1.text, $1.line);
        free($1.text);
    }
    | TOKEN_BOOL_LITERAL {
        $$ = create_bool_node($1.value, $1.line);
    }
    | TOKEN_IDENTIFIER {
        $$ = create_identifier_node($1.text, $1.line);
        free($1.text);
    }
    | function_call { $$ = $1; }
    | array_method_call { $$ = $1; }
    | '[' optional_arguments ']' {
        $$ = create_array_node($2, $2 ? $2->line : yylineno);
    }
    | TOKEN_IDENTIFIER '[' expression ']' {
        $$ = create_array_index($1.text, $3, $1.line);
        free($1.text);
    }
    | '(' expression ')' { $$ = $2; }
    | expression '+' expression { $$ = create_binary_node(OP_ADD, $1, $3, $1->line); }
    | expression '-' expression { $$ = create_binary_node(OP_SUB, $1, $3, $1->line); }
    | expression '*' expression { $$ = create_binary_node(OP_MUL, $1, $3, $1->line); }
    | expression '/' expression { $$ = create_binary_node(OP_DIV, $1, $3, $1->line); }
    | expression TOKEN_EQ expression { $$ = create_binary_node(OP_EQ, $1, $3, $1->line); }
    | expression TOKEN_NE expression { $$ = create_binary_node(OP_NE, $1, $3, $1->line); }
    | expression '>' expression { $$ = create_binary_node(OP_GT, $1, $3, $1->line); }
    | expression '<' expression { $$ = create_binary_node(OP_LT, $1, $3, $1->line); }
    | expression TOKEN_GE expression { $$ = create_binary_node(OP_GE, $1, $3, $1->line); }
    | expression TOKEN_LE expression { $$ = create_binary_node(OP_LE, $1, $3, $1->line); }
    ;

%%

static const char *block_name(int block, int form) {
    static const char *names[8][3] = {
        {"la estrategia", "una estrategia", "de la estrategia"},
        {"el mundo", "un mundo", "del mundo"},
        {"el imperio", "un imperio", "del imperio"},
        {"el si", "un si", "del si"},
        {"el mientras", "un mientras", "del mientras"},
        {"el bloque de epoca", "un bloque de epoca", "del bloque de epoca"},
        {"el barrio", "un barrio", "del barrio"},
        {"las afueras", "unas afueras", "de las afueras"},
    };
    int row = block == TOKEN_WORLD ? 1 : block == TOKEN_EMPIRE ? 2 : block == TOKEN_IF ? 3 :
              block == TOKEN_WHILE ? 4 : block == TOKEN_IN ? 5 : block == TOKEN_OUTPOST ? 6 :
              block == TOKEN_OUTSKIRTS ? 7 : 0;
    return names[row][form];
}

void yyerror(const char *s) {
    (void)s;
    syntax_errors++;
    if (yytext == NULL || yytext[0] == '\0') {
        fprintf(stderr, "DERROTA en la linea %d: el programa se acabo sin la palabra victoria\n",
                yylineno);
    } else if (strcmp(yytext, "victoria") == 0 && open_braces > 0) {
        fprintf(stderr, "DERROTA en la linea %d: falta cerrar %s con }\n", yylineno,
                block_name(current_block, 0));
    } else if ((yychar == TOKEN_FUNCTION || yychar == TOKEN_WORLD || yychar == TOKEN_EMPIRE) &&
               open_braces > 0) {
        fprintf(stderr, "DERROTA en la linea %d: no se puede crear %s dentro %s\n", yylineno,
                block_name(yychar, 1), block_name(current_block, 2));
    } else if ((yychar == TOKEN_SIZE || yychar == TOKEN_TERRAIN || yychar == TOKEN_WATER ||
                yychar == TOKEN_CLIMATE || yychar == TOKEN_RELIEF || yychar == TOKEN_FORESTS) &&
               (open_braces == 0 || current_block != TOKEN_WORLD)) {
        fprintf(stderr, "DERROTA en la linea %d: %s solo se usa dentro del mundo\n", yylineno,
                yytext);
    } else if ((yychar == TOKEN_OUTPOST || yychar == TOKEN_OUTSKIRTS) &&
               (open_braces == 0 || current_block != TOKEN_EMPIRE)) {
        fprintf(stderr, "DERROTA en la linea %d: %s solo se usa dentro de un imperio\n", yylineno,
                yytext);
    } else if (yychar == TOKEN_IN && (open_braces == 0 || current_block != TOKEN_EMPIRE)) {
        fprintf(stderr, "DERROTA en la linea %d: en epoca solo se usa dentro de un imperio\n",
                yylineno);
    } else if ((yychar == TOKEN_POPULATE || yychar == TOKEN_TREASURE || yychar == TOKEN_ANIMAL ||
                yychar == TOKEN_BUILD || yychar == TOKEN_WALL) &&
               (open_braces == 0 ||
                (current_block != TOKEN_EMPIRE && current_block != TOKEN_IN &&
                 current_block != TOKEN_OUTPOST && current_block != TOKEN_OUTSKIRTS))) {
        fprintf(stderr, "DERROTA en la linea %d: %s solo se usa dentro de un imperio\n", yylineno,
                yytext);
    } else if (yychar == TOKEN_RETURN && (open_braces == 0 || current_block != TOKEN_FUNCTION)) {
        fprintf(stderr, "DERROTA en la linea %d: tributo solo se usa dentro de una estrategia\n",
                yylineno);
    } else if (yychar == TOKEN_ELSE && previous_token != '}') {
        fprintf(stderr, "DERROTA en la linea %d: sino va justo despues de cerrar el si con }\n",
                yylineno);
    } else if (previous_token == TOKEN_IF && yychar != '(') {
        fprintf(stderr, "DERROTA en la linea %d: la condicion del si va entre parentesis ( )\n",
                yylineno);
    } else if (previous_token == TOKEN_WHILE && yychar != '(') {
        fprintf(stderr, "DERROTA en la linea %d: la condicion del mientras va entre parentesis ( )\n",
                yylineno);
    } else if ((yychar == TOKEN_TYPE || yychar == TOKEN_NOTHING) && previous_token == ')') {
        fprintf(stderr, "DERROTA en la linea %d: falta ':' antes del tipo de la estrategia\n",
                yylineno);
    } else if (yychar == ';' && parens_before_semicolon > 0) {
        fprintf(stderr, "DERROTA en la linea %d: falta cerrar el parentesis )\n", yylineno);
    } else if (previous_token_line == 0) {
        fprintf(stderr, "DERROTA en la linea %d: el programa tiene que empezar con fundar_ciudad\n",
                yylineno);
    } else if (previous_token_line < yylineno) {
        fprintf(stderr, "DERROTA en la linea %d: falta un ; al final de la linea\n",
                previous_token_line);
    } else if (strcmp(yytext, "victoria") == 0 || strcmp(yytext, "fundar_ciudad") == 0 ||
               strcmp(yytext, "reclutar") == 0 || strcmp(yytext, "paz") == 0 ||
               strcmp(yytext, "guerra") == 0 || strcmp(yytext, "estrategia") == 0 ||
               strcmp(yytext, "tributo") == 0 || strcmp(yytext, "nada") == 0 ||
               yychar == TOKEN_WORLD || yychar == TOKEN_EMPIRE || yychar == TOKEN_SIZE ||
               yychar == TOKEN_TERRAIN || yychar == TOKEN_WATER || yychar == TOKEN_POPULATE ||
               yychar == TOKEN_TREASURE || yychar == TOKEN_IF || yychar == TOKEN_ELSE ||
               yychar == TOKEN_WHILE || yychar == TOKEN_IN || yychar == TOKEN_CLIMATE ||
               yychar == TOKEN_ANIMAL || yychar == TOKEN_BUILD || yychar == TOKEN_RELIEF ||
               yychar == TOKEN_FORESTS || yychar == TOKEN_WALL || yychar == TOKEN_OUTPOST ||
               yychar == TOKEN_OUTSKIRTS) {
        fprintf(stderr, "DERROTA en la linea %d: '%s' es palabra reservada y no se puede usar ahi\n",
                yylineno, yytext);
    } else {
        fprintf(stderr, "DERROTA en la linea %d: error de sintaxis cerca de '%s'\n", yylineno, yytext);
    }
}
