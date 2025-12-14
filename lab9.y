/*
  Lab 9
  Author: Sofia Escalona
  Date: November 12, 2025
  Purpose: 
Create MIPS code for ALGOL structures with jumps, labels and MIPS directives
Incrementally create MIPS code for the ALGOL language
learn about activation records, how to update registers to simulate recursion by managing stack pointers
 and using the return value from a function call via a register.

Changes made: 
-  Updated main to use argv and argc to have the ff actions: -d: set mydebug flag to 1 with 0 being the default 
- -o: next argument will be the file name for .asm output file

*/



%{

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "emit.h"
#include <ctype.h>
#include "ast.h"
#include "symtable.h"

extern int yylex();
extern int mydebug;
extern int lineno;

extern char *CreateTemp(void);
extern ASTnode *program;

// scope/stack trackers
int LEVEL    = 0;   // 0 = globals, 1 = function body, 2+ = nested blocks
int OFFSET   = 0;   // running per-function offset
int GOFFSET  = 0;   // running global offset
int MAXOFFSET= 0;   // max OFFSET reached inside current function

void yyerror (const char *s) { printf("%s on line number %d\n", s, lineno); }

%}

%start Program

%union {
    int    value;
    char  *string;
    void  *node;   /* ASTnode* */
}

/* tokens */
%token <value>  T_NUM
%token <string> T_ID T_STRING
%token T_INT T_VOID T_BOOLEAN T_WRITE T_READ T_GE T_LE T_EQ T_NE T_GT T_LT T_RETURN
%token T_BEGIN T_END T_AND T_OR T_TRUE T_FALSE T_NOT T_IF T_THEN T_ELSE T_ENDIF T_WHILE T_DO

/* precedence */
%left T_OR
%left T_AND
%nonassoc T_LT T_LE T_GT T_GE T_EQ T_NE
%left '+' '-'
%left '*' '/'
%right T_NOT

/* Nonterminal value types */
%type <node> Program Declaration_List Declaration
%type <node> Var_Declaration Var_List
%type <value> Type_Specifier
%type <node> Fun_Declaration Params Param_List Param
%type <node> Compound_Stmt Local_Declarations Statement_List Statement
%type <node> Expression_Stmt Selection_Stmt Iteration_Stmt Return_Stmt Read_Stmt Write_Stmt Assignment_Stmt
%type <node> Expr Variable Simple_Expression Additive_Expression Term Factor
%type <value> Relop Add_Op Multop
%type <node> Call Args Arg_List

%%

Program
    : Declaration_List
    {
        // wrap all top-level decls in a PROGRAM node
        ASTnode *root = AST(A_PROGRAM);
        root->s1 = (ASTnode*)$1;
        program = root;
        Display();  // show final global table
    }
    ;

Declaration_List
    : Declaration                  { $$ = $1; }  // first decl
    | Declaration_List Declaration { $$ = (void*)MakeConnector((ASTnode*)$1, (ASTnode*)$2); } // chain decls
    ;

Declaration
    : Var_Declaration { $$ = $1; }   // var decl
    | Fun_Declaration { $$ = $1; }   // function decl
    ;

Var_Declaration
    : Type_Specifier Var_List ';'
    {
        // stamp the parsed type onto each var node in the list
        StampType((ASTnode*)$2, (enum DataTypes)$1);
        $$ = $2;
    }
    ;

