/* Abstract syntax tree code
Header file
Shaun Cooper January 2022
Sofia Escalona
November 12, 2025
Lab 9 
  Purpose: 
Create MIPS code for ALGOL structures with jumps, labels and MIPS directives
Incrementally create MIPS code for the ALGOL language
learn about activation records, how to update registers to simulate recursion by managing stack pointers
 and using the return value from a function call via a register.
 
Changes made:
 - added A_RETURN
 - added simple handling for A_RETURN inside ASTprint
*/

#ifndef AST_H
#define AST_H

#include <stdio.h>
#include <stdlib.h>

/* global debug + program root (defined in ast.c) */
extern int mydebug;
struct ASTnodetype;
typedef struct ASTnodetype ASTnode;
extern ASTnode *program;

/* Node kinds (A_ prefix) */
enum ASTtype {
    A_PROGRAM,
    A_VARDEC,
    A_FUNCTIONDEC,
    A_IDENT,
    A_NUMBER,
    A_EXPR,
    A_IFSTMT,  /* legacy placeholder */

    /* concrete kinds used in output */
    A_PARAM,
    A_BLOCK,
    A_ASSIGN,
    A_IF,
    A_WHILE,
    A_READ,
    A_WRITE,
    A_EXPRSTMT,
    A_VAR,
    A_NUM,
    A_TRUE,
    A_FALSE,
    A_CALL,
    A_ARG,
    A_RETURN,

    /* list node: s1 = left part, s2 = right */
    A_CONNECTOR
};

enum DataTypes { A_INTTYPE, A_VOIDTYPE, A_BOOLTYPE };

enum OPERATORS {
    A_PLUS, A_MINUS, A_TIMES, A_DIVIDE,
    A_AND, A_OR, A_NOT,
    A_LT, A_LE, A_GT, A_GE, A_EQ, A_NE
};

/* AST node (only s1, s2) */
struct ASTnodetype {
    enum ASTtype    nodetype;
    enum OPERATORS  operator;
    enum DataTypes  datatype;
    char           *name;
    char          *label; 
    int             value;
    ASTnode        *s1;
    ASTnode        *s2;
};

/* constructors / utils */
ASTnode *ASTCreateNode(enum ASTtype mytype);
void     PT(int howmany);
void     ASTprint(int level, ASTnode *p);
char    *DataTypeToString(enum DataTypes t);

/* helpers used by parser actions */
void     StampType(ASTnode *listOrItem, enum DataTypes t); /* set datatype across var-decl list */
ASTnode *MakeConnector(ASTnode *left, ASTnode *right);     /* build list with A_CONNECTOR */
#define AST(k) ASTCreateNode(k)


#endif /* AST_H */
