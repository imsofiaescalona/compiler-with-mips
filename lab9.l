/*    
 Shaun Cooper
 January 2015
 Sofia Escalona
Lab9
November 12, 2025
      
  Purpose: 
Create MIPS code for ALGOL structures with jumps, labels and MIPS directives
Incrementally create MIPS code for the ALGOL language
learn about activation records, how to update registers to simulate recursion by managing stack pointers
 and using the return value from a function call via a register.

 Changes made:

*/

%{
int lineno = 1;
extern int mydebug;
#include "y.tab.h"
#include <string.h>
#include <stdlib.h>
%}

%%

int      { return(T_INT); }
void     { return(T_VOID); }
boolean  { return(T_BOOLEAN); }
return   { return(T_RETURN); }
read     { return(T_READ); }
write    { return(T_WRITE); }
begin    { return(T_BEGIN); }
end      { return(T_END); }
and      { return(T_AND); }
or       { return(T_OR); }
true     { return(T_TRUE); }
false    { return(T_FALSE); }
not      { return(T_NOT); }
if       { return(T_IF); }
then     { return(T_THEN); }
else     { return(T_ELSE); }
endif    { return(T_ENDIF); }
while    { return(T_WHILE); }
do       { return(T_DO); }

"<="     { return(T_LE); }
">="     { return(T_GE); }
"=="     { return(T_EQ); }
"!="     { return(T_NE); }
"<"      { return(T_LT); }
">"      { return(T_GT); }

\"[^"\n]*\"      { yylval.string = strdup(yytext); return(T_STRING); }

[a-zA-Z][a-zA-Z0-9_]* {
    if (mydebug) fprintf(stderr,"Letter found\n");
    yylval.string = strdup(yytext); return(T_ID);
}
[0-9][0-9]* {
    if (mydebug) fprintf(stderr,"Digit found\n");
    yylval.value = atoi(yytext); return(T_NUM);
}

[ \t\r]+        { if (mydebug) fprintf(stderr,"Whitespace found\n"); }
\n              { if (mydebug) fprintf(stderr,"carriage return %c\n",*yytext); lineno++; }

[=\-+*/%&|();,[\]] { if (mydebug) fprintf(stderr,"return a token %c\n",*yytext); return (*yytext); }

"//"[^\n]*      { /* ignore */ }

%%

int yywrap(void) { return 1; }
