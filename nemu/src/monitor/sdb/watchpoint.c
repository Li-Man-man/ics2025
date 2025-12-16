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

#include "sdb.h"

#define NR_WP 32

typedef struct watchpoint {
  int NO;
  struct watchpoint *next;

  /* TODO: Add more members if necessary */
  char expr[32];   // 存储输入的表达式
  word_t old_result; // 老的表达式计算结果
  bool valid;   // 结果比较是否有效
} WP;

static WP wp_pool[NR_WP] = {};
static WP *head = NULL, *free_ = NULL;

void init_wp_pool() {
  int i;
  for (i = 0; i < NR_WP; i ++) {
    wp_pool[i].NO = i;
    wp_pool[i].next = (i == NR_WP - 1 ? NULL : &wp_pool[i + 1]);
  }

  head = NULL;
  free_ = wp_pool;
}

/* TODO: Implement the functionality of watchpoint */

WP* new_wp(){
	/*
	理解：
	‘单向’-‘链表’，重点考虑“节点”之间的关系。
	关系就体现在“next”中	
	*/
	// new_wp()从free_链表中返回一个空闲的监视点结构
	//需要注意的是, 调用new_wp()时可能会出现没有空闲监视点结构的情况, 为了简单起见, 此时可以通过assert(0)马上终止程序. 
	if(free_==NULL)
		assert(0);

	// "透过现象看本质，传递的是‘地址’"。
	WP *p = free_;
	free_ = free_->next;
	p->next = head;
	head = p;
	return p;
}
void free_wp(WP *wp){
	// free_wp()将wp归还到free_链表中
	if (wp == NULL) return;
	if(wp == head){  // 如果wp位于链表的头部
		head = wp->next;
	}else{  // 如果wp位于链表的中间
		WP *pre = head;
		while(pre != NULL && pre->next != wp){
			pre = pre->next;
		}
		assert(pre != NULL);
		pre->next = wp->next;
	}
	wp->next = free_;
	free_ = wp;   // wp放在free_的头部
}



void set_watchpoint(char *e){
	bool success = true;	
	WP *wp = new_wp();
	strncpy(wp->expr, e, sizeof(wp->expr) - 1);
	wp->expr[sizeof(wp->expr) - 1] = '\0';

	wp->old_result = expr(e, &success);
	wp->valid = true;
	Log("刚创建时，此时表达式的值为：%d.",wp->old_result);
	printf("监视点%d设置完毕,监视位置为：%s.\n",wp->NO,wp->expr);
}


void monitor_watchpoint(){
	// 应该是看全部的监视点
	// 目前这种结构，可以识别$t0(w $t0)
	WP *p = head;
	while(p!=NULL){
		bool success = true;
		word_t new_result = expr(p->expr,&success);
		Log("此时表达式的值为：%d,表达式本身为：%s.",new_result,p->expr);
		if((new_result != p->old_result) && p->valid){
			printf("%d号监视点: 监视位置%s上的值由%x变成%x.\n", p->NO, p->expr, p->old_result, new_result);
			nemu_state.state = NEMU_STOP;
			//printf("NEMU_STOP已设置！\n");
			p->old_result = new_result;
			break;
		}
		p = p->next;
	}
}

void delet_watchpoint(int no){
	if(head ==NULL){
		printf("你还没有设置监视点!\n");
		return;
	}
	WP *p = head;
	while((p!=NULL)&&(p->NO!=no)){
		p = p->next;
	}
	// 此时p->NO==no 或 NULL
	if(p==NULL){
		printf("%d号监视点没有找到!\n", no);
		return;
	}
	free_wp(p);
	printf("已删除%d号监视点!\n", no);
}

void show_watchpoint(){
	WP *p = head;
	while(p!=NULL){
		printf("%d号监视点 监视位置为%s.\n", p->NO, p->expr);
		p = p->next;
	}
	printf("监视点打印完毕.\n");
}