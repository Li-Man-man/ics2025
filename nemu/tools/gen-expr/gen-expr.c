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

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <assert.h>
#include <string.h>

// this should be enough
static char buf[65536] = {};
static char code_buf[65536 + 128] = {}; // a little larger than `buf`
static char *code_format =
"#include <stdio.h>\n"
"int main() { "
"  unsigned result = %s; "
"  printf(\"%%u\", result); "
"  return 0; "
"}";

static int pos = 0; // 指示buf的位置

uint32_t choose(uint32_t n){
	// rand()会生成从零到几亿的随机数，求余。
	// 求余操作就会生成一个不大于余数的值
	return rand() % n;
}

static void gen_num(){
	uint32_t num = rand() % 9 + 1; //生成1-9的数字
	// sprintf第一位应该是一个地址（&buf[pos]），而不是一个地址的内容（buf[pos]）
	int write = sprintf(&buf[pos], "%d", num); // sprintf返回写入了多少字符，不包括'\0'
	pos = pos + write;
	buf[pos] = '\0';
}

static void gen(char c){
	buf[pos] = c;
	pos = pos + 1;
	buf[pos] = '\0'; // 表明在这里这个字符结束： _'c'_ _'\0'_
}

static void gen_rand_op(){
	uint32_t num = rand() % 4;
	
	switch (num){
		case 0:	gen('-'); break;
		case 1:	gen('*'); break;
		case 2: gen('/'); break;
		default: gen('+'); 	break;
	}
}


static void gen_rand_expr() {
	// buf[0] = '\0';
	if(pos > 50){
		gen_num();
		return;
	}
	switch (choose(5))	{
  		case 0:  gen_num(); break;
  		case 1:  gen('('); gen_rand_expr(); gen(')'); break;
		case 2:  gen(' '); gen_rand_expr(); break;
		case 3:  gen_rand_expr(); gen(' '); break;
  		default: gen_rand_expr(); gen_rand_op(); gen_rand_expr(); break;
  }
}

int main(int argc, char *argv[]) {
  int seed = time(0);
  srand(seed);
  int loop = 1;
  if (argc > 1) {
    sscanf(argv[1], "%d", &loop);
  }
  int i;
  for (i = 0; i < loop; i ++) {
	pos = 0;                    // 重置位置
  	memset(buf, 0, sizeof(buf)); // 清空缓冲区

	gen_rand_expr();

    sprintf(code_buf, code_format, buf);

    FILE *fp = fopen("/tmp/.code.c", "w");
    assert(fp != NULL);
    fputs(code_buf, fp);
    fclose(fp);

    int ret = system("gcc /tmp/.code.c -o /tmp/.expr -Werror"); //-Werror将警告变成error
    if (ret != 0) continue; // 这里就直接将错误拦截下来了，相当于过滤掉了

    fp = popen("/tmp/.expr", "r");
    assert(fp != NULL);

    int result;
    ret = fscanf(fp, "%d", &result);
    pclose(fp);

	printf("%u %s\n", result, buf);
  }
  return 0;
}
