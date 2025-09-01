#include "stu.h"

// 全局统计变量

extern int conflict_count = 0;
extern int learned_clause_count = 0;
// 重置统计信息
void reset_statistics() {
    conflict_count = 0;
    learned_clause_count = 0;
}

// 测试函数，比较原始DPLL和带VSIDS的DPLL性能
void test_solver_performance(const char* filename) {
   
    reset_statistics();

    int variable_number, clause_number;
    FILE* fp;
    errno_t err = fopen_s(&fp, filename, "r");
    if (err!=0) {
        printf("无法打开文件: %s\n", filename);
        return;
    }

    // 读取变量数和子句数
    read_variables_and_clauses_from_file(&variable_number, &clause_number, fp);
    int size = 0; Literal* literal; Solver* s; 
    s=solver_init(variable_number, clause_number);
    for (int clause_idx = 0; clause_idx < clause_number; clause_idx++) {
        literal = get_clause_set(fp, &size);
        solver_add_clause(s, clause_idx, literal, size);
        free(literal);
    }
   

    // 测试带VSIDS的DPLL
    clock_t start = clock();
    int result = dpll(s);
    clock_t end = clock();

    // 输出结果
    printf("文件: %s\n", filename);
    printf("变量数: %d, 子句数: %d\n", variable_number, clause_number);
    printf("求解结果: %s\n", result == 1 ? "可满足" : (result == 0 ? "不可满足" : "错误"));
    printf("求解时间: %.4f 毫秒\n", (double)(end - start) / CLOCKS_PER_SEC*1000);
    printf("冲突次数: %d\n", conflict_count);
    printf("学习子句数: %d\n\n", learned_clause_count);

   
    solver_free(s);
}

int main() {
   
    test_solver_performance("ais10.cnf");
    test_solver_performance("sud00009.cnf");
    test_solver_performance("ec-vda_gr_rcs_w9.shuffled-6498.cnf");
    return 0;
}