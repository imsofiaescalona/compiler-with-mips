# Compilers MIPS code Fall 2025 
.data

_L0: .asciiz "   inside square of "
_L1: .asciiz " is "
_L2: .asciiz "enter value  "
_L3: .asciiz "  total is "

.align 2

nums: .space 20  # global variable
total: .space 4  # global variable

.text

.globl main

square:		# START of FUNCTION

	subu $a0, $sp, 12	# # adjust the stack for function setup
	sw $sp, 0($a0)	# #remember old sp
	sw $ra, 4($a0)	# #remember current return address
	move $sp, $a0	# # adjust the stack pointer

	sw $t0, 8($sp)	# #store first param from $t0 into stack slot

	li $v0, 4	# #print a string
	la $a0, _L0	# #print fetch string location
	syscall	# # Perform a write string

	move $a0, $sp	# VAR local make a copy of stackpointer
	addi $a0, $a0, 8	# VAR local stack pointer plus offset
	lw $a0, ($a0)	# EXPR is VAR, load value
	li $v0, 1	# # Print the number
	syscall	# # system call for print number

	li $v0, 4	# #print a string
	la $a0, _L1	# #print fetch string location
	syscall	# # Perform a write string

	move $a0, $sp	# VAR local make a copy of stackpointer
	addi $a0, $a0, 8	# VAR local stack pointer plus offset
	lw $a0, ($a0)	# EXPR is VAR, load value
	move $t0, $a0	# save left side
	move $a0, $sp	# VAR local make a copy of stackpointer
	addi $a0, $a0, 8	# VAR local stack pointer plus offset
	lw $a0, ($a0)	# EXPR is VAR, load value
	move $t1, $a0	# save right side
	mult $t0, $t1	# multiply
	mflo $a0	# result of multiply
	move $v0, $a0	# # return value into $v0
	lw $ra, 4($sp)	# # restore RA
	lw $sp, 0($sp)	# # restore old SP
	jr $ra	# # return from function

main:		# START of FUNCTION

	subu $a0, $sp, 20	# # adjust the stack for function setup
	sw $sp, 0($a0)	# #remember old sp
	sw $ra, 4($a0)	# #remember current return address
	move $sp, $a0	# # adjust the stack pointer

	move $a0, $sp	# VAR local make a copy of stackpointer
	addi $a0, $a0, 8	# VAR local stack pointer plus offset
	move $s0, $a0	# #save LHS address
	li $a0, 0	# EXPR is constant
	sw $a0, 0($s0)	# #assignment

	la $a0, total	# EMIT Var global variable base
	move $s0, $a0	# #save LHS address
	li $a0, 0	# EXPR is constant
	sw $a0, 0($s0)	# #assignment

_L4:		# #WHILE top
	move $a0, $sp	# VAR local make a copy of stackpointer
	addi $a0, $a0, 8	# VAR local stack pointer plus offset
	lw $a0, ($a0)	# EXPR is VAR, load value
	move $t0, $a0	# save left side
	li $a0, 5	# EXPR is constant
	move $t1, $a0	# save right side
	slt $a0, $t0, $t1	# <
	beq $a0, $zero, _L5	# #WHILE condition false, exit
	li $v0, 4	# #print a string
	la $a0, _L2	# #print fetch string location
	syscall	# # Perform a write string

	move $a0, $sp	# VAR local make a copy of stackpointer
	addi $a0, $a0, 8	# VAR local stack pointer plus offset
	lw $a0, ($a0)	# EXPR is VAR, load value
	move $a1, $a0	# array index in $a1
	sll $a1, $a1, 2	# index * WSIZE (bytes)
	la $a0, nums	# EMIT Var global variable base
	addu $a0, $a0, $a1	# address = GLOBAL base + index offset
	li $v0, 5	# #read a number from input
	syscall	# #reading a number
	sw $v0, ($a0)	# #store the READ into a mem location

	move $a0, $sp	# VAR local make a copy of stackpointer
	addi $a0, $a0, 8	# VAR local stack pointer plus offset
	move $s0, $a0	# #save LHS address
	move $a0, $sp	# VAR local make a copy of stackpointer
	addi $a0, $a0, 8	# VAR local stack pointer plus offset
	lw $a0, ($a0)	# EXPR is VAR, load value
	move $t0, $a0	# save left side
	li $a0, 1	# EXPR is constant
	move $t1, $a0	# save right side
	addu $a0, $t0, $t1	# add
	sw $a0, 0($s0)	# #assignment

	j _L4	# #back to WHILE top
