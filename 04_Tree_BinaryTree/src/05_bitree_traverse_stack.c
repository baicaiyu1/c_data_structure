/*
 * ============================================================
 * 05_bitree_traverse_stack.c —— 二叉树的非递归遍历（自己实现栈）
 * ============================================================
 *
 * 【这个文件在学什么？】
 * 同一个遍历，不用递归，用【栈】也能做。
 * 408 里"非递归遍历"考得非常频繁（选择题、算法题都爱考），
 * 而且这是理解"递归的本质就是栈"的最好材料。
 *
 * 【为什么要学非递归？】
 *   ① 递归函数调用有开销（每次调用都要压栈、保存现场）；
 *   ② 递归深度受栈空间限制，树很深时会爆栈；
 *   ③ 考试就爱考"用栈实现中序遍历"的代码填空。
 *
 * 【核心比喻：一摞盘子】
 * 递归为什么能"回来"？因为系统在背后偷偷帮你压了一个"调用栈"。
 * 现在我们自己拿一摞盘子（数组模拟栈）来干这件事：
 *   - 走过一个结点，就把它的地址写在纸条上，压到盘子堆顶；
 *   - 需要回头的时候，从盘子堆顶拿一张纸条，就是"上一次走到哪了"。
 *
 * 【栈的三件套】
 *   push(x)  ：把 x 放到堆顶
 *   pop()    ：把堆顶拿走并返回
 *   top()    ：看一眼堆顶（不拿走）
 * 数组实现：用一个 top 变量记录"堆顶在哪个下标"。
 *   - 空栈：top == -1
 *   - 压入：stack[++top] = x
 *   - 弹出：return stack[top--]
 *   - 取顶：return stack[top]
 *
 * 【三种非递归遍历的核心思路】
 *   先序：走到一个结点就【立刻访问】，然后压栈，往左走；
 *         走不动了就弹栈，转向它的右子树。
 *   中序：走到一个结点【先不访问】，压栈，往左走；
 *         走不动了弹栈，这时才访问，然后转向右子树。
 *         —— 和先序只差"访问"的位置！
 *   后序：最麻烦。弹栈时不能马上访问，因为可能还要先去右子树。
 *         需要记录"上一个访问过的结点"，判断右子树是否已经处理完。
 *
 * 【本文件用的树】
 *              A
 *            /   \
 *           B     C
 *          / \   / \
 *         D   E F   G
 *            /
 *           H
 *
 * 编译运行：
 *   gcc -std=c99 -Wall -Wextra 05_bitree_traverse_stack.c -o 05_bitree_traverse_stack.exe
 *   ./05_bitree_traverse_stack.exe
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>

#define STACK_MAX 100        /* 栈的容量：树最多 100 层深 */

typedef struct BTNode {
    char data;
    struct BTNode *lchild;
    struct BTNode *rchild;
} BTNode;

/* ============================================================
 * 一、手写一个"存结点指针"的栈
 * ============================================================
 * 为什么栈里存的是 BTNode*（指针）而不是 BTNode（结构体本身）？
 *   ① 结构体拷贝一份没有意义，我们只需要"找到"那个结点；
 *   ② 指针只有 8 字节，结构体更大，拷贝更慢；
 *   ③ 我们后面要访问 p->lchild，必须拿到原结点。
 */

typedef struct {
    BTNode *data[STACK_MAX];     /* 装指针的数组 */
    int top;                     /* 栈顶下标，-1 表示空栈 */
} Stack;

/* 初始化：把 top 设成 -1，表示一个元素都没有 */
void InitStack(Stack *S)
{
    S->top = -1;
}

/* 判空：top == -1 就是空 */
int StackEmpty(const Stack *S)
{
    return S->top == -1;
}

/* 判满：top 已经顶到最后一个下标，再加就数组越界了 */
int StackFull(const Stack *S)
{
    return S->top == STACK_MAX - 1;
}

/*
 * Push —— 压栈
 * 参数：S、要压入的结点指针 x
 * 返回：1 成功，0 失败（栈满了）
 *
 * 【顺序很重要】先 ++top 再赋值。
 * 因为 top 指向"当前栈顶元素"，新元素要放在它上面一格。
 */