Var_List
    : T_ID
      {
        // define scalar in current scope (global or local)
        if ( Search($1, LEVEL, 0) == NULL )
        {
            $$ = AST(A_VARDEC);
            ((ASTnode*)$$)->name  = $1;
            ((ASTnode*)$$)->value = 0;

            if (LEVEL == 0) {
                Insert($1, A_INTTYPE, SYM_SCALAR, 0, 1, GOFFSET);
                GOFFSET += 1;
            } else {
                OFFSET += 1; // locals/temps pre-increment
                Insert($1, A_INTTYPE, SYM_SCALAR, LEVEL, 1, OFFSET);
                if (OFFSET > MAXOFFSET) MAXOFFSET = OFFSET;
            }
        }
        else { yyerror($1); yyerror("already defined"); exit(1); }
      }
    | T_ID '[' T_NUM ']'
      {
        // define array in scope; locals reserve N slots, globals bump GOFFSET
        if ( Search($1, LEVEL, 0) == NULL )
        {
            $$ = AST(A_VARDEC);
            ((ASTnode*)$$)->name  = $1;
            ((ASTnode*)$$)->value = $3;

            if (LEVEL == 0) {
                Insert($1, A_INTTYPE, SYM_ARRAY, 0, $3, GOFFSET); // base at GOFFSET
                GOFFSET += $3;
            } else {
                for (int i=0;i<$3;i++) OFFSET += 1;               // reserve space
                Insert($1, A_INTTYPE, SYM_ARRAY, LEVEL, $3, OFFSET-($3-1)); // base is first slot
                if (OFFSET > MAXOFFSET) MAXOFFSET = OFFSET;
            }
        }
        else { yyerror($1); yyerror("already defined"); exit(1); }
      }
    | Var_List ',' T_ID
      {
        // more scalars in same decl
        if ( Search($3, LEVEL, 0) == NULL )
        {
            ASTnode *n = AST(A_VARDEC);
            n->name  = $3;
            n->value = 0;

            if (LEVEL == 0) {
                Insert($3, A_INTTYPE, SYM_SCALAR, 0, 1, GOFFSET);
                GOFFSET += 1;
            } else {
                OFFSET += 1;
                Insert($3, A_INTTYPE, SYM_SCALAR, LEVEL, 1, OFFSET);
                if (OFFSET > MAXOFFSET) MAXOFFSET = OFFSET;
            }

            $$ = (void*)MakeConnector((ASTnode*)$1, n); // link into list
        }
        else { yyerror($3); yyerror("already defined"); exit(1); }
      }
    | Var_List ',' T_ID '[' T_NUM ']'
      {
        // more arrays in same decl
        if ( Search($3, LEVEL, 0) == NULL )
        {
            ASTnode *n = AST(A_VARDEC);
            n->name  = $3;
            n->value = $5;

            if (LEVEL == 0) {
                Insert($3, A_INTTYPE, SYM_ARRAY, 0, $5, GOFFSET);
                GOFFSET += $5;
            } else {
                for (int i=0;i<$5;i++) OFFSET += 1;
                Insert($3, A_INTTYPE, SYM_ARRAY, LEVEL, $5, OFFSET-($5-1));
                if (OFFSET > MAXOFFSET) MAXOFFSET = OFFSET;
            }

            $$ = (void*)MakeConnector((ASTnode*)$1, n); // link into list
        }
        else { yyerror($3); yyerror("already defined"); exit(1); }
      }
    ;

Type_Specifier
    : T_INT     { $$ = A_INTTYPE; }    // int
    | T_VOID    { $$ = A_VOIDTYPE; }   // void
    | T_BOOLEAN { $$ = A_BOOLTYPE; }   // boolean
    ;

Fun_Declaration
    : Type_Specifier T_ID
      {
        // add function at globals, then enter its scope
        if ( Search($2, 0, 0) == NULL )
        {
            Insert($2, (enum DataTypes)$1, SYM_FUNCTION, 0, 0, 0);
            LEVEL     = 1;   // params+locals live at level 1
            OFFSET    = 1;   // first param becomes 2
            MAXOFFSET = OFFSET;
        }
        else { yyerror($2); yyerror("already defined"); exit(1); }
      }
      '(' Params ')' 
      T_BEGIN 
      {
          // body starts next; inner blocks will push/pop LEVEL
      }
      Local_Declarations Statement_List 
      T_END
    {
        // build function AST node (params + body)
        ASTnode *params = (ASTnode*)$5;
        ASTnode *body   = AST(A_BLOCK);
        body->s1 = (ASTnode*)$9;   // locals
        body->s2 = (ASTnode*)$10;  // statements

        ASTnode *f = AST(A_FUNCTIONDEC);
        f->datatype = (enum DataTypes)$1;
        f->name     = $2;
        f->s1       = params;
        f->s2       = body;
        $$ = (void*)f;

         // record final frame size on the function symbol
        {
            struct SymbTab *fe = Search($2, 0, 0);
            if (fe) { fe->mysize = MAXOFFSET; fe->offset = MAXOFFSET; }
        }

        // leave function scope, but DO NOT delete symbols (we need them for EMIT)
        Display();
        LEVEL  = LEVEL - 1;      // back to globals (0)

        // restore global OFFSET so more globals can be added after
        OFFSET = GOFFSET;

    }
    ;

