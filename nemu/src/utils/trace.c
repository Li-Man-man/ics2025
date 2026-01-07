#include <stdbool.h>
#include <string.h>
#include <stdio.h>

// 黑匣子——环形缓冲区
#define IRING_SIZE 16
#define MAX_INSTR_LEN 128

typedef struct{
	char log[IRING_SIZE][MAX_INSTR_LEN];  // 二维数组，存16条字符串
	int p_current; // 指针，指向当前“下一个要写入的位置”
	bool is_full;  // 标志，用于标记缓冲区是否满了
} IRingBuf;

IRingBuf iring;

void init_iringbuf(){  // 初始化
	iring.p_current = 0;
	iring.is_full = false;
}

void write_iringbuf(char *instr_string){
	// 边界检查
	if(instr_string == NULL)  return;

	// 将instr_string 复制到 iring.log[iring.p_current]中
	strncpy(iring.log[iring.p_current], instr_string, MAX_INSTR_LEN - 1);
	iring.log[iring.p_current][MAX_INSTR_LEN - 1] = '\0';

	// 更新p_current指针
	if(iring.p_current == IRING_SIZE -1){
		iring.p_current = 0;
		iring.is_full = true;
	}else{
		iring.p_current += 1;
	}

}

void print_iringbuf(){
	printf("=== Instruction Ring Buffer Record ===\n");

	int n_print;     //打印多少条
	int start_index; //从哪里开始打印

	if(!iring.is_full){ // 如果缓冲区没满
		n_print = iring.p_current;
		start_index = 0;
	}else{  // 缓冲区满了
		n_print = IRING_SIZE;   // 打印条数就是缓冲区容量
		start_index = iring.p_current; // 开始的地方就是下一个要写的位置，也就是p_current
	}

	for(int i = 0; i < n_print;i++){
		int actual_index = (start_index + i) % IRING_SIZE; // 加一个编号，起点为start_index 的取模运算

		char *note = (i == n_print - 1) ? "Error---> " : "          "; // 加个指示箭头
		printf("%s[%2d] %s\n",note, i, iring.log[actual_index]);
	}
}


// mtrace 
