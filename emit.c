/*
  Emit.c -- emitter file for Compilers with MIPS
  Sofia Escalona
  Lab 9 - November 12, 2025

  Generates MIPS code from the AST and writes it to the output .asm file.
    Purpose: 
Create MIPS code for ALGOL structures with jumps, labels and MIPS directives
Incrementally create MIPS code for the ALGOL language
learn about activation records, how to update registers to simulate recursion by managing stack pointers
 and using the return value from a function call via a register.
 
 changes made:
 - added counter for labels and CreateLabel()
 - added EMIT() formatter and helpers for strings, globals, reads, writes, and assignments
 - added full emit_var() for globals, locals, and array addressing
 - added expression support including function calls (A_CALL)
 - added argument passing using stack temps + $t registers
 - added function prologue/epilogue and parameter setup in emit_function()
 - added emit_if() and emit_while() with labels and jumps
 - added emit_return() for return value handling

*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "emit.h"
#include "symtable.h"   /* Search(), SymbTab, SYM_* */

/* one-up counter for labels _L0, _L1, ... */
static int label_index = 0;

/* forward declarations for helpers that only live in this file */
static void emit_read(ASTnode *p, FILE *fp);
static void emit_expr(ASTnode *p, FILE *fp);
static void emit_var(ASTnode *p, FILE *fp);
static void emit_assign(ASTnode *p, FILE *fp);
static void emit_if(ASTnode *p, FILE *fp);
static void emit_while(ASTnode *p, FILE *fp);
static void emit_return(ASTnode *p, FILE *fp);



/*
  CreateLabel

  PRE:  none
  POST: returns a freshly allocated string like "_L0", "_L1", ...
*/
char *CreateLabel(void)
{
    char temp[32];
    snprintf(temp, sizeof(temp), "_L%d", label_index++);

    char *s = (char *)malloc(strlen(temp) + 1);
    if (s == NULL) {
        fprintf(stderr, "Out of memory in CreateLabel\n");
        exit(1);
    }
    strcpy(s, temp);
    return s;
}

/*
  emit

  PRE:  possible label, command, comment
  POST: formatted MIPS line written to fp
*/
void emit(FILE *fp, char *label, char *command, char *comment)
{
    if (label   == NULL) label   = "";
    if (command == NULL) command = "";
    if (comment == NULL) comment = "";

    if (strcmp(comment, "") == 0) {
        /* no comment */
        if (strcmp(label, "") == 0)
            fprintf(fp, "\t%s\n", command);
        else
            fprintf(fp, "%s:\t%s\n", label, command);
    } else {
        /* has a comment */
        if (strcmp(label, "") == 0)
            fprintf(fp, "\t%s\t# %s\n", command, comment);
        else
            fprintf(fp, "%s:\t%s\t# %s\n", label, command, comment);
    }
}

/*
  EMIT_STRINGS

  PRE:  p is a (sub)tree root, fp is an open FILE* for the .asm output
  POST: walks the tree, finds all WRITE statements that contain string
        literals (p->name != NULL), assigns each such AST node a label
        (p->label) using CreateLabel(), and emits lines like:

        _L0: .asciiz "hello world"

        into the .data section.
*/
void EMIT_STRINGS(ASTnode *p, FILE *fp)
{
    if (p == NULL) return;

    /* flatten connector chains */
    if (p->nodetype == A_CONNECTOR) {
        EMIT_STRINGS(p->s1, fp);
        EMIT_STRINGS(p->s2, fp);
        return;
    }

    /* string literal in a write statement: write "text"; */
    if (p->nodetype == A_WRITE && p->name != NULL) {

        if (p->label == NULL) {
            p->label = CreateLabel();   /* _L0, _L1, ... */
        }

        const char *src = p->name;
        if (*src == '"') src++;
        size_t len = strlen(src);
        if (len > 0 && src[len - 1] == '"') len--;

        fprintf(fp, "%s: .asciiz \"", p->label);

        for (size_t i = 0; i < len; i++) {
            char c = src[i];
            if (c == '"') {
                fputc('\\', fp);
                fputc('"', fp);
            } else {
                fputc(c, fp);
            }
        }
        fprintf(fp, "\"\n");
    }

    /* recurse into children */
    EMIT_STRINGS(p->s1, fp);
    EMIT_STRINGS(p->s2, fp);
}