Params
    : T_VOID      { $$ = NULL; }  // no params
    | Param_List  { $$ = $1; }    // one or more params
    ;

Param_List
    : Param                         { $$ = $1; }   // first param
    | Param_List ',' Param          { $$ = (void*)MakeConnector((ASTnode*)$1,(ASTnode*)$3); } // chain
    ;

Param
    : Type_Specifier T_ID
      {
        // scalar parameter (one slot)
        ASTnode *p=AST(A_PARAM);
        p->datatype=(enum DataTypes)$1; p->name=$2; $$=p;

        if ( Search($2, LEVEL, 0) == NULL )
        {
            OFFSET += 1;  // param slot
            Insert($2, (enum DataTypes)$1, SYM_SCALAR, LEVEL, 1, OFFSET);
            if (OFFSET > MAXOFFSET) MAXOFFSET = OFFSET;
        }
        else { yyerror($2); yyerror("already defined"); exit(1); }
      }
    | Type_Specifier T_ID '[' ']'
      {
        // array parameter (address in one slot)
        ASTnode *p=AST(A_PARAM);
        p->datatype=(enum DataTypes)$1; p->name=$2; p->value=1; $$=p;

        if ( Search($2, LEVEL, 0) == NULL )
        {
            OFFSET += 1;
            Insert($2, (enum DataTypes)$1, SYM_ARRAY, LEVEL, 1, OFFSET);
            if (OFFSET > MAXOFFSET) MAXOFFSET = OFFSET;
        }
        else { yyerror($2); yyerror("already defined"); exit(1); }
      }
    ;

Compound_Stmt
    : T_BEGIN 
      {
        LEVEL = LEVEL + 1;   // enter inner scope
      }
      Local_Declarations Statement_List 
      T_END
    {
        // build a block node with locals + statements
         ASTnode *b = AST(A_BLOCK);
        b->s1 = (ASTnode*)$3;
        b->s2 = (ASTnode*)$4;
        $$ = b;

        // leave scope, but DO NOT delete symbols (we still need offsets for EMIT)
        Display();
        LEVEL  = LEVEL - 1;
    }
    ;

Local_Declarations
    : Var_Declaration Local_Declarations { $$ = (void*)MakeConnector((ASTnode*)$1, (ASTnode*)$2); } // chain locals
    | /* empty */                        { $$ = NULL; }                                             // no locals
    ;

Statement_List
    : Statement Statement_List { $$ = (void*)MakeConnector((ASTnode*)$1, (ASTnode*)$2); } // chain statements
    | /* empty */              { $$ = NULL; }                                             // no statements
    ;

Statement
    : Expression_Stmt   { $$ = $1; }  // expr;
    | Compound_Stmt     { $$ = $1; }  // nested block
    | Selection_Stmt    { $$ = $1; }  // if
    | Iteration_Stmt    { $$ = $1; }  // while
    | Assignment_Stmt   { $$ = $1; }  // x = ...
    | Return_Stmt       { $$ = $1; }  // return ...
    | Write_Stmt        { $$ = $1; }  // write
    | Read_Stmt         { $$ = $1; }  // read
    ;

Expression_Stmt
    : Expr ';'  { ASTnode *e=AST(A_EXPRSTMT); e->s1=(ASTnode*)$1; $$=e; }  // wrap expression as a stmt
    | ';'       { $$ = NULL; }                                             // empty statement
    ;

Selection_Stmt
    : T_IF Expr T_THEN Statement T_ENDIF
    {
        // if (cond) then {stmt}
        ASTnode *pair=AST(A_BLOCK);
        pair->s1=(ASTnode*)$4; pair->s2=NULL;
        ASTnode *n=AST(A_IF);
        n->s1=(ASTnode*)$2; n->s2=pair; $$=n;
    }
    | T_IF Expr T_THEN Statement T_ELSE Statement T_ENDIF
    {
        // if (cond) then {stmt} else {stmt}
        ASTnode *pair=AST(A_BLOCK);
        pair->s1=(ASTnode*)$4; pair->s2=(ASTnode*)$6;
        ASTnode *n=AST(A_IF);
        n->s1=(ASTnode*)$2; n->s2=pair; $$=n;
    }
    ;

