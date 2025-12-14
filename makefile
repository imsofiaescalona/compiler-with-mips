# 
#
# Makefile for Lab9
# Compilers
# Sofia Escalona
# Nov 12, 2025
# Generates an executable named lab9

all:	lab9

lab9:	ast.c ast.h lab9.y lab9.l emit.c emit.h symtable.c symtable.h
		lex lab9.l 
		yacc -d lab9.y
		gcc -o lab9 ast.c lex.yy.c y.tab.c symtable.c emit.c

clean:
		rm -f lab9 lex.yy.c y.tab.c y.tab.h
