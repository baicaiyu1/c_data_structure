/*
 * ============================================================
 * 14_expression_tree.c —— 表达式树
 * ============================================================
 *
 * 【这个文件在学什么？】
 * 表达式树是二叉树最漂亮的应用：
 *   - 叶子结点放【操作数】
 *   - 内部结点放【运算符】
 *   - 三种遍历恰好对应三种表达式！
 *
 *      先序遍历 → 前缀表达式（波兰表达式）
 *      中序遍历 → 中缀表达式（我们平时写的）
 *      后序遍历 → 后缀表达式（逆波兰表达式）
 *
 * 这三条对应关系是 408 每年都爱考的选择题。
 *
 * 【生活比喻：算术题的"拆解图"】
 * 算 (a+b)*(c-d) 的时候，你的大脑其实在分层：
 *   先算 a+b（左小块），再算 c-d（右小块），最后把两个结果相乘。
 * 这就是一棵树：
 *
 *              *
 *            /   \
 *           +     -
 *          / \   / \
 *         a   b c   d
 *
 * 根是"最后才做的事"，叶子是"最先拿到的东西"。
 * 所以后序遍历（左右根）正好是"先算小块、最后算总"的顺序，
 * 后缀表达式能直接用栈求值，原因就在这里。
 *
 * 【本文件做的事】
 *   ① 由【后缀表达式】建表达式树（最方便，因为后缀不用考虑括号）
 *   ② 三种遍历输出三种表达式
 *   ③ 给中缀表达式加上应有的括号
 *   ④ 直接对树求值（验证结果对不对）
 *
 * 编译运行：
 *   gcc -std=c99 -Wall -Wextra 14_expression_tree.c -o 14_expression_tree.exe
 *   ./14_expression_tree.exe
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/*
 * ENode —— 表达式树结点
 *
 * data   ：如果是操作数，存数字字符（'1'~'9'）；如果是运算符，存 + - * /
 * lchild ：左子树（左操作数）
 * rchild ：右子树（右操作数）
 */
typedef struct ENode {
    char data;
    struct ENode *lchild;
    struct ENode *rchild;
} ENode;

/* ---------- 基础工具 ---------- */

ENode *NewENode(char c)
{
    ENode *p = (ENode *)malloc(sizeof(ENode));
    if (p == NULL) {
        printf("  [错误] 内存分配失败\n");
        return NULL;
    }
    p->data = c;
    p->lchild = NULL;
    p->rchild = NULL;
    return p;
}

void FreeETree(ENode *T)
{
    if (T == NULL) {
        return;
    }
    FreeETree(T->lchild);
    FreeETree(T->rchild);
    free(T);
}

/*
 * IsOperator —— 判断一个字符是不是运算符
 */
int IsOperator(char c)
{
    return (c == '+' || c == '-' || c == '*' || c == '/');
}

/* ============================================================
 * 一、由后缀表达式建树
 * ============================================================ */

/*
 * BuildFromPostfix —— 由后缀表达式建表达式树
 * 参数：post 后缀表达式字符串，如 "ab+cd-*"
 * 返回：树根；失败返回 NULL
 *
 * 【为什么用后缀建树最方便？】
 * 因为后缀表达式【不需要括号】，运算符的作用范围完全由位置决定，
 * 一个栈就能搞定。而中缀表达式要处理优先级和括号，麻烦得多。
 *
 * 【算法（用栈）】
 *   从左到右扫每个字符：
 *     a. 是操作数 → 造一个叶子结点，压栈
 *     b. 是运算符 → 从栈里弹出【两个】结点：
 *          先弹出的是【右操作数】！
 *          后弹出的是【左操作数】！
 *        造一个运算符结点，把这两个结点挂成左右孩子，再压栈
 *   扫完之后，栈里只剩一个结点，就是整棵树的根。
 *
 * 【为什么先弹出的是右操作数？】
 * 因为栈是"后进先出"。后缀表达式里，先出现的操作数在栈底，
 * 后出现的在栈顶。对于 "ab+"，先压 a 再压 b，弹出来第一个是 b。
 * 而 a 在 b 前面（左边），所以 b 是右操作数，a 是左操作数。
 * 【这是最容易写反的地方，写反了减法除法就全错】
 *
 * 【走查】post = "ab+cd-*"
 *   'a' → 压 a                       栈：[a]
 *   'b' → 压 b                       栈：[a, b]
 *   '+' → 弹 b（右），弹 a（左），造 '+'，左右挂 a、b，压栈   栈：[+]
 *   'c' → 压 c                       栈：[+, c]
 *   'd' → 压 d                       栈：[+, c, d]
 *   '-' → 弹 d（右），弹 c（左），造 '-'，压栈               栈：[+, -]
 *   '*' → 弹 -（右），弹 +（左），造 '*'，压栈               栈：[*]
 *   结束，根 = '*'
 *
 *   ＊
 *  /   \
 * +     -
 * / \   / \
 * a  b  c  d
 *   完全正确 √
 */