int Push(Stack *S, BTNode *x)
{
    if (StackFull(S)) {
        return 0;
    }
    S->top++;                    /* 堆顶抬高一层 */
    S->data[S->top] = x;         /* 把纸条放上去 */
    return 1;
}

/*
 * Pop —— 弹栈
 * 参数：S、out 用来带回弹出的元素
 * 返回：1 成功，0 失败（栈空）
 *
 * 【顺序】先取值，再 --top。
 * 如果先 --top 再取值，取到的就是下面那个元素了，全错。
 */
int Pop(Stack *S, BTNode **out)
{
    if (StackEmpty(S)) {
        return 0;
    }
    *out = S->data[S->top];      /* 取出堆顶 */
    S->top--;                    /* 堆顶降一层 */
    return 1;
}

/*
 * GetTop —— 只看不拿
 * 参数：S
 * 返回：栈顶元素；空栈返回 NULL
 */
BTNode *GetTop(const Stack *S)
{
    if (StackEmpty(S)) {
        return NULL;
    }
    return S->data[S->top];
}

/* ============================================================
 * 二、建树辅助
 * ============================================================ */

BTNode *NewNode(char c)
{
    BTNode *p = (BTNode *)malloc(sizeof(BTNode));
    if (p == NULL) {
        printf("  [错误] 内存分配失败\n");
        return NULL;
    }
    p->data = c;
    p->lchild = NULL;
    p->rchild = NULL;
    return p;
}

BTNode *BuildDemoTree(void)
{
    BTNode *A = NewNode('A');
    BTNode *B = NewNode('B');
    BTNode *C = NewNode('C');
    BTNode *D = NewNode('D');
    BTNode *E = NewNode('E');
    BTNode *F = NewNode('F');
    BTNode *G = NewNode('G');
    BTNode *H = NewNode('H');

    if (!A || !B || !C || !D || !E || !F || !G || !H) {
        printf("  [错误] 建树失败\n");
        return NULL;
    }
    A->lchild = B;  A->rchild = C;
    B->lchild = D;  B->rchild = E;
    C->lchild = F;  C->rchild = G;
    E->lchild = H;
    return A;
}

void FreeBT(BTNode *T)
{
    if (T == NULL) {
        return;
    }
    FreeBT(T->lchild);
    FreeBT(T->rchild);
    free(T);
}

/* ============================================================
 * 三、三种非递归遍历
 * ============================================================ */

/*
 * PreOrderStack —— 非递归先序遍历
 * 参数：T
 * 返回：无
 *
 * 【算法骨架（背下来）】
 *   p = T;  栈清空;
 *   while (p != NULL || 栈不空) {
 *       if (p != NULL) {
 *           访问 p;            ← 先序：一遇到就访问
 *           压栈 p;            ← 记住"回去的时候要从 p 的右边走"
 *           p = p->lchild;     ← 一路向左
 *       } else {
 *           p = 弹栈;          ← 左边走完了，回头
 *           p = p->rchild;     ← 改走右边
 *       }
 *   }
 *
 * 【为什么"压栈的是 p 而不是 p->rchild"？】
 * 压 p 是为了以后能从 p 找到 p->rchild。栈里存的是"待办事项"：
 * "这个结点的左子树我处理过了，回头记得去它的右子树"。
 *
 * 【走查第一个结点】p=A，访问 A，压 A，p=B；
 * p=B，访问 B，压 B，p=D；
 * p=D，访问 D，压 D，p=NULL；
 * p 为空 → 弹 D，p = D->rchild = NULL；
 * p 为空 → 弹 B，p = B->rchild = E；
 * p=E，访问 E，压 E，p=H；…… 输出 A B D E H C F G √
 *
 * 【复杂度】每个结点进栈一次、出栈一次 → O(n)；栈深最多为树高 → O(h)。
 */
