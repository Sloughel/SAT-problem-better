#include"stu.h"
int get_num_from_file(FILE* fp,int* sign) {
	char ch; int num = 0; *sign = 1;
	while ((ch = fgetc(fp)) < '0' || ch > '9')if (ch == '-') *sign = -1;
	while (ch <= '9' && ch >= '0') {
		num = num * 10 + ch - '0';
		ch = fgetc(fp);
	}
	ungetc(ch, fp);
	return num;
}
Literal* get_clause_set(FILE *fp,int *size) {
	int max_size = 10;
	Literal* literal = (Literal*)malloc(sizeof(Literal) * max_size);
	if (literal == NULL) { printf("fail to allocate memory\n"); return NULL; }
	int temp_num; int sign = 1; *size = 0;
	while ((temp_num = get_num_from_file(fp,&sign)) != 0) {
		literal[*size].var = temp_num-1;
		literal[(*size)++].neg = sign == 1 ? true : false;
		if (*size >= max_size) {
			max_size += 10;
			Literal *new_literal=(Literal*)realloc(literal, max_size*(sizeof(Literal)));
			if (new_literal == NULL) {
				printf("fail to reallocate memory\n"); free(literal);
				return NULL;
			}
			literal = new_literal;
		}
	}
	return literal;
}
void read_variables_and_clauses_from_file(int* variable_number, int* clause_number, FILE* fp) {
	char ch;
	while ((ch = fgetc(fp)) == 'c')while (ch != '\n' && ch != EOF)ch = fgetc(fp);//skip the previous parts
	ungetc(ch, fp);
	int sign = 1;
	if ((ch = fgetc(fp)) == 'p')printf("find the 'p'\n");
	*variable_number = get_num_from_file(fp,&sign)*sign; *clause_number = get_num_from_file(fp,&sign)*sign;
	printf("读取到变量数: %d, 子句数: %d\n", *variable_number, *clause_number);
}