ENode *BuildFromPostfix(const char *post)
{
    if (post == NULL) {
        return NULL;
    }

    ENode *stack[100];
    int top = -1;

    for (int i = 0; post[i] != '\0'; i++) {
        char c = post[i];

        /* 跳过空格，方便阅读 */
        if (c == ' ') {
            continue;
        }

        if (!IsOperator(c)) {
            /* a. 操作数：造叶子，压栈 */
            ENode *leaf = NewENode(c);
            if (leaf == NULL) {
                return NULL;
            }
            if (top + 1 >= 100) {
                printf("  [错误] 栈溢出\n");
                free(leaf);
                return NULL;
            }
            stack[++top] = leaf;
        } else {
            /* b. 运算符：弹两个，挂上去 */
            if (top < 1) {
                printf("  [错误] 表达式非法：运算符 '%c' 缺少操作数\n", c);
                return NULL;
            }

            ENode *right = stack[top--];      /* 先弹出的是右操作数！ */
            ENode *left = stack[top--];       /* 后弹出的是左操作数 */

            ENode *op = NewENode(c);
            if (op == NULL) {
                return NULL;
            }
            op->lchild = left;
            op->rchild = right;

            stack[++top] = op;
        }
    }

    if (top != 0) {
        printf("  [错误] 表达式非法：栈里剩了 %d 个结点（应该只剩 1 个）\n", top + 1);
        return NULL;
    }

    return stack[0];
}

/* ============================================================
 * 二、三种遍历 → 三种表达式
 * ============================================================ */

/*
 * ToPrefix —— 先序遍历，输出前缀表达式
 * 参数：T
 * 返回：无
 *
 * 先序 = 根左右，所以运算符总是在它的操作数前面。
 * 输出：* + a b - c d
 */
void ToPrefix(ENode *T)
{
    if (T == NULL) {
        return;
    }
    printf("%c ", T->data);
    ToPrefix(T->lchild);
    ToPrefix(T->rchild);
}

/*
 * ToPostfix —— 后序遍历，输出后缀表达式
 * 参数：T
 * 返回：无
 *
 * 后序 = 左右根，运算符在操作数后面。
 * 输出：a b + c d - *
 * 这个序列可以"从左到右用栈求值"，不需要括号也不需要优先级表。
 */
void ToPostfix(ENode *T)
{
    if (T == NULL) {
        return;
    }
    ToPostfix(T->lchild);
    ToPostfix(T->rchild);
    printf("%c ", T->data);
}

/*
 * ToInfix —— 中序遍历，输出中缀表达式（带括号）
 * 参数：T、depth（当前深度，用来判断要不要加括号）
 * 返回：无
 *
 * 【难点：什么时候加括号？】
 * 朴素的中序遍历会输出 "a + b * c - d"，这就错了（优先级变了）。
 * 我们必须给"子表达式"加括号来表示它的边界。
 *
 * 【规则（本文件采用的简化规则）】
 *   只要当前结点是运算符（内部结点），就把它的左右子树用括号括起来。
 * 这样输出会变成 ((a+b)*(c-d))，括号多了点，但绝对正确。
 *
 * 【更精细的规则（考卷上要这么写）】
 *   - 如果结点是 '*' 或 '/'，而它的孩子是 '+' 或 '-'，必须加括号；
 *   - 如果结点是 '-' 或 '/'，而它的右孩子是 '+' 或 '-'，必须加括号；
 *   - 其它情况可以省掉。
 * 这个规则能让输出最简洁，但实现要传"父亲运算符"下来比较，
 * 为了让初学者看懂，本文件用"一律加括号"的版本，然后手工演示精细版。
 */