void PreOrderStack(BTNode *T)
{
    Stack S;
    InitStack(&S);

    BTNode *p = T;

    while (p != NULL || !StackEmpty(&S)) {
        if (p != NULL) {
            printf("%c ", p->data);      /* ① 访问（先序） */
            Push(&S, p);                 /* ② 记住回来的路 */
            p = p->lchild;               /* ③ 一路向左 */
        } else {
            BTNode *q = NULL;
            Pop(&S, &q);                 /* ④ 左边走不通了，回头 */
            p = q->rchild;               /* ⑤ 改走右边 */
        }
    }
}

/*
 * InOrderStack —— 非递归中序遍历
 * 参数：T
 * 返回：无
 *
 * 【和先序只差一行！】
 * 把 "printf" 从 if 的第一行，挪到 else 的第一行（弹栈之后）。
 *
 * 为什么？因为中序要求"左子树全部处理完，才访问根"。
 * 而结点是什么时候"左子树处理完"的？——正是它被【弹出】的那一刻。
 *
 * 【算法骨架】
 *   while (p != NULL || 栈不空) {
 *       if (p != NULL) {
 *           压栈 p;            ← 先不访问，只记下来
 *           p = p->lchild;     ← 一直向左钻到底
 *       } else {
 *           p = 弹栈;
 *           访问 p;            ← 此时 p 的左子树一定处理完了
 *           p = p->rchild;
 *       }
 *   }
 *
 * 【走查】A 压栈→B 压栈→D 压栈→p=NULL；
 * 弹 D，访问 D，p=D->rchild=NULL；
 * 弹 B，访问 B，p=E；E 压栈→H 压栈→p=NULL；
 * 弹 H，访问 H，p=NULL；弹 E，访问 E，p=NULL；
 * 弹 A，访问 A，p=C；…… 输出 D B H E A F C G √
 */
void InOrderStack(BTNode *T)
{
    Stack S;
    InitStack(&S);

    BTNode *p = T;

    while (p != NULL || !StackEmpty(&S)) {
        if (p != NULL) {
            Push(&S, p);                 /* ① 先记下来，不访问 */
            p = p->lchild;               /* ② 向左钻到底 */
        } else {
            BTNode *q = NULL;
            Pop(&S, &q);                 /* ③ 弹出：左子树处理完了 */
            printf("%c ", q->data);      /* ④ 现在才访问 */
            p = q->rchild;               /* ⑤ 转向右子树 */
        }
    }
}

/*
 * PostOrderStack —— 非递归后序遍历（最难的版本）
 * 参数：T
 * 返回：无
 *
 * 【难点在哪？】
 * 后序要求"左右都处理完，才访问根"。可是当我们从栈里弹出一个结点时，
 * 分不清两种情况：
 *   a. 我是从左边回来的（左子树刚做完，右子树还没做）→ 不能访问！
 *   b. 我是从右边回来的（左右都做完了）→ 可以访问了。
 *
 * 【解决办法：记一个 last 指针】
 * 用 last 记录"上一个被访问过的结点"。
 * 弹出 p 之后：
 *   - 如果 p->rchild == NULL           → 没有右子树，可以直接访问 p
 *   - 如果 p->rchild == last            → 右子树刚做完，可以访问 p
 *   - 否则                              → 右子树还没做，把 p 压回去，转去做右子树
 *
 * 【注意：这里用的是"取栈顶看看，不急着弹"的写法】
 * 因为有时候需要把结点留在栈里。所以用 GetTop 而不是 Pop。
 *
 * 【算法骨架】
 *   p = T; last = NULL;
 *   while (p || 栈不空) {
 *       if (p) { 压栈 p; p = p->lchild; }        ← 一路向左
 *       else {
 *           cur = 取栈顶（不弹）;
 *           if (cur->rchild && cur->rchild != last) {
 *               p = cur->rchild;                 ← 右子树还没做，去做
 *           } else {
 *               弹栈; 访问 cur; last = cur;       ← 左右都完事，访问
 *           }
 *       }
 *   }
 *
 * 【走查开头】A→B→D 一路压栈，p=NULL；
 * cur=D，D 没有右孩子 → 弹 D，访问 D，last=D；
 * cur=B，B 的右孩子 E != last(D) → p=E；
 * E 压栈 → p=H；H 压栈 → p=NULL；
 * cur=H，H 无右孩子 → 弹 H，访问 H，last=H；
 * cur=E，E 的右孩子是 NULL → 弹 E，访问 E，last=E；
 * cur=B，B 的右孩子 E == last → 弹 B，访问 B，last=B；……
 * 输出 D H E B F G C A √
 */