/*
  EMIT_GLOBALS

  PRE:  p is the AST for the whole program, fp is open FILE*
  POST: walks the tree, finds all global variable declarations (A_VARDEC
        whose symbol-table entry is at level 0), and emits lines like:

        A: .space 400  # global variable

        where 400 == mysize * WSIZE.
*/
void EMIT_GLOBALS(ASTnode *p, FILE *fp)
{
    if (p == NULL) return;

    if (p->nodetype == A_CONNECTOR) {
        EMIT_GLOBALS(p->s1, fp);
        EMIT_GLOBALS(p->s2, fp);
        return;
    }

    if (p->nodetype == A_VARDEC && p->name != NULL) {
        struct SymbTab *e = Search(p->name, 0, 0);   /* globals only */
        if (e != NULL && e->level == 0) {
            if (e->SubType == SYM_SCALAR || e->SubType == SYM_ARRAY) {
                int bytes = e->mysize * WSIZE;
                fprintf(fp, "%s: .space %d  # global variable\n",
                        p->name, bytes);
            }
        }
    }

    EMIT_GLOBALS(p->s1, fp);
    EMIT_GLOBALS(p->s2, fp);
}


/*
  emit_expr

  PRE:  p is a pointer to an expression tree component:
        - A_NUM, A_VAR, A_TRUE, A_FALSE, or A_EXPR
        fp is an open FILE* for MIPS output

  POST: $a0 will have the value of the expression after the emitted MIPS
*/
static void emit_expr(ASTnode *p, FILE *fp)
{
    char s[100];

    if (p == NULL) {
        printf("illegal use of emit_expr with NULL pointer\n");
        exit(1);
    }

    switch (p->nodetype) {

    case A_NUM:
        sprintf(s, "li $a0, %d", p->value);
        emit(fp, "", s, "EXPR is constant");
        return;

    case A_TRUE:
        emit(fp, "", "li $a0, 1", "EXPR is TRUE");
        return;

    case A_FALSE:
        emit(fp, "", "li $a0, 0", "EXPR is FALSE");
        return;

    case A_VAR:
        emit_var(p, fp);                 /* address in $a0 */
        emit(fp, "", "lw $a0, ($a0)", "EXPR is VAR, load value");
        return;

    case A_EXPR:
        /* unary NOT */
        if (p->operator == A_NOT) {
            emit_expr(p->s1, fp);                    /* value → $a0 */
            emit(fp, "", "seq $a0, $a0, $zero", "logical NOT");
            return;
        }

        /* binary operators: left in $t0, right in $t1 */
        emit_expr(p->s1, fp);
        emit(fp, "", "move $t0, $a0", "save left side");
        emit_expr(p->s2, fp);
        emit(fp, "", "move $t1, $a0", "save right side");

        switch (p->operator) {
        case A_PLUS:
            emit(fp, "", "addu $a0, $t0, $t1", "add");
            break;

        case A_MINUS:
            emit(fp, "", "subu $a0, $t0, $t1", "subtract");
            break;

        case A_TIMES:
            /* t0 * t1 -> HI/LO, take LO into a0 */
            emit(fp, "", "mult $t0, $t1", "multiply");
            emit(fp, "", "mflo $a0", "result of multiply");
            break;

        case A_DIVIDE:
            /* t0 / t1 -> HI/LO, quotient in LO */
            emit(fp, "", "div $t0, $t1", "divide");
            emit(fp, "", "mflo $a0", "quotient into a0");
            break;


        case A_LT:
            emit(fp, "", "slt $a0, $t0, $t1", "<");
            break;

        case A_GT:
            emit(fp, "", "slt $a0, $t1, $t0", ">");
            break;

        case A_LE:
            /* a0 = (t0 <= t1) = !(t1 < t0) */
            emit(fp, "", "slt $t2, $t1, $t0", "t2 = (t1 < t0)");
            emit(fp, "", "xori $a0, $t2, 1", "<=");
            break;

        case A_GE:
            /* a0 = (t0 >= t1) = !(t0 < t1) */
            emit(fp, "", "slt $t2, $t0, $t1", "t2 = (t0 < t1)");
            emit(fp, "", "xori $a0, $t2, 1", ">=");
            break;

        case A_EQ:
            /* a0 = (t0 == t1) */
            emit(fp, "", "subu $t2, $t0, $t1", "diff");
            emit(fp, "", "sltiu $a0, $t2, 1", "==");
            break;

        case A_NE:
            /* a0 = (t0 != t1) */
            emit(fp, "", "subu $t2, $t0, $t1", "diff");
            emit(fp, "", "sltu $a0, $zero, $t2", "!=");
            break;

        case A_AND:
            /* logical AND: normalize then AND */
            emit(fp, "", "sne $t0, $t0, $zero", "normalize left");
            emit(fp, "", "sne $t1, $t1, $zero", "normalize right");
            emit(fp, "", "and $a0, $t0, $t1", "logical AND");
            break;

        case A_OR:
            /* logical OR: normalize then OR */
            emit(fp, "", "sne $t0, $t0, $zero", "normalize left");
            emit(fp, "", "sne $t1, $t1, $zero", "normalize right");
            emit(fp, "", "or $a0, $t0, $t1", "logical OR");
            break;
            
        default:
            printf("emit_expr: operator not implemented yet\n");
            exit(1);
        }
        return;
        
        case A_CALL:
    {
        char s[100];

        ASTnode *arg = p->s1;   /* A_ARG or NULL */

        if (arg != NULL) {
            if (arg->nodetype != A_ARG) {
                printf("emit_expr CALL: only single arg calls supported for now\n");
                exit(1);
            }

            /* evaluate the argument expression $a0 */
            emit_expr(arg->s1, fp);   /* arg expr in $a0 */

            /* put it in $t0 so the callee can copy it into its param slot */
            emit(fp, "", "move $t0, $a0", "argument in $t0");
        }

        /* call the function */
        sprintf(s, "jal %s", p->name);
        emit(fp, "", s, "function call");

        /* after call, assume return value is in $v0, use as expr result */
        emit(fp, "", "move $a0, $v0", "use return value as expr");
        return;
    }

    default:
        printf("emit_expr base case not known, nodetype=%d\n", p->nodetype);
        exit(1);
    }
}
/*
  emit_var

  PRE:  p is a pointer to an A_VAR node
        fp is an open FILE* for MIPS output

  POST: $a0 will have the address of the variable (or array element)
        if p->s1 != NULL, it's an array access: p->s1 is the index expr 
*/