void ToInfix(ENode *T)
{
    if (T == NULL) {
        return;
    }

    int isOp = IsOperator(T->data);

    if (isOp) {
        printf("(");                 /* 子表达式开始 */
    }

    ToInfix(T->lchild);
    printf("%c", T->data);
    ToInfix(T->rchild);

    if (isOp) {
        printf(")");                 /* 子表达式结束 */
    }
}

/*
 * ToInfixSmart —— 聪明版中缀输出：该加括号才加
 * 参数：T、parentOp（父结点的运算符，根传 0）
 * 返回：无
 *
 * 【判断规则】
 *   设当前运算符为 op，父运算符为 p：
 *   ① 如果 p 是 '*' 或 '/'，而 op 是 '+' 或 '-' → 必须加括号
 *      因为 a*(b+c) 不能写成 a*b+c
 *   ② 如果 p 是 '-' 或 '/'，而 op 是 '+' 或 '-'，且当前是【右孩子】→ 必须加括号
 *      因为 a-(b+c) 不能写成 a-b+c
 *   ③ 其它情况不加
 *
 * 为了简单，本函数用"传父运算符 + 是否右孩子"的方式判断。
 */
void ToInfixSmart(ENode *T, char parentOp, int isRight)
{
    if (T == NULL) {
        return;
    }

    int needParen = 0;

    if (IsOperator(T->data) && parentOp != 0) {
        int curLow = (T->data == '+' || T->data == '-');     /* 当前是低优先级 */
        int parHigh = (parentOp == '*' || parentOp == '/');  /* 父亲是高优先级 */

        if (curLow && parHigh) {
            needParen = 1;           /* 规则 ① */
        }
        if (curLow && isRight && (parentOp == '-' || parentOp == '/')) {
            needParen = 1;           /* 规则 ② */
        }
    }

    if (needParen) {
        printf("(");
    }

    ToInfixSmart(T->lchild, T->data, 0);
    printf("%c", T->data);
    ToInfixSmart(T->rchild, T->data, 1);

    if (needParen) {
        printf(")");
    }
}

/* ============================================================
 * 三、对表达式树求值
 * ============================================================ */

/*
 * Evaluate —— 递归计算表达式树的值
 * 参数：T
 * 返回：计算结果（用 double，因为除法会有小数）
 *
 * 【递归三要素】
 *   ① 终止条件：T 是叶子（不是运算符）→ 返回它代表的数字
 *   ② 每层做什么：递归算左，递归算右，然后按运算符把两个结果算出来
 *   ③ 返回值：这棵子树的值
 *
 * 【为什么这个递归是"后序"的？】
 * 因为必须先知道左右子树的值，才能算自己。
 * 这就是"左右根"的顺序 —— 又印证了"后序 = 自底向上计算"。
 *
 * 【注意】操作数存的是字符 '1'~'9'，要转成数字：c - '0'。
 * 这是 C 语言里字符转数字的标准写法。
 */
double Evaluate(ENode *T)
{
    if (T == NULL) {
        return 0.0;
    }

    /* ① 叶子：是数字 */
    if (!IsOperator(T->data)) {
        return (double)(T->data - '0');
    }

    /* ② 内部结点：先算左右 */
    double a = Evaluate(T->lchild);
    double b = Evaluate(T->rchild);

    /* ③ 再按运算符算自己 */
    switch (T->data) {
    case '+': return a + b;
    case '-': return a - b;
    case '*': return a * b;
    case '/':
        if (b == 0.0) {
            printf("  [错误] 除数为 0\n");
            return 0.0;
        }
        return a / b;
    default:
        return 0.0;
    }
}

/* ============================================================
 * 四、打印树形
 * ============================================================ */

