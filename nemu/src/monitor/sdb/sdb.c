/***************************************************************************************
* Copyright (c) 2014-2024 Zihao Yu, Nanjing University
*
* NEMU is licensed under Mulan PSL v2.
* You can use this software according to the terms and conditions of the Mulan PSL v2.
* You may obtain a copy of Mulan PSL v2 at:
*          http://license.coscl.org.cn/MulanPSL2
*
* THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
* EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
* MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
*
* See the Mulan PSL v2 for more details.
***************************************************************************************/

#include <isa.h>
#include <cpu/cpu.h>
#include <readline/readline.h>
#include <readline/history.h>
#include "sdb.h"
#include <utils.h>


static int is_batch_mode = false;

void init_regex();
void init_wp_pool();

/* We use the `readline' library to provide more flexibility to read from stdin. */
static char* rl_gets() {
  static char *line_read = NULL;

  if (line_read) {
    free(line_read);
    line_read = NULL;
  }

  line_read = readline("(nemu) ");

  if (line_read && *line_read) {
    add_history(line_read);
  }

  return line_read;
}

static int cmd_c(char *args) {
  cpu_exec(-1);
  return 0;
}

static int cmd_si(char *args){
	int step = 1;

	if((args != NULL) && (sscanf(args,"%d",&step) == 0)){ // 输入“si”后加别的字符的情况
		printf("你输入的不是“si 数字” !\n");
		return 0;
	}

	cpu_exec(step); // NULL的情况与正常情况；只输入si;si+数字
	return 0;
}
static int cmd_q(char *args) {
	nemu_state.state = NEMU_QUIT;
	return -1;
}
void isa_reg_display();
void show_watchpoint();
static int cmd_info(char *args){
	// info r
	char info;
	char info_r = 'r';
	char info_w = 'w';

	if(args == NULL){
		printf("你输入的是“info” !\n");
		return 0;
	}

	if (sscanf(args, "%c", &info) == 0){ 
		printf("你输入的不是“info r/x”\n");
		return 0;
	}

	if(info == info_r){ isa_reg_display();}
	if(info == info_w){show_watchpoint();}
	return 0;
}

word_t vaddr_read(vaddr_t addr, int len);
static int cmd_x(char *args){
	int num = 0;
	int addr = 0;
	
	if(sscanf(args, "%d %x", &num, &addr)==2){
		for(int i=0;i<num;i++){
			printf("0x%x : 0x%08x\n", addr + i * 4, vaddr_read(addr + i * 4, 4));
		}
	}
	return 0;
}

word_t expr(char *e, bool *success);
void expr_test(){
	FILE *fp = fopen("/home/lhb/ics2025/nemu/tools/gen-expr/input", "r");
	if(fp == NULL){
		printf("不能打开文件！\n");
		assert('0');
	}

	// 打开日志输出文件，使用 "w" 模式会覆盖原有内容
    FILE *fp_log = fopen("/home/lhb/ics2025/nemu/tools/gen-expr/expr_log", "w"); 
    if(fp_log == NULL){
        printf("不能创建或打开日志文件 'expr_log'！\n");
		assert('0');
    }

	char input_arr[65536];

	while(fgets(input_arr, sizeof(input_arr), fp)!= NULL){ 
		input_arr[strcspn(input_arr, "\n")] = '\0'; // 去掉最后的“\n”换行符
		char *space_pos = strchr(input_arr, ' ');
		if (space_pos == NULL) {
			// 如果没有找到空格，说明这一行格式不正确
			printf("格式错误：行内没有空格 - %s\n", input_arr);
			continue; // 跳过当前行，继续处理下一行
		}
		*space_pos = '\0';              // 先把第一个空格的位置弄成结束字符'\0'
		char *expected_arr = input_arr; // 然后将input_arr数组直接赋值给expected_arr数组
		char *expr_arr = space_pos + 1; // expr_arr数组可以直接指到空格加1的位置（input_arr数组中）
		//printf("需要解析的表达式是: %s\n", expr_arr);
		bool success = true;
		unsigned actual_result = expr(expr_arr, &success);

		if (!success) {
			printf("计算失败：表达式无效 - %s\n", expr_arr);
			continue; // 跳过当前行
		}

		unsigned expected_result;
		// 尝试将字符串 expected_str 按照 %u 格式转换为整数，并存储到 expected_result 中
		if (sscanf(expected_arr, "%u", &expected_result) != 1) {
			printf("格式错误：预期结果不是有效数字 - %s\n", expected_arr);
			continue; // 跳过当前行
		}
		
		// 进行比较
		if (actual_result == expected_result) {
			fprintf(fp_log,"Right!\n");
		} else {
			fprintf(fp_log,"Error! 预期: %u, 实际: %u, 表达式: %s\n", expected_result, actual_result, expr_arr);
		}
	}

	fclose(fp); // 关闭输入文件
    fclose(fp_log); // 关闭日志文件
}