// for array we have to add on the internal offset to these values
static void emit_var(ASTnode *p, FILE *fp)
{
    char s[100];

    if (p == NULL || p->name == NULL) {
        printf("emit_var called with bad node\n");
        exit(1);
    }

    // look up the symbol table entry for this variable
    struct SymbTab *e = Search(p->name, 999, 1);   // search all levels
    if (e == NULL) {
        printf("emit_var: cannot find %s in symbol table\n", p->name);
        exit(1);
    }

    int isArray = (p->s1 != NULL);

    /* If array element, compute index * WSIZE into $a1 first*/
    if (isArray) {
        // evaluate index -> $a0
        emit_expr(p->s1, fp);                     // index in $a0
        emit(fp, "", "move $a1, $a0", "array index in $a1");
        sprintf(s, "sll $a1, $a1, %d", LOG_WSIZE);
        emit(fp, "", s, "index * WSIZE (bytes)");
    }

    /*GLOBALS: level 0 */
    if (e->level == 0)
    {
        // get the base address of Global Var / array
        sprintf(s, "la $a0, %s", p->name);
        emit(fp, "", s, "EMIT Var global variable base");

        if (isArray) {
            emit(fp, "", "addu $a0, $a0, $a1",
                 "address = GLOBAL base + index offset");
        }
    }
    /*LOCALS / PARAMS: level > 0*/
    else
    {
        int offsetBytes = e->offset * WSIZE;

        // base = copy of SP + local/param offset
        emit(fp, "", "move $a0, $sp",
             "VAR local make a copy of stackpointer");
        sprintf(s, "addi $a0, $a0, %d", offsetBytes);
        emit(fp, "", s, "VAR local stack pointer plus offset");

        if (isArray) {
            emit(fp, "", "addu $a0, $a0, $a1",
                 "address = LOCAL base + index offset");
        }
    }

    // at exit: $a0 holds the address of the scalar or array element
} // of emit_var