void PrintETree(ENode *T, int depth)
{
    if (T == NULL) {
        return;
    }
    PrintETree(T->rchild, depth + 1);
    for (int k = 0; k < depth; k++) {
        printf("    ");
    }
    printf("%c\n", T->data);
    PrintETree(T->lchild, depth + 1);
}

/* ============================================================
 * 五、测试
 * ============================================================ */
int main(void)
{
    printf("========== 表达式树 ==========\n\n");

    /* ---------- 1. 第一个例子：(1+2)*(3-4) ---------- */
    const char *post1 = "12+34-*";

    printf("【1】由后缀表达式建树\n");
    printf("    后缀表达式：%s\n", post1);
    printf("    它对应的中缀表达式是：(1+2)*(3-4)\n\n");

    ENode *t1 = BuildFromPostfix(post1);
    if (t1 == NULL) {
        return 1;
    }

    printf("    建出的树：\n");
    PrintETree(t1, 1);
    printf("\n");

    printf("    树形图：\n");
    printf("            *\n");
    printf("          /   \\\n");
    printf("         +     -\n");
    printf("        / \\   / \\\n");
    printf("       1   2 3   4\n\n");

    /* ---------- 2. 三种表达式 ---------- */
    printf("【2】三种遍历 → 三种表达式\n");
    printf("    先序（前缀）：");
    ToPrefix(t1);
    printf("\n");
    printf("    中序（中缀）：");
    ToInfix(t1);
    printf("\n");
    printf("    后序（后缀）：");
    ToPostfix(t1);
    printf("\n\n");

    printf("    中缀的『聪明版』（该加括号才加）：");
    ToInfixSmart(t1, 0, 0);
    printf("\n\n");

    /* ---------- 3. 求值 ---------- */
    printf("【3】对树求值\n");
    printf("    (1+2)*(3-4) = 3 * (-1) = -3\n");
    printf("    程序算出来 = %.2f\n\n", Evaluate(t1));

    /* ---------- 4. 第二个例子：带除法 ---------- */
    const char *post2 = "94/2*3+";
    printf("【4】第二个例子（带除法和优先级）\n");
    printf("    后缀表达式：%s\n", post2);
    printf("    它对应的中缀表达式是：9/4*2+3\n\n");

    ENode *t2 = BuildFromPostfix(post2);
    if (t2 == NULL) {
        FreeETree(t1);
        return 1;
    }

    printf("    建出的树：\n");
    PrintETree(t2, 1);
    printf("\n");

    printf("    先序（前缀）：");
    ToPrefix(t2);
    printf("\n");
    printf("    中序（中缀，傻瓜版）：");
    ToInfix(t2);
    printf("\n");
    printf("    中序（中缀，聪明版）：");
    ToInfixSmart(t2, 0, 0);
    printf("\n");
    printf("    后序（后缀）：");
    ToPostfix(t2);
    printf("\n\n");

    printf("    求值：9/4*2+3 = 2.25*2+3 = 7.5\n");
    printf("    程序算出来 = %.2f\n\n", Evaluate(t2));

    /* ---------- 5. 关键结论 ---------- */
    printf("【5】必须记住的对应关系\n");
    printf("    先序遍历 → 前缀表达式（波兰表达式），运算符在操作数【前】\n");
    printf("    中序遍历 → 中缀表达式，运算符在操作数【中间】（要自己补括号）\n");
    printf("    后序遍历 → 后缀表达式（逆波兰表达式），运算符在操作数【后】\n\n");

    printf("【6】为什么后缀表达式最好用？\n");
    printf("    ① 不需要括号：运算符的作用范围由位置唯一确定\n");
    printf("    ② 不需要优先级表：从左到右扫一遍，遇到运算符就用栈顶两个数算\n");
    printf("    ③ 天生适合计算机处理（编译器的中间表示）\n\n");

    printf("【7】由后缀建树时最容易错的地方\n");
    printf("    弹出两个结点时，【第一个弹出的是右操作数】。\n");
    printf("    写反了，减法和除法会算成 a-b 变成 b-a，结果全错。\n\n");

    FreeETree(t1);
    FreeETree(t2);
    printf("全部释放。\n");
    printf("\n========== 演示结束 ==========\n");
    return 0;
}
