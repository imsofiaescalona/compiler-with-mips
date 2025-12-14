/* EMIT.H
 * Sofia Escalona
 * Lab 9
 * November 12, 2025 
 * 
 * Interface file for MIPS-generating subroutines
 Purpose: 
Create MIPS code for ALGOL structures with jumps, labels and MIPS directives
Incrementally create MIPS code for the ALGOL language
learn about activation records, how to update registers to simulate recursion by managing stack pointers
 and using the return value from a function call via a register.

 Changes made: 
 - added CreateLabel and emit helpers
 - added EMIT_STRINGS and EMIT_GLOBALS helpers
    - added emit_ast, emit_function_dec, and emit_write helpers
    - added emit_read, emit_expr, and emit_var helpers
    - added forward declarations for helpers
    - added WSIZE and LOG_WSIZE defines
    - added top-level EMIT() declaration
    
 */

#ifndef EMIT_H
#define EMIT_H

#include <stdio.h>
#include "ast.h"

#define WSIZE     4
#define LOG_WSIZE 2

/* top-level entry */
void EMIT(ASTnode *p, FILE *fp);

/* helpers used in emit.c */
char *CreateLabel(void);
void emit(FILE *fp, char *label, char *command, char *comment);

void EMIT_STRINGS(ASTnode *p, FILE *fp);
void EMIT_GLOBALS(ASTnode *p, FILE *fp);

void emit_ast(ASTnode *p, FILE *fp);
void emit_function(ASTnode *p, FILE *fp);
void emit_write(ASTnode *p, FILE *fp);


#endif