/*
  emit_read

  PRE:  PTR to a read var
  POST: MIPS code to generate location of VAR and Read it in
*/
static void emit_read(ASTnode *p, FILE *fp)
{
    /* p->s1 is the VAR node */
    emit_var(p->s1, fp);                 /* a0 is the memory location needed */

    emit(fp, "", "li $v0, 5", "#read a number from input");
    emit(fp, "", "syscall",  "#reading a number");
    emit(fp, "", "sw $v0, ($a0)", "#store the READ into a mem location");
    fprintf(fp, "\n");
}

/*
  emit_write

  PRE:  PTR to a WRITE node
  POST: MIPS code to perform WRITE (strings and simple expressions)
*/
void emit_write(ASTnode *p, FILE *fp)
{
    char s[100];

    if (p->name != NULL) {
        /* write "string"; */
        emit(fp, "", "li $v0, 4", "#print a string");
        sprintf(s, "la $a0, %s", p->label);
        emit(fp, "", s, "#print fetch string location");
        emit(fp, "", "syscall", "# Perform a write string");
        fprintf(fp, "\n");
    } else {
        /* write expr; */
        emit_expr(p->s1, fp);             /* value in $a0 */
        emit(fp, "", "li $v0, 1", "# Print the number");
        emit(fp, "", "syscall", "# system call for print number");
        fprintf(fp, "\n");
    }
}

/*
  emit_function

  PRE:  PTR to an A_FUNCTION node
  POST: emits prologue, body, and epilogue for this function
*/
void emit_function(ASTnode *p, FILE *fp)
{
    char s[100];

    
    int frameWords;
        
    if (strcmp(p->name, "main") == 0) {
        frameWords = 5;   // oldSP, RA, local g, temp arg, temp assign
    } else {
        frameWords = 3;   // oldSP, RA, first param/local slot
    }
    int frameSize = frameWords * WSIZE;   // bytes

    /* print the function name as a label */
    emit(fp, p->name, "", "START of FUNCTION");
    fprintf(fp, "\n");  

    /* function prologue: build activation record */
    //Carve out the stack frame
    sprintf(s, "subu $a0, $sp, %d", frameSize);
    emit(fp, "", s, "# adjust the stack for function setup");
    emit(fp, "", "sw $sp, 0($a0)", "#remember old sp");
    emit(fp, "", "sw $ra, 4($a0)", "#remember current return address");
    emit(fp, "", "move $sp, $a0",  "# adjust the stack pointer");
    fprintf(fp, "\n");
      
    //copy registers to locations for formal parameter values
    if (p->s1 != NULL && p->s1->nodetype == A_PARAM) {
        struct SymbTab *e = Search(p->s1->name, 1, 0);  /* param z at level 1 */
        if (e == NULL) {
            printf("emit_function: cannot find param %s\n", p->s1->name);
            exit(1);
        }

        int offsetBytes = e->offset * WSIZE;
        sprintf(s, "sw $t0, %d($sp)", offsetBytes);
        emit(fp, "", s, "#store first param from $t0 into stack slot");
        fprintf(fp, "\n");
    }


    /* body */
    //use emit_ast() to print out the rest of the statements (function body)

    emit_ast(p->s2, fp);

    /* epilogue */
    //Generate an implicit return depending on main or not main.
    if (strcmp(p->name, "main") == 0) {
        emit(fp, "", "lw $ra, 4($sp)", "# restore RA");
        emit(fp, "", "lw $sp, 0($sp)", "# restore old SP");
        emit(fp, "", "li $v0, 10",  "# Leave MAIN program");
        emit(fp, "", "syscall",     "# leave Main");
    } else {
        emit(fp, "", "move $v0, $a0", "# return value into $v0");
        emit(fp, "", "lw $ra, 4($sp)", "# restore RA");
        emit(fp, "", "lw $sp, 0($sp)", "# restore old SP");
        emit(fp, "", "jr $ra",      "# return from function");
    }

    fprintf(fp, "\n");
}