void PostOrderStack(BTNode *T)
{
    Stack S;
    InitStack(&S);

    BTNode *p = T;
    BTNode *last = NULL;             /* 上一个被访问（输出）的结点 */

    while (p != NULL || !StackEmpty(&S)) {
        if (p != NULL) {
            Push(&S, p);             /* ① 一路向左压栈 */
            p = p->lchild;
        } else {
            BTNode *cur = GetTop(&S);        /* ② 看栈顶，先不弹 */

            /* ③ 右子树存在，且还没被访问过 → 转去做右子树 */
            if (cur->rchild != NULL && cur->rchild != last) {
                p = cur->rchild;
            } else {
                /* ④ 右子树空 or 右子树刚做完 → 轮到访问自己了 */
                BTNode *q = NULL;
                Pop(&S, &q);
                printf("%c ", q->data);
                last = q;                /* 记下"我刚访问过谁" */
            }
        }
    }
}

/* ============================================================
 * 四、对照用的递归版本（验证结果是否一致）
 * ============================================================ */
void PreOrderRec(BTNode *T)
{
    if (T == NULL) return;
    printf("%c ", T->data);
    PreOrderRec(T->lchild);
    PreOrderRec(T->rchild);
}

void InOrderRec(BTNode *T)
{
    if (T == NULL) return;
    InOrderRec(T->lchild);
    printf("%c ", T->data);
    InOrderRec(T->rchild);
}

void PostOrderRec(BTNode *T)
{
    if (T == NULL) return;
    PostOrderRec(T->lchild);
    PostOrderRec(T->rchild);
    printf("%c ", T->data);
}

/* ============================================================
 * 五、测试
 * ============================================================ */
int main(void)
{
    printf("========== 二叉树的非递归遍历（手写栈）==========\n\n");

    BTNode *root = BuildDemoTree();
    if (root == NULL) {
        return 1;
    }

    printf("【0】树形（顺时针转 90 度看）：\n");
    printf("         A\n");
    printf("       /   \\\n");
    printf("      B     C\n");
    printf("     / \\   / \\\n");
    printf("    D   E F   G\n");
    printf("       /\n");
    printf("      H\n\n");

    printf("【1】先序\n");
    printf("  递归版：");   PreOrderRec(root);   printf("\n");
    printf("  非递归：");   PreOrderStack(root); printf("\n\n");

    printf("【2】中序\n");
    printf("  递归版：");   InOrderRec(root);   printf("\n");
    printf("  非递归：");   InOrderStack(root); printf("\n\n");

    printf("【3】后序\n");
    printf("  递归版：");   PostOrderRec(root);   printf("\n");
    printf("  非递归：");   PostOrderStack(root); printf("\n\n");

    printf("【4】三种非递归写法的差异对照\n");
    printf("  先序：遇到就访问           → printf 在 Push 之前\n");
    printf("  中序：弹栈时才访问         → printf 在 Pop 之后\n");
    printf("  后序：要看右子树做完没     → 多了 last 指针\n");
    printf("  （前两个骨架一模一样，只有 printf 挪了个位置，这就是考点）\n\n");

    printf("【5】栈的容量问题\n");
    printf("  本程序栈容量 = %d。\n", STACK_MAX);
    printf("  非递归遍历的栈深 = 树高 h，最坏（单支树）h = n。\n");
    printf("  所以严格来说，栈要开 n+1 大小才绝对安全。\n\n");

    FreeBT(root);
    root = NULL;
    printf("树已释放。\n");
    printf("\n========== 演示结束 ==========\n");
    return 0;
}