static int cmd_test(char *args){
	char info;
	char info_s = 's';
	char info_i = 'i';
	char expr_info[1024];

	int ret = sscanf(args, "%c %[^\n]", &info, expr_info);
	if(ret == 0 ){
		printf("错误：识别失败！\n");
		return 0;
	}
	if(ret ==1){
		if(info==info_i){
			expr_test();
		}else{
			printf("错误：应该是 test i\n");
		}
	}
	else if(ret ==2){
		if(info == info_s){
			bool success = true;
			unsigned result;
			result = expr(expr_info, &success);
			printf("表达式的结果为 %u.\n", result);
		}
	}
	return 0;
}


static int cmd_p(char *args){
	// 格式：p $eax + 1 
	// 有两种情况：直接运算(1+2),取出寄存器中的数再运算（$ra+1）
	word_t ret;
	bool success = true;
	ret = expr(args, &success);
	printf("表达式的十进制结果为：%d,\n十六进制的结果为：0x%x,\n您输入的字符串为：%s!\n", ret,ret,args);
	return 0;
}

// 监视点的作用是：当值变化时通知我（以中断的形式）
// 当表达式EXPR的值发生变化时, 暂停程序执行

void set_watchpoint(char *e);
static int cmd_w(char *args){
	if(args ==NULL){
		printf("不能只输入w,应该加上表达式！\n");
	}
	set_watchpoint(args);
	return 0;
}
void delet_watchpoint(int no);
static int cmd_d(char *args){
	int no = 0;
	if(sscanf(args, "%d", &no)==1){
		delet_watchpoint(no);
	}
	return 0;
}

static int cmd_help(char *args);

static struct {
  const char *name;
  const char *description;
  int (*handler) (char *);
} cmd_table [] = {
  { "help", "Display information about all supported commands", cmd_help },
  { "c", "Continue the execution of the program", cmd_c },
  { "q", "Exit NEMU", cmd_q },
  { "si","Execute the NEMU by step",cmd_si},
  { "info","Print the regs",cmd_info},
  { "x", "Print the memory",cmd_x},
  {"test", "Test the program of expr",cmd_test},
  {"p","Alu and Print the expr",cmd_p},
  {"w","Set the watchpoints",cmd_w},
  {"d","Delet the watchpoint",cmd_d},
  /* TODO: Add more commands */

};

#define NR_CMD ARRLEN(cmd_table)

static int cmd_help(char *args) {
  /* extract the first argument */
  char *arg = strtok(NULL, " ");
  int i;

  if (arg == NULL) {
    /* no argument given */
    for (i = 0; i < NR_CMD; i ++) {
      printf("%s - %s\n", cmd_table[i].name, cmd_table[i].description);
    }
  }
  else {
    for (i = 0; i < NR_CMD; i ++) {
      if (strcmp(arg, cmd_table[i].name) == 0) {
        printf("%s - %s\n", cmd_table[i].name, cmd_table[i].description);
        return 0;
      }
    }
    printf("Unknown command '%s'\n", arg);
  }
  return 0;
}

void sdb_set_batch_mode() {
  is_batch_mode = true;
}

void sdb_mainloop() {
  if (is_batch_mode) {
    cmd_c(NULL);
    return;
  }

  for (char *str; (str = rl_gets()) != NULL; ) {
    char *str_end = str + strlen(str);

    /* extract the first token as the command */
    char *cmd = strtok(str, " ");
    if (cmd == NULL) { continue; }

    /* treat the remaining string as the arguments,
     * which may need further parsing
     */
    char *args = cmd + strlen(cmd) + 1;
    if (args >= str_end) {
      args = NULL;
    }

#ifdef CONFIG_DEVICE
    extern void sdl_clear_event_queue();
    sdl_clear_event_queue();
#endif

    int i;
    for (i = 0; i < NR_CMD; i ++) {
      if (strcmp(cmd, cmd_table[i].name) == 0) {
		// 三个作用：1、传递命令行第二个之后的参数 2、执行对应的函数 3、返回值＜0退出循环
        if (cmd_table[i].handler(args) < 0) { return; } 
        break;           
      }
    }

    if (i == NR_CMD) { printf("Unknown command '%s'\n", cmd); }
  }
}

void init_sdb() {
  /* Compile the regular expressions. */
  init_regex();

  /* Initialize the watchpoint pool. */
  init_wp_pool();
}