/*
  emit_assign

  PRE:  p is an A_ASSIGN node:
        p->s1 = VAR (LHS)
        p->s2 = EXPR (RHS)
        fp is open FILE* for MIPS output

  POST: MIPS code emitted that:
        1) gets address of LHS variable into $a0
        2) evaluates RHS expression into $a0
        3) stores RHS value into LHS memory location
*/
static void emit_assign(ASTnode *p, FILE *fp)
{
    char s[100];

    /* 1) get LHS address into $a0 */
    emit_var(p->s1, fp);
    emit(fp, "", "move $s0, $a0", "#save LHS address");

    /* 2) compute RHS value into $a0 */
    emit_expr(p->s2, fp);

    /* 3) store RHS into that address */
    sprintf(s, "sw $a0, 0($s0)");
    emit(fp, "", s, "#assignment");
    fprintf(fp, "\n");
}

/*
  emit_return

  PRE:  p is an A_RETURN node:
        p->s1 = expression to return (may be NULL for void)
  POST: places return value in $v0 (if any), restores RA and SP,
        and jumps back to caller.
*/
static void emit_return(ASTnode *p, FILE *fp)
{
    /* compute return expression if present */
    if (p->s1 != NULL) {
        emit_expr(p->s1, fp);                 /* value in $a0 */
        emit(fp, "", "move $v0, $a0", "#move return value into $v0");
    }

    /* epilogue: restore RA and SP, then return */
    emit(fp, "", "lw $ra, 4($sp)", "#restore RA (return addr)");
    emit(fp, "", "lw $sp, ($sp)",  "#restore SP");
    emit(fp, "", "jr $ra",         "# return from function");
    fprintf(fp, "\n");
}


/*
  emit_if

  PRE:  p is an A_IF node:
        p->s1 = condition expression
        p->s2 = block node:
                p->s2->s1 = THEN body
                p->s2->s2 = ELSE body or NULL

  POST: MIPS code emitted that:
        1) evaluates condition → $a0
        2) branches to ELSE label if false
        3) emits THEN body
        4) jumps to END label
        5) emits ELSE body if present
*/
static void emit_if(ASTnode *p, FILE *fp)
{
    char *Lfalse = CreateLabel();
    char *Lend   = CreateLabel();
    char s[100];

    /* 1) evaluate condition → $a0 */
    emit_expr(p->s1, fp);

    /* 2) if $a0 == 0, branch to ELSE */
    sprintf(s, "beq $a0, $zero, %s", Lfalse);
    emit(fp, "", s, "#IF condition false, go to ELSE");

    /* 3) THEN block */
    if (p->s2 && p->s2->s1)
        emit_ast(p->s2->s1, fp);

    /* jump over ELSE */
    sprintf(s, "j %s", Lend);
    emit(fp, "", s, "#jump past ELSE");

    /* 4) ELSE part */
    emit(fp, Lfalse, "", "#ELSE part");
    if (p->s2 && p->s2->s2)
        emit_ast(p->s2->s2, fp);

    /* 5) END label */
    emit(fp, Lend, "", "#END IF");
    fprintf(fp, "\n");
}