_L5:		# #END WHILE

	move $a0, $sp	# VAR local make a copy of stackpointer
	addi $a0, $a0, 8	# VAR local stack pointer plus offset
	move $s0, $a0	# #save LHS address
	li $a0, 0	# EXPR is constant
	sw $a0, 0($s0)	# #assignment

_L6:		# #WHILE top
	move $a0, $sp	# VAR local make a copy of stackpointer
	addi $a0, $a0, 8	# VAR local stack pointer plus offset
	lw $a0, ($a0)	# EXPR is VAR, load value
	move $t0, $a0	# save left side
	li $a0, 5	# EXPR is constant
	move $t1, $a0	# save right side
	slt $a0, $t0, $t1	# <
	beq $a0, $zero, _L7	# #WHILE condition false, exit
	move $a0, $sp	# VAR local make a copy of stackpointer
	addi $a0, $a0, 12	# VAR local stack pointer plus offset
	move $s0, $a0	# #save LHS address
	move $a0, $sp	# VAR local make a copy of stackpointer
	addi $a0, $a0, 8	# VAR local stack pointer plus offset
	lw $a0, ($a0)	# EXPR is VAR, load value
	move $a1, $a0	# array index in $a1
	sll $a1, $a1, 2	# index * WSIZE (bytes)
	la $a0, nums	# EMIT Var global variable base
	addu $a0, $a0, $a1	# address = GLOBAL base + index offset
	lw $a0, ($a0)	# EXPR is VAR, load value
	move $t0, $a0	# argument in $t0
	jal square	# function call
	move $a0, $v0	# use return value as expr
	sw $a0, 0($s0)	# #assignment

	move $a0, $sp	# VAR local make a copy of stackpointer
	addi $a0, $a0, 12	# VAR local stack pointer plus offset
	lw $a0, ($a0)	# EXPR is VAR, load value
	li $v0, 1	# # Print the number
	syscall	# # system call for print number

	la $a0, total	# EMIT Var global variable base
	move $s0, $a0	# #save LHS address
	la $a0, total	# EMIT Var global variable base
	lw $a0, ($a0)	# EXPR is VAR, load value
	move $t0, $a0	# save left side
	move $a0, $sp	# VAR local make a copy of stackpointer
	addi $a0, $a0, 12	# VAR local stack pointer plus offset
	lw $a0, ($a0)	# EXPR is VAR, load value
	move $t1, $a0	# save right side
	addu $a0, $t0, $t1	# add
	sw $a0, 0($s0)	# #assignment

	move $a0, $sp	# VAR local make a copy of stackpointer
	addi $a0, $a0, 8	# VAR local stack pointer plus offset
	move $s0, $a0	# #save LHS address
	move $a0, $sp	# VAR local make a copy of stackpointer
	addi $a0, $a0, 8	# VAR local stack pointer plus offset
	lw $a0, ($a0)	# EXPR is VAR, load value
	move $t0, $a0	# save left side
	li $a0, 1	# EXPR is constant
	move $t1, $a0	# save right side
	addu $a0, $t0, $t1	# add
	sw $a0, 0($s0)	# #assignment

	j _L6	# #back to WHILE top
_L7:		# #END WHILE

	li $v0, 4	# #print a string
	la $a0, _L3	# #print fetch string location
	syscall	# # Perform a write string

	la $a0, total	# EMIT Var global variable base
	lw $a0, ($a0)	# EXPR is VAR, load value
	li $v0, 1	# # Print the number
	syscall	# # system call for print number

	lw $ra, 4($sp)	# # restore RA
	lw $sp, 0($sp)	# # restore old SP
	li $v0, 10	# # Leave MAIN program
	syscall	# # leave Main