Iteration_Stmt
    : T_WHILE Expr T_DO Statement
    {
        // while (cond) do stmt
        ASTnode *w=AST(A_WHILE);
        w->s1=(ASTnode*)$2; w->s2=(ASTnode*)$4; $$=w;
    }
    ;

Return_Stmt
    : T_RETURN ';'      { $$ = NULL; }                                                    // bare return
    | T_RETURN Expr ';' { ASTnode *e=AST(A_EXPRSTMT); e->s1=(ASTnode*)$2; $$=e; }         // return value
    ;

Read_Stmt
    : T_READ Variable ';' { ASTnode *r=AST(A_READ); r->s1=(ASTnode*)$2; $$=r; }           // read x;
    ;

Write_Stmt
    : T_WRITE Expr ';'     { ASTnode *w=AST(A_WRITE); w->s1=(ASTnode*)$2; $$=w; }         // write expr;
    | T_WRITE T_STRING ';' { ASTnode *w=AST(A_WRITE); w->name=$2; $$=w; }                 // write "str";
    ;

Assignment_Stmt
    : Variable '=' Simple_Expression ';'
      { ASTnode *a=AST(A_ASSIGN); a->s1=(ASTnode*)$1; a->s2=(ASTnode*)$3; $$=a; }         // x = expr;
    ;

Expr
    : Simple_Expression { $$ = $1; }  // pass through
    ;

Variable
    : T_ID
      {
        struct SymbTab *s = Search($1, LEVEL, 1);
        if ( s == NULL ) { yyerror($1); yyerror("not declared"); }
        else {
            if ( s->SubType == SYM_ARRAY )    { yyerror($1); yyerror("array used without index"); }
            if ( s->SubType == SYM_FUNCTION ) { yyerror($1); yyerror("function used as variable"); }
        }
        ASTnode *v = AST(A_VAR);
        v->name = $1;
        $$ = v;
      }
    | T_ID '[' Expr ']'
      {
        struct SymbTab *s = Search($1, LEVEL, 1);
        if ( s == NULL ) { yyerror($1); yyerror("not declared"); }
        else if ( s->SubType != SYM_ARRAY ) { yyerror($1); yyerror("indexing non-array"); }

        ASTnode *v = AST(A_VAR);
        v->name = $1;
        v->s1   = (ASTnode*)$3;
        $$ = v;

        // temp for index math (you already had this)
        {
            char *t = CreateTemp();
            OFFSET += 1;
            Insert(t, A_INTTYPE, SYM_SCALAR, LEVEL, 1, OFFSET);
            if (OFFSET > MAXOFFSET) MAXOFFSET = OFFSET;
        }
      }
    ;


Simple_Expression
    : Additive_Expression                                { $$ = $1; }   // just arithmetic/term
    | Additive_Expression Relop Additive_Expression
      {
        // relational expression (needs a temp for result)
        ASTnode *e=AST(A_EXPR);
        e->operator=(enum OPERATORS)$2; e->s1=(ASTnode*)$1; e->s2=(ASTnode*)$3; $$=e;
        e->name = CreateTemp();
        OFFSET += 1;
        Insert(e->name, A_INTTYPE, SYM_SCALAR, LEVEL, 1, OFFSET);
        if (OFFSET > MAXOFFSET) MAXOFFSET = OFFSET;
      }
    ;

Relop
    : T_LE { $$ = A_LE; }
    | T_LT { $$ = A_LT; }
    | T_GT { $$ = A_GT; }
    | T_GE { $$ = A_GE; }
    | T_EQ { $$ = A_EQ; }
    | T_NE { $$ = A_NE; }
    ;

