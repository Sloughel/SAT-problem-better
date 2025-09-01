#include"stu.h"


Solver* solver_init(int var_count, int clause_count) {
	Solver* s = (Solver*)malloc(sizeof(Solver));
	if (s == NULL)return NULL;
	s->var_count = var_count;
	s->clause_count = clause_count;
	s->variables = (Variable*)calloc(var_count, sizeof(Variable));
	s->clauses = (Clause*)calloc(clause_count, sizeof(Clause));
	s->trail = (int*)malloc(sizeof(int) * var_count);
	s->trail_level = (int*)malloc(var_count * sizeof(int));
	if (!s->variables || !s->clauses || !s->trail || !s->trail_level) {
		free(s->variables);free(s->clauses); free(s->trail); free(s->trail_level); printf("fail to allocate memory\n");
		return NULL;
	}
	s->trail_size = 0;
	s->decision_level = 0;
	s->var_inc = 1;
	s->decay_factor = 1 << 20;
	for (int i = 0; i < var_count; i++) {
		s->variables[i].value = UNASSIGNED;
		s->variables[i].activity = 0;
		s->variables[i].decision_level = -1;
		s->variables[i].pos_clauses = (Clause**)malloc(clause_count * sizeof(Clause*));
		s->variables[i].neg_clauses = (Clause**)malloc(clause_count * sizeof(Clause*));
		if (!s->variables[i].pos_clauses || !s->variables[i].neg_clauses) {
			free(s->variables[i].pos_clauses);
			free(s->variables[i].neg_clauses);
			for (int j = 0; j < i; j++) {
				free(s->variables[j].neg_clauses);free(s->variables[j].pos_clauses);
			}
			printf("fail to allocate memory\n");
			return NULL;
		}
		s->variables[i].pos_count = 0;
		s->variables[i].neg_count = 0;
	}
	return s;
}

void solver_add_clause(Solver* s, int clause_idx, Literal* literals,int size) {
	Clause* c = &s->clauses[clause_idx];
	c->literals = (Literal*)malloc(size * sizeof(Literal));
	if (c->literals == NULL) {
		printf("fail to allocate memory\n"); return;
	}
	memcpy(c->literals, literals, size * sizeof(Literal));
	c->size = size;
	c->state = UNRESOLVED;
	c->watch = 0;
	c->watch2 = size > 1 ? 1 : 0;
	for (int i = 0; i < size; i++) {
		Literal lit = literals[i];
		s->variables[lit.var].activity += 1;
		if (lit.neg)s->variables[lit.var].neg_clauses[s->variables[lit.var].neg_count++] = c;
		else s->variables[lit.var].pos_clauses[s->variables[lit.var].pos_count++] = c;
	}
}

void decay_activities(Solver* s) {
	s->var_inc = (s->var_inc * s->decay_factor) >> 20;
}

void bump_variable(Solver* s, int var) {
	s->variables[var].activity += s->var_inc;
	if (s->variables[var].activity > (1 << 30)) {
		for (int i = 0; i < s->var_count; i++)s->variables[i].activity >>= 1;
		s->var_inc >>= 1;
	}
}

int select_variable(Solver* s) {
	int best_var = -1;
	unsigned int max_activity = 0;
	for (int i = 0; i < s->var_count; i++) {
		if (s->variables[i].value == UNASSIGNED&&
			s->variables[i].activity>max_activity) {
			max_activity = s->variables[i].activity;
			best_var = i;
		}
	}
	if (best_var == -1) {
		for (int i = 0; i < s->var_count; i++) {
			if (s->variables[i].value == UNASSIGNED)return i;
		}
	}
	return best_var;
}