/*
  emit_while

  PRE:  p is an A_WHILE node:
        p->s1 = condition expression
        p->s2 = loop body

  POST: MIPS code emitted that:
        1) labels the top of loop
        2) evaluates condition → $a0
        3) branches to EXIT if false
        4) emits loop body
        5) jumps back to top
*/
static void emit_while(ASTnode *p, FILE *fp)
{
    char *Ltop  = CreateLabel();
    char *Lexit = CreateLabel();
    char s[100];

    /* 1) top of loop */
    emit(fp, Ltop, "", "#WHILE top");

    /* 2) evaluate condition */
    emit_expr(p->s1, fp);

    /* 3) if false → exit loop */
    sprintf(s, "beq $a0, $zero, %s", Lexit);
    emit(fp, "", s, "#WHILE condition false, exit");

    /* 4) loop body */
    emit_ast(p->s2, fp);

    /* 5) jump back to top */
    sprintf(s, "j %s", Ltop);
    emit(fp, "", s, "#back to WHILE top");

    /* exit label */
    emit(fp, Lexit, "", "#END WHILE");
    fprintf(fp, "\n");
}

/*
  emit_ast

  PRE:  PTR to ASTnode
  POST: Walks the AST to produce MIPS code for functions and statements.
*/
void emit_ast(ASTnode *p, FILE *fp)
{
    if (p == NULL) return;

    switch (p->nodetype) {

    case A_PROGRAM:
        emit_ast(p->s1, fp);
        break;

    case A_CONNECTOR:
        emit_ast(p->s1, fp);
        emit_ast(p->s2, fp);
        break;

    case A_BLOCK:
        /* s1: locals, s2: statements */
        emit_ast(p->s2, fp);
        break;

    case A_VARDEC:
        /* globals already handled in EMIT_GLOBALS */
        break;

    case A_FUNCTIONDEC:
        emit_function(p, fp);
        break;

    case A_WRITE:
        emit_write(p, fp);
        break;

    case A_READ:
        emit_read(p, fp);
        break;

    case A_ASSIGN:
        emit_assign(p, fp);
        break;

    /* 
       PRE:  p is A_EXPRSTMT, p->s1 is expression
       POST: expression is evaluated, result left in $a0 and ignored
    */
    case A_EXPRSTMT:
        if (p->s1) emit_expr(p->s1, fp);
        break;

    case A_IF:
        emit_if(p, fp);
        break;

    case A_WHILE:
        emit_while(p, fp);
        break;

    case A_RETURN:
        emit_return(p, fp);
        break;



    case A_CALL:
    {
        char s[100];

        ASTnode *arg = p->s1;   // should be A_ARG or NULL

        if (arg != NULL) {
            // evaluate the argument expression 
            //    arg->s1 is the expression node
            emit_expr(arg->s1, fp);           // arg value in $a0

            // store temporarily on the stack
            emit(fp, "", "subu $sp, $sp, 4", "#make space for arg temp");
            emit(fp, "", "sw $a0, 0($sp)",  "#store arg temp on stack");

            // load into $t0 for the callee
            emit(fp, "", "lw $t0, 0($sp)",  "#move arg from temp into $t0");
        }

        // call the function
        sprintf(s, "jal %s", p->name);
        emit(fp, "", s, "#function call");

        //  pop the arg temp
        if (arg != NULL) {
            emit(fp, "", "addiu $sp, $sp, 4", "#pop arg temp");
        }

        // function result is in $v0 → treat as expr result
        emit(fp, "", "move $a0, $v0", "#use return value as expr");
        return;
    }



    default:
        printf("emit_ast() unknown nodetype %d\n", p->nodetype);
        printf("exiting FIX FIX FIX\n");
        exit(1);
    }
}

/*
  EMIT

  PRE:  p is the root of the AST (program), fp is already opened.
  POST: Writes the MIPS header and then walks the AST.
*/
void EMIT(ASTnode *p, FILE *fp)
{
    fprintf(fp, "# Compilers MIPS code Fall 2025 \n");
    fprintf(fp, ".data\n\n");

    EMIT_STRINGS(p, fp);

    fprintf(fp, "\n.align 2\n\n");

    EMIT_GLOBALS(p, fp);

    fprintf(fp, "\n.text\n\n");
    fprintf(fp, ".globl main\n\n");

    emit_ast(p, fp);
}