Additive_Expression
    : Additive_Expression Add_Op Term
      {
        // + or - (result goes to a temp)
        ASTnode *e=AST(A_EXPR);
        e->operator=(enum OPERATORS)$2; e->s1=(ASTnode*)$1; e->s2=(ASTnode*)$3; $$=e;
        e->name = CreateTemp();
        OFFSET += 1;
        Insert(e->name, A_INTTYPE, SYM_SCALAR, LEVEL, 1, OFFSET);
        if (OFFSET > MAXOFFSET) MAXOFFSET = OFFSET;
      }
    | Term
      { $$ = $1; }  // just pass the term
    ;

Add_Op
    : '+' { $$ = A_PLUS; }
    | '-' { $$ = A_MINUS; }
    ;

Term
    : Term Multop Factor
      {
        // *, /, &&, || (result also needs a temp)
        ASTnode *e=AST(A_EXPR);
        e->operator=(enum OPERATORS)$2; e->s1=(ASTnode*)$1; e->s2=(ASTnode*)$3; $$=e;
        e->name = CreateTemp();
        OFFSET += 1;
        Insert(e->name, A_INTTYPE, SYM_SCALAR, LEVEL, 1, OFFSET);
        if (OFFSET > MAXOFFSET) MAXOFFSET = OFFSET;
      }
    | Factor
      { $$ = $1; } // leaf
    ;

Multop
    : '*'   { $$ = A_TIMES; }
    | '/'   { $$ = A_DIVIDE; }
    | T_AND { $$ = A_AND; }
    | T_OR  { $$ = A_OR; }
    ;

Factor
    : '(' Expr ')'     { $$ = $2; }                                       // (expr)
    | T_NUM            { ASTnode *n=AST(A_NUM); n->value=$1; $$=n; }       // literal
    | Variable         { $$ = $1; }                                        // var or array ref
    | Call             { $$ = $1; }                                        // function call
    | T_TRUE           { $$ = (void*)AST(A_TRUE); }                        // boolean true
    | T_FALSE          { $$ = (void*)AST(A_FALSE); }                       // boolean false
    | T_NOT Factor
      {
        // logical NOT (put result in a temp)
        ASTnode *e=AST(A_EXPR); e->operator=A_NOT; e->s1=(ASTnode*)$2; e->s2=NULL; $$=e;
        e->name = CreateTemp();
        OFFSET += 1;
        Insert(e->name, A_INTTYPE, SYM_SCALAR, LEVEL, 1, OFFSET);
        if (OFFSET > MAXOFFSET) MAXOFFSET = OFFSET;
      }
    ;

Call
    : T_ID '(' Args ')'
      { 
        // must be a declared function
        struct SymbTab *s = Search($1, LEVEL, 1);
        if ( s == NULL ) { yyerror($1); yyerror("function not declared"); }
        else if ( s->SubType != SYM_FUNCTION ) { yyerror($1); yyerror("not a function"); }
        ASTnode *c=AST(A_CALL); c->name=$1; c->s1=(ASTnode*)$3; $$=c; 
      }
    ;

Args
    : Arg_List    { $$ = $1; }     // at least one arg
    | /* empty */ { $$ = NULL; }   // no args
    ;

Arg_List
    : Expr              { ASTnode *a=AST(A_ARG); a->s1=(ASTnode*)$1; $$=a; }  // first arg
    | Arg_List ',' Expr { ASTnode *a=AST(A_ARG); a->s1=(ASTnode*)$3; $$=(void*)MakeConnector((ASTnode*)$1,a); } // more args
    ;

%%

int main(int argc, char * argv[])
 
{
   FILE *fp=NULL;
   char s[100];

   for( int i=1; i< argc; i++)
   {
      if(strcmp("-d", argv[i])==0)  mydebug =1;
      if(strcmp("-o", argv[i])==0)
      {
        //assume that argv[i+1] is on the line we are not going to check 
        strcpy(s,argv[i+1]);
        strcat(s,".asm");

        if(mydebug) printf("opening file %s\n",s);

        fp=fopen(s,"w");
        if(fp==NULL){
          printf("Unable to open %s\n",s);
          exit(1);
        } //of if open
      }//strcmp -o

   } //of for loop

   if(fp==NULL){
    printf("No filename provided. Must use -o option\n",s);
    exit(1);
   }//of if not -o option

    if (yyparse()==0){
        printf("the input is syntactically correct\n");
        ASTprint(0, program);

      EMIT(program, fp);

    }
    return 0;
}
