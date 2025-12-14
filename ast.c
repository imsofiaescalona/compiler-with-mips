/* Abstract syntax tree code
This code is used to define an AST node,
routine for printing out the AST
defining an enumerated nodetype so we can figure out what we need to
do with this. 
Shaun Cooper February 2023
Sofia Escalona
Lab 9
November 12, 2025

Purpose: 
Create MIPS code for ALGOL structures with jumps, labels and MIPS directives.
Incrementally create MIPS code for the ALGOL language.
Learn about activation records, stack updates, and returning values through registers.

Changes made:
 - Added A_RETURN
 - Added simple handling for A_RETURN inside ASTprint
 - Removed crash on unknown node types (just prints instead)
 - Added label field support for emit phase
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"
#include "symtable.h"

/* globals */
int mydebug = 0;
ASTnode *program = NULL;

/* create a fresh AST node */
ASTnode *ASTCreateNode(enum ASTtype mytype)
{
    if (mydebug)
        fprintf(stderr, "Creating AST Node\n");

    ASTnode *p = malloc(sizeof(ASTnode));
    if (!p) {
        fprintf(stderr, "Out of memory\n");
        exit(1);
    }

    p->nodetype = mytype;
    p->operator = 0;
    p->datatype = A_INTTYPE;   // default type
    p->name = NULL;
    p->value = 0;
    p->label = NULL;
    p->s1 = NULL;
    p->s2 = NULL;

    return p;
}

/* indentation helper */
void PT(int howmany)
{
    for (int i = 0; i < howmany; i++)
        printf("  ");
}

/* connector list builder */
ASTnode *MakeConnector(ASTnode *left, ASTnode *right)
{
    if (!left) return right;
    if (!right) return left;

    ASTnode *c = ASTCreateNode(A_CONNECTOR);
    c->s1 = left;
    c->s2 = right;
    return c;
}

/* convert type enum → text */
char *DataTypeToString(enum DataTypes type)
{
    switch (type) {
        case A_INTTYPE:  return "int";
        case A_VOIDTYPE: return "void";
        case A_BOOLTYPE: return "boolean";
    }
    return "unknown";
}

/* operator text helper */
static const char *OpToString(enum OPERATORS op)
{
    switch (op) {
        case A_PLUS: return "+";
        case A_MINUS: return "-";
        case A_TIMES: return "*";
        case A_DIVIDE: return "/";
        case A_AND: return "AND";
        case A_OR: return "OR";
        case A_NOT: return "NOT";
        case A_LT: return "<";
        case A_LE: return "<=";
        case A_GT: return ">";
        case A_GE: return ">=";
        case A_EQ: return "==";
        case A_NE: return "!=";
    }
    return "?";
}

/* forward declarations */
static void ASTprintFlatten(int level, ASTnode *n);
static void printExpr(int level, ASTnode *p);

