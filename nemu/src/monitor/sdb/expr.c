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

/* We use the POSIX regex functions to process regular expressions.
 * Type 'man regex' for more information about POSIX regex functions.
 */
#include <regex.h>

enum {
  TK_NOTYPE = 256, TK_EQ,
  /* TODO: Add more token types */
	TK_DNUM,TK_LEFT,TK_RIGHT,
	TK_NEG,
};

static struct rule {
  const char *regex;
  int token_type;
} rules[] = {

  /* TODO: Add more rules.
   * Pay attention to the precedence level of different rules.
   */

  {" +", TK_NOTYPE},    // spaces
  {"\\+", '+'},         // plus    第一个\是C语言转义，第二个\是正则表达式转义
  {"==", TK_EQ},        // equal
  {"\\-",'-'},            // 减
  {"\\*",'*'},            // 乘
  {"\\/",'/'},            // 除
  {"[0-9]+",TK_DNUM},   // 十进制数字
  {"\\(",TK_LEFT},      // 左括号
  {"\\)",TK_RIGHT},     // 右括号
};

#define NR_REGEX ARRLEN(rules)

static regex_t re[NR_REGEX] = {};

/* Rules are used for many times.
 * Therefore we compile them only once before any usage.
 */
void init_regex() {
  int i;
  char error_msg[128];
  int ret;

  for (i = 0; i < NR_REGEX; i ++) {
    ret = regcomp(&re[i], rules[i].regex, REG_EXTENDED);
    if (ret != 0) {
      regerror(ret, &re[i], error_msg, 128);
      panic("regex compilation failed: %s\n%s", error_msg, rules[i].regex);
    }
  }
}

typedef struct token {
  int type;
  char str[65536];
} Token;

static Token tokens[1000] __attribute__((used)) = {};
static int nr_token __attribute__((used))  = 0;

static bool make_token(char *e) {
  int position = 0;
  int i;
  regmatch_t pmatch;

  nr_token = 0;

  while (e[position] != '\0') {
    /* Try all rules one by one. */
    for (i = 0; i < NR_REGEX; i ++) {
      if (regexec(&re[i], e + position, 1, &pmatch, 0) == 0 && pmatch.rm_so == 0) {
        char *substr_start = e + position;
        int substr_len = pmatch.rm_eo;

        Log("match rules[%d] = \"%s\" at position %d with len %d: %.*s",
            i, rules[i].regex, position, substr_len, substr_len, substr_start);

        position += substr_len;

        /* TODO: Now a new token is recognized with rules[i]. Add codes
         * to record the token in the array `tokens'. For certain types
         * of tokens, some extra actions should be performed.
         */

        switch (rules[i].token_type) {
			case '+':
				tokens[nr_token].type = '+';
				nr_token++;
				//Log("'+'添加完毕!\n");	
				break;
			case '-':
				if(nr_token==0){
					tokens[nr_token].type = TK_NEG;
				}else{
					if(tokens[nr_token-1].type == '+' || tokens[nr_token-1].type == '-' ||
						tokens[nr_token-1].type == '*' || tokens[nr_token-1].type == '/' ||
						tokens[nr_token-1].type == '(' || tokens[nr_token-1].type == TK_EQ){
						 tokens[nr_token].type = TK_NEG;
					 }else{
						 tokens[nr_token].type = '-';
					 }
				}
				
				nr_token++;
				//Log("'-'添加完毕!\n");
				break;
			case '*':
				tokens[nr_token].type = '*';
				nr_token++;
				//Log("'*'添加完毕！\n");
				break;
			case '/':
				tokens[nr_token].type = '/';
				nr_token++;
				//Log("'/'添加完毕！\n");
				break;
			case TK_DNUM:
				tokens[nr_token].type = TK_DNUM;
				strncpy(tokens[nr_token].str, substr_start, substr_len);
				tokens[nr_token].str[substr_len] = '\0';
				nr_token++;
				//Log("'数字'添加完毕！\n");
				break;
			case TK_LEFT:
				tokens[nr_token].type = TK_LEFT;
				nr_token++;
				//Log("'('添加完毕！\n");
				break;
			case TK_RIGHT:
				tokens[nr_token].type = TK_RIGHT;
				nr_token++;
				//Log("')'添加完毕！\n");
				break;
			case TK_EQ:
				tokens[nr_token].type = TK_EQ;
				nr_token++;
				//Log("'空格'添加完毕！\n");
				break;
			case TK_NOTYPE:
				break;
			default:
				Log("还没有实现呢！\n");
				// TODO();
			}

        break;
      }
    }

    if (i == NR_REGEX) {
      printf("no match at position %d\n%s\n%*.s^\n", position, e, position, "");
      return false;
    }
  }

  return true;
}



