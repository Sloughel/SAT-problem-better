#pragma once
#include<stdio.h>
#include<stdlib.h>
#include<string>
#include<time.h>
#include<stdbool.h>
#define ERROR -1
#define MAX_CLAUSE_SIZE 15
#define SIZE 9
#define EMPTY 0


typedef enum {
	UNASSIGNED,
	TRUE,
	FALSE
}Assignment;

typedef enum {
	UNRESOLVED,
	SATISFIED,
	CONFLICT
}ClauseState;

typedef struct {
	int var;
	bool neg;
}Literal;

typedef struct {
	Literal* literals;
	int size;
	int watch;
	int watch2;
	ClauseState state;
}Clause;

typedef struct {
	Assignment value;
	unsigned int activity;
	int decision_level;
	Clause** pos_clauses;
	Clause** neg_clauses;
	int pos_count;
	int neg_count;
}Variable;

typedef struct {
	Variable* variables;
	Clause* clauses;
	int var_count;
	int clause_count;
	int* trail;
	int* trail_level;
	int trail_size;
	int decision_level;
	unsigned int var_inc;
	unsigned int decay_factor;
}Solver;

bool dpll(Solver* s);
void read_variables_and_clauses_from_file(int* variable_number, int* clause_number, FILE* fp);
Solver* solver_init(int var_count, int clause_count);
void solver_add_clause(Solver* s, int clause_idx, Literal* literals, int size);
Literal* get_clause_set(FILE* fp, int* size);
Solver* solver_init(int var_count, int clause_count);
void solver_free(Solver* s);
//void generatefinal(int sudoku[SIZE][SIZE]);