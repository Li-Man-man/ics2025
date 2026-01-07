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
#include "local-include/reg.h"

const char *regs[] = { // 寄存器的“名字表”
  "$0", "ra", "sp", "gp", "tp", "t0", "t1", "t2",
  "s0", "s1", "a0", "a1", "a2", "a3", "a4", "a5",
  "a6", "a7", "s2", "s3", "s4", "s5", "s6", "s7",
  "s8", "s9", "s10", "s11", "t3", "t4", "t5", "t6"
};

void isa_reg_display() {
	printf(ANSI_FMT("================= Registers Status =================\n", ANSI_FG_YELLOW));
	for (int i = 0; i < 32; i++) {
		// %-3s：左对齐3个字符宽  \t：制表符
		printf("%-3s: " FMT_WORD "   ", reg_name(i), cpu.gpr[i]);
		
		// 实现四个一排，不那么难看
		if ((i + 1) % 4 == 0) {
            printf("\n");
        }
	}
	printf("PC : " FMT_WORD "\n", cpu.pc);
	printf(ANSI_FMT("====================================================\n", ANSI_FG_YELLOW));
}

word_t isa_reg_str2val(const char *s, bool *success) {
	int num = sizeof(regs) / sizeof(regs[0]);
	for (int i = 0; i < num; i++){
		if(strcmp(s,reg_name(i)) == 0){
			*success = true;
			//Log("寄存器%s的值为0x%x!", reg_name(i), gpr(i));
			return gpr(i);
		}
	}
	if((strcmp(s,"pc") == 0) || (strcmp(s,"PC") == 0)){  // 识别PC以及pc的值
		*success = true;
		Log("此时PC的值为0x%x!", cpu.pc);
		return cpu.pc;
	}
	//Log("您输入的寄存器字符串为%s!\n", s);
	*success = false;
	return 0;
}