bool unit_propagation(Solver* s) {
	while (s->trail_size > 0) {  //当还存在单子句时
		int var = s->trail[--s->trail_size];
		Assignment val = s->variables[var].value;  
		Clause** clause = val == TRUE ?
			s->variables[var].neg_clauses : s->variables[var].pos_clauses;
		int count = val == TRUE ?
			s->variables[var].neg_count : s->variables[var].pos_count;
		bump_variable(s, var);
		//选取真值或者假值
		for (int i = 0; i < count; i++) {
			Clause* c = clause[i];
			if (c->state == SATISFIED)continue;   //如果是已经满足了的子句则不用管
			bool found = false;
			for (int j = 0; j < c->size; j++) {
				if (j == c->watch || j == c->watch2)continue; //为监视的文字则跳过
				Literal lit = c->literals[j];	
				Assignment var_val = s->variables[lit.var].value;
				if (var_val == UNASSIGNED ||
					(var_val == TRUE && !lit.neg) ||
					(var_val == FALSE && lit.neg)) {
					if (val == TRUE && c->literals[c->watch].var == var && c->literals[c->watch].neg) {
						c->watch = j;
					}
					else if (val == TRUE && c->literals[c->watch2].var == var && c->literals[c->watch2].neg) {
						c->watch2 = j;
					}
					else if (val == FALSE && c->literals[c->watch].var == var && !c->literals[c->watch].neg) {
						c->watch = j;
					}
					else if (val == FALSE && c->literals[c->watch2].var == var && !c->literals[c->watch2].neg) {
						c->watch2 = j;
					}
					found = true; 
					break;
				}
			}
			if (!found) {
				// 检查是否为单元子句或冲突
				Literal l1 = c->literals[c->watch];
				Literal l2 = c->literals[c->watch2];
				Assignment v1 = s->variables[l1.var].value;
				Assignment v2 = s->variables[l2.var].value;

				bool s1 = (v1 == TRUE && !l1.neg) || (v1 == FALSE && l1.neg);
				bool s2 = (v2 == TRUE && !l2.neg) || (v2 == FALSE && l2.neg);

				if (s1 || s2) {
					c->state = SATISFIED;
					continue;
				}

				// 单元子句：找到未赋值的文字
				if (v1 == UNASSIGNED) {
					// 赋值并添加到传播队列
					s->variables[l1.var].value = l1.neg ? FALSE : TRUE;
					s->variables[l1.var].decision_level = s->decision_level;
					s->trail[s->trail_size++] = l1.var;
					s->trail_level[s->trail_size] = s->decision_level;
				}
				else if (v2 == UNASSIGNED) {
					s->variables[l2.var].value = l2.neg ? FALSE : TRUE;
					s->variables[l2.var].decision_level = s->decision_level;
					s->trail[s->trail_size++] = l2.var;
					s->trail_level[s->trail_size] = s->decision_level;
				}
				else {
					// 冲突
					return false;
				}
			}
		}
	}
	return true;
}

void backtrack(Solver* s, int level) {
	while (s->trail_size > 0 && s->trail_level[s->trail_size] > level) {
		int var = s->trail[--s->trail_size];
		s->variables[var].value = UNASSIGNED;
		s->variables[var].decision_level = -1;
	}
	s->decision_level = level;
}

Clause* learn_confilct_clause(Solver* s) {
	return NULL;
}

bool dpll(Solver* s) {
	if (!unit_propagation(s)) {
		if (s->decision_level == 0)return false;
		Clause* confilct_clause = learn_confilct_clause(s);
		int backtrack_level = 0;
		backtrack(s, backtrack_level);
		return dpll(s);
	}
	bool all_assigned = true;
	for (int i = 0; i < s->var_count; i++) {
		if(s->variables[i].value == UNASSIGNED) {
			all_assigned = false;
			break;
		}
	}
	if (all_assigned)return true;
	int var = select_variable(s);
	if (var == -1)return true;
	decay_activities(s);
	s->decision_level++;
	s->variables[var].value = TRUE;
	s->variables[var].decision_level = s->decision_level;
	s->trail[s->trail_size++] = var;
	s->trail_level[s->trail_size] = s->decision_level;
	if (dpll(s))return true;
	backtrack(s, s->decision_level - 1);
	s->variables[var].value = FALSE;
	s->variables[var].decision_level = s->decision_level;
	s->trail[s->trail_size++] = var;
	s->trail_level[s->trail_size] = s->decision_level;
	backtrack(s, s->decision_level - 1);
	s->variables[var].value = UNASSIGNED;
	s->decision_level--;

	return false;
}
void solver_free(Solver* s) {
	for (int i = 0; i < s->var_count; i++) {
		free(s->variables[i].pos_clauses);
		free(s->variables[i].neg_clauses);
	}
	for (int i = 0; i < s->clause_count; i++) {
		free(s->clauses[i].literals);
	}
	free(s->variables);
	free(s->clauses);
	free(s->trail);
	free(s->trail_level);
	free(s);
}
