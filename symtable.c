/* Symbol Table -- linked list
   Used for Compilers class
   Modified Spring 2015 to allow for name to be pointed to by symtable,
   instead of copied, since the name is copied into the heap
   Modified to have levels. A level 0 means global variable, other levels mean
   in range of the function. We start out our offsets at 0 (from stack pointer) 
   for level 1 when we enter a functional declaration.
   We increment offset each time we insert a new variable. A variable is 
   considered to be valid if it is found in the symbol table at our level or lesser level. 
   If at 0, then it is global.
   We return a pointer to the symbol table when a variable matches our criteria.
   We add a routine to remove variables at our level and above.
*/

#include <string.h>
#include "ast.h"
#include "symtable.h"

int GTEMP = 0; /* Global Temp counter */

// PRE: Assume one up global variable GTEMP
// POST: Returns string with the format _t%d and increments the global variable
// USAGE: Creates a variable name that is used to hold temporary, intermediate
// values in the runtime environment
char *CreateTemp() {
    char hold[100];
    char *s;
    sprintf(hold, "_t%d", GTEMP++);
    s = strdup(hold);
    return s;
}

/* Simple Insert into the symbol table with the size, type level that the name is being inserted into */
// PRE: Given elements for an item in the symbol table
// POST: Inserts an item in the symbol table list provided
//       the symbol does not exist at the level
struct SymbTab *Insert(char *name, enum DataTypes my_assigned_type, enum SYMBOL_SUBTYPE subtype, int level, int mysize, int offset) {
    struct SymbTab *n;
    n = Search(name, level, 0);

    if (n != NULL) {
        printf("\n\tThe name %s exists at level %d already in the symbol table\n\tDuplicate can't be inserted", name, level);
        return NULL;
    } else {
        struct SymbTab *p;
        p = malloc(sizeof(struct SymbTab));
        p->name = name;
        p->offset = offset;              /* assign the offset */
        p->level = level;                /* assign the level */
        p->mysize = mysize;             /* assign the size */
        p->Declared_Type = my_assigned_type; /* assign the Type */
        p->SubType = subtype;           /* assign the Function */
        p->next = NULL;

        // Insert the record in the list ...
        if (first == NULL) {
            first = p;
        } else {
            p->next = first;
            first = p;
        }

        return p;
    }

    printf("\n\tLabel inserted\n");
}

/* Print out a single symbol table entry -- for debugging */
// PRE: Ptr to a symtabl structure
// POST: Output to the screen in human-readable form
void PrintSym(struct SymbTab *s) {
    printf("\t%s\t\t%d\t\t%d\t%d\n", s->name, s->offset, s->level, s->Declared_Type);
}

/* General display to see what is in our symbol table */
// PRE: Depends on global variable first
// POST: Formatted output of the symbol table
void Display() {
    struct SymbTab *p = first;
    printf("\n\tLABEL\t\tOffset \t\tLEVEL \ttype\n");
    while (p != NULL) {
        PrintSym(p);
        p = p->next;
    }
}

/* Search for a symbol name at level or below. We have to do multiple passes into
   the symbol table because we have to find the name closest to us.
   If recur is non-zero, then we look through all of the levels; otherwise, only our level.
   We return a pointer to a SymbTab structure so that we can use other
   functions/methods to get the attributes
*/
// PRE: Given a name and level and recur
// POST: Returns NULL if not there, otherwise a PTR to the element in the table
// DETAIL: Search will stop at first level if recur set to 0
//         Search will continue until level is 0 if recur is 1
struct SymbTab *Search(char name[], int level, int recur) {
    struct SymbTab *p;

    while (level >= 0) {
        p = first;
        while (p != NULL) {
            if ((strcmp(p->name, name) == 0) && (p->level == level))
                return p;
            p = p->next;
        }

        if (recur == 0)
            return NULL;

        level--; /* check the next level up */
    }

    return NULL; /* did not find it, return 0 */
}

/* Remove all entries that have the indicated level
   We need to take care about updating first pointer into the linked list when we
   are deleting edge elements
*/
// PRE: level
// POST: Removes all symbol table entries with level equal to or higher
int Delete(int level) {
    struct SymbTab *p = first;
    struct SymbTab *f = NULL; /* follower pointer */
    int SIZE = 0;

    while (p != NULL) {
        if (p->level >= level) {
            SIZE += p->mysize;

            if (f == NULL) {
                first = p->next;
            } else {
                f->next = p->next;
            }

            p = p->next;
        } else {
            f = p;
            p = p->next;
        }
    }

    return SIZE;
}

// PRE: No input
// POST: Boolean if table has a PROTOTYPE in it
int Has_Proto() {
    struct SymbTab *p = first;

    while (p != NULL) {
        if (p->SubType == SYM_FUNCTION_PROTO)
            return 1;
        p = p->next;
    }

    return 0;
}