bool check_parentheses(int left,int right){
	/*
	1、去掉最外层的括号，左括号+有括号
	2、定义一个数字，当遇到左括号+1，遇到右括号-1，一旦小于零，返回false
	*/
	if ((tokens[left].type != TK_LEFT) || (tokens[right].type != TK_RIGHT))	{
		return false;
	}
	int num = 0;
	for (int i = (left+1); i <= (right-1); i++){
		if (tokens[i].type == TK_LEFT){
			num = num + 1;
		}
		if(tokens[i].type == TK_RIGHT){
			num = num - 1;
		}
		if(num < 0){
			return false;
		}
	  }
	return num == 0;
}

int op_order(int type){
	switch (type) {
		case '+':
		case '-':
			return 1;
		case '*':
		case '/':
			return 2;
		default:
			return 999;
	}
}

int find_mainop(int left,int right){
	// how to know the order ?
	int op_position = -1;
	int min_op = 998;
	int have = 0;

	for (int i = left; i <= right; i++){
		if (tokens[i].type == TK_LEFT){
			have = have + 1;
		}
		if(tokens[i].type == TK_RIGHT){
			have = have - 1;
		}
		if (have == 0){
			int current_op = op_order(tokens[i].type);
			if (current_op <= min_op){
				min_op = current_op;
				op_position = i;
			}
		}
	}
	//printf("找到的主运算符为：在位置%d的%d.\n", op_position, min_op);
	return op_position;
}

word_t eval(int p, int q){
	//printf("eval函数开始! \n");
	if (p > q)	{
		printf("p的值是%d,q的值是%d\n", p, q);
		printf("这是一个错误的表达式！\n");
		return 0;
	}
	else if (p == q){
		/* Single token.
		 * For now this token should be a number.
		 * Return the value of the number.
		 */
		// return e;
		return (word_t)atoi(tokens[p].str);
	}
	else if (check_parentheses(p, q) == true){
		/* The expression is surrounded by a matched pair of parentheses.
		 * If that is the case, just throw away the parentheses.
		 */
		return eval(p + 1, q - 1);
	}
	else {
		//printf("还没实现\n");
		int op = find_mainop(p,q);
		if(op == -1){
			if(tokens[p].type == TK_NEG){
				word_t val = eval(p + 1, q);
				return 0 - val;

				printf("错误：此时的子表达式为： %d to %d\n", p, q);
			}
		}
		word_t val1 = eval(p, op - 1);
		word_t val2= eval(op + 1, q);

		switch (tokens[op].type){
			case '+':
		  	  //Log("计算结果为：%d! \n",val1 + val2);
				return val1 + val2;
				break;
			case '-':
				//Log("计算结果为：%d! \n",val1 - val2);
				return val1 - val2;
				break;
			case '*':
				//Log("计算结果为：%d! \n",val1 * val2);
				return val1 * val2;
				break;
			case '/':
				//Log("计算结果为：%d! \n",val1 / val2);
				return val1 / val2;
				break;
			default:
				// 输入错误
				assert(0);
		}
	}
}

word_t expr(char *e, bool *success) {
  if (!make_token(e)) {
    *success = false;
    return 0;
  }

  /* TODO: Insert codes to evaluate the expression. */
  int p = 0;
  int q = nr_token - 1;


  return eval(p, q);
}