/* main AST pretty-printer */
void ASTprint(int level, ASTnode *p)
{
    if (!p) return;

    switch (p->nodetype)
    {
        case A_PROGRAM:
            ASTprintFlatten(level, p->s1);
            break;

        case A_VARDEC: {
            struct SymbTab *e = (p->name ? Search(p->name, 100, 1) : NULL);
            int off = e ? e->offset : 0;
            int lev = e ? e->level  : 0;

            printf("Variable %s  %s", DataTypeToString(p->datatype), p->name);
            if (p->value > 0) printf("[%d]", p->value);
            printf(" with offset %d and level %d\n", off, lev);
            break;
        }

        case A_PARAM: {
            struct SymbTab *e = Search(p->name, 100, 1);
            int off = e ? e->offset : 0;
            int lev = e ? e->level  : 0;

            PT(level);
            printf("parameter %s  %s offset %d level %d", 
                   DataTypeToString(p->datatype), p->name, off, lev);
            if (p->value == 1) printf(" []");
            printf("\n");
            break;
        }

        case A_FUNCTIONDEC:
            printf("Function %s  %s", DataTypeToString(p->datatype), p->name);
            if (!p->s1) {
                printf("(VOID)\n");
            } else {
                printf("\n (\n");
                ASTprintFlatten(level+1, p->s1);
                printf(" )\n");
            }
            ASTprint(level, p->s2);
            break;

        case A_BLOCK:
            PT(level); printf(" BEGIN\n");
            ASTprintFlatten(level+1, p->s1);
            ASTprintFlatten(level+1, p->s2);
            PT(level); printf(" END\n");
            break;

        case A_ASSIGN:
            PT(level);   printf("ASSIGNMENT\n");
            PT(level+1); printf("LEFT HAND SIDE\n");
            ASTprint(level+2, p->s1);
            PT(level+1); printf("RIGHT HAND SIDE\n");
            printExpr(level+2, p->s2);
            break;

        case A_IF: {
            PT(level); printf("IF Statement\n");
            PT(level+1); printf("CONDITION\n");
            printExpr(level+2, p->s1);

            ASTnode *pair = p->s2;
            if (pair && pair->s1) {
                PT(level+1); printf("IF BODY\n");
                ASTprint(level+2, pair->s1);
            }
            if (pair && pair->s2) {
                PT(level+1); printf("ELSE\n");
                ASTprint(level+2, pair->s2);
            }
            break;
        }

        case A_WHILE:
            PT(level);   printf("WHILE\n");
            PT(level+1); printf("CONDITION\n");
            printExpr(level+2, p->s1);
            PT(level+1); printf("WHILE BODY\n");
            ASTprint(level+2, p->s2);
            break;

        case A_READ:
            PT(level); printf("READ\n");
            ASTprint(level+1, p->s1);
            break;

        case A_WRITE:
            PT(level); printf("WRITE\n");
            if (p->name) {
                PT(level+1); printf("STRING: %s\n", p->name);
            } else {
                printExpr(level+1, p->s1);
            }
            break;

        case A_EXPRSTMT:
            PT(level); printf("Expression Statement\n");
            ASTprint(level+1, p->s1);
            break;

        case A_CALL:
            PT(level); printf("CALL %s\n", p->name);
            PT(level+1); printf("(\n");
            ASTprintFlatten(level+2, p->s1);
            PT(level+1); printf(")\n");
            break;

        case A_ARG:
            PT(level); printf("CALL ARGUMENT\n");
            ASTprint(level+1, p->s1);
            break;

        case A_VAR: {
            struct SymbTab *e = Search(p->name, 100, 1);
            int off = e ? e->offset : 0;
            int lev = e ? e->level  : 0;

            PT(level);
            printf("VAR with name %s with offset %d and level %d\n",
                   p->name, off, lev);

            if (p->s1) {
                PT(level); printf("[\n");
                printExpr(level+1, p->s1);
                PT(level); printf("]\n");
            }
            break;
        }

        case A_NUM:
            PT(level);
            printf("NUM with value %d\n", p->value);
            break;

        case A_TRUE:
            PT(level);
            printf("NUM with value 1\n");
            break;

        case A_FALSE:
            PT(level);
            printf("NUM with value 0\n");
            break;

        case A_EXPR:
            printExpr(level, p);
            break;

        case A_RETURN:
            PT(level); printf("RETURN\n");
            if (p->s1)
                printExpr(level+1, p->s1);
            break;

        case A_CONNECTOR:
            ASTprint(level, p->s1);
            ASTprint(level, p->s2);
            break;

        default:
            PT(level);
            printf("UNKNOWN AST NODE %d\n", p->nodetype);
            break;
    }
}

/* flatten connectors */
static void ASTprintFlatten(int level, ASTnode *n)
{
    if (!n) return;
    if (n->nodetype == A_CONNECTOR) {
        ASTprintFlatten(level, n->s1);
        ASTprintFlatten(level, n->s2);
    } else {
        ASTprint(level, n);
    }
}

/* print an expression node */
static void printExpr(int level, ASTnode *p)
{
    if (!p) return;

    if (p->nodetype == A_EXPR) {
        PT(level);
        printf("EXPR %s\n", OpToString(p->operator));
        if (p->operator == A_NOT) {
            ASTprint(level+1, p->s1);
        } else {
            ASTprint(level+1, p->s1);
            ASTprint(level+1, p->s2);
        }
        return;
    }

    ASTprint(level, p);
}

/* recursively apply a type across var-decl list */
static void StampTypeRec(ASTnode *n, enum DataTypes t)
{
    if (!n) return;
    if (n->nodetype == A_CONNECTOR) {
        StampTypeRec(n->s1, t);
        StampTypeRec(n->s2, t);
        return;
    }
    if (n->nodetype == A_VARDEC)
        n->datatype = t;
}

void StampType(ASTnode *listOrItem, enum DataTypes t)
{
    StampTypeRec(listOrItem, t);
}

/* basic helpers for parameter checking */
static ASTnode *Head(ASTnode *n) { 
    return (n && n->nodetype == A_CONNECTOR) ? n->s1 : n; 
}
static ASTnode *Tail(ASTnode *n) { 
    return (n && n->nodetype == A_CONNECTOR) ? n->s2 : NULL; 
}

/* match parameter counts & array types */
int check_params(ASTnode *F, ASTnode *A)
{
    if (!F && !A) return 1;
    if (!F || !A) return 0;

    ASTnode *Fp = Head(F);
    ASTnode *Ap = Head(A);

    if (!Fp || Fp->nodetype != A_PARAM) return 0;
    if (!Ap || Ap->nodetype != A_ARG)   return 0;

    return check_params(Tail(F), Tail(A));
}
