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
#include <cpu/difftest.h>
#include "../local-include/reg.h"

bool isa_difftest_checkregs(CPU_state *ref_r, vaddr_t pc) {
	// ref_r: 标准答案，Spike寄存器的状态
	// pc： 标准答案的pc

	// pc: 执行指令前的PC
	// cpu.pc: NEMU执行指令 后 的PC
	// ref_r->pc: Ref执行指令 后 的PC

	// 1、检查PC指针
	if(cpu.pc!=ref_r->pc){
		Log(ANSI_FMT("Difftest error: PC mismatch!", ANSI_FG_RED));
		Log("Error occurred at instruction PC = " FMT_WORD, pc);
		Log("  Ref Next PC = " FMT_WORD " (Expected)", ref_r->pc);
        Log("  NEMU Next PC= " FMT_WORD " (Actual)",   cpu.pc);
		return false;
	}
	
	// 2、检查32个通用寄存器
	for (int i = 0; i < 32;i++){
		if (i == 0) continue; // 不检查0号寄存器
		if(cpu.gpr[i] != ref_r->gpr[i]){
			Log(ANSI_FMT("Difftest error: Reg mismatch!", ANSI_FG_RED));
            Log("Error occurred at instruction PC = " FMT_WORD, pc);
			
			Log("Difftest error at reg %s:", reg_name(i));
			Log("  NEMU val = " FMT_WORD, cpu.gpr[i]);
            Log("  Ref  val = " FMT_WORD, ref_r->gpr[i]);
			return false;
		}
	}
		return true;
}

void isa_difftest_attach() {
	// 1、同步PC
	// 把 NEMU 的 pc 告诉 Ref
	ref_difftest_memcpy(DIFFTEST_TO_REF, &cpu.pc, sizeof(cpu.pc), false);

	// 2、同步寄存器
	// 把 NEMU 的32个通用寄存器告诉Ref
	ref_difftest_regcpy(&cpu, DIFFTEST_TO_REF);
}
