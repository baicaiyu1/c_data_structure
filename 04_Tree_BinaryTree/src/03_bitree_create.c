/*
 * ============================================================
 * 03_bitree_create.c —— 二叉树的二叉链表定义 + 前序递归建树
 * ============================================================
 *
 * 【这个文件在学什么？】
 * 从这一行开始，我们正式进入"二叉树"。
 *
 * ① 二叉树结点怎么定义（二叉链表）
 * ② 怎么从一串字符里把二叉树"读"出来（前序建树，空结点用 # 表示）
 * ③ 怎么把二叉树"横着画"出来，检查自己建对了没有
 * ④ 三种递归遍历（先序、中序、后序）先跑一遍找感觉
 * ⑤ 怎么正确释放整棵树
 *
 * 【为什么建树要用"前序 + 空标记"？】
 * 因为光给你 "ABC" 三个字母，谁也不知道树长什么样：
 * 可能是 A 有左右孩子 B、C，也可能是 A 只有左孩子 B、B 只有左孩子 C。
 * 所以必须把"空"也写出来。约定用 '#' 表示"这里是空的"。
 *
 * 前序序列 A B D # # E # # C # F # #  唯一确定这棵树：
 *
 *              A
 *            /   \
 *           B     C
 *          / \     \
 *         D   E     F
 *
 * 【"前序建树"到底怎么走？】
 * 读一个字符：
 *   - 是 '#' → 这个位置是空树，返回 NULL，什么都不做
 *   - 不是 '#' → 造一个结点；
 *                然后【先】递归建它的左子树，
 *                再【后】递归建它的右子树。
 * 注意"先左后右"这个顺序和前序遍历一模一样，所以叫前序建树。
 *
 * 【编译运行】
 *   gcc -std=c99 -Wall -Wextra 03_bitree_create.c -o 03_bitree_create.exe
 *   ./03_bitree_create.exe
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * BTNode —— Binary Tree Node，二叉链表结点
 *
 * data   ：数据（本例用 char，存 A/B/C 这种字母）
 * lchild ：左孩子指针
 * rchild ：右孩子指针
 *
 * 【为什么用 "struct BTNode *" 而不是直接写 "BTNode *"？】
 * 因为在 typedef 还没结束时，编译器还不认识 BTNode 这个名字，
 * 只能先用 struct BTNode 这个"全名"。这是 C 语言的语法规定，
 * 写错了会报 "unknown type name 'BTNode'"。
 */
typedef struct BTNode {
    char data;
    struct BTNode *lchild;
    struct BTNode *rchild;
} BTNode;

/* ============================================================
 * 一、建树
 * ============================================================ */

/*
 * CreateBT —— 按前序序列递归建树
 * 参数：const char **s 指向"字符串指针"的指针
 *       每次调用会读一个字符，并把指针往后挪一格
 * 返回：建好的子树根指针；遇到 '#' 返回 NULL
 *
 * 【为什么参数是 char ** 而不是 char *？】
 * 因为递归过程中"读到第几个字符"这个位置必须【所有层共享】。
 * 如果只传 char *s，那么每层函数里的 s 都是自己的副本，
 * 你在本层 s++ 了，回到上一层 s 还是老位置，会无限循环读同一个字符。
 * 传 char **（指向指针的指针），每层通过 *s 读到的是同一个指针变量，
 * *s = *s + 1 就真的让"公共读位置"往前走了。
 *
 * 【另一种写法】用全局变量 int idx; 也可以，但全局变量不优雅，
 * 而且多个树同时建会互相干扰。考试里两种写法都见得到。
 *
 * 【递归三要素】
 *   ① 终止条件：*s 已经到 '\0'（字符串读完了），或者当前字符是 '#'
 *   ② 每层做什么：造结点、填 data、递归建左、递归建右
 *   ③ 返回值含义：返回"我这一棵子树"的根指针
 *
 * 【用样例串走一遍】输入 "ABD##E##C#F##"
 *
 *   步骤  读到的字符   动作
 *   ----  ----------   -------------------------------------
 *    1      A          造 A；去建 A 的左子树
 *    2      B          造 B；去建 B 的左子树
 *    3      D          造 D；去建 D 的左子树
 *    4      #          D 的左孩子 = NULL，返回
 *    5      #          D 的右孩子 = NULL，返回
 *                      → D 建完，返回给 B 作为左孩子
 *    6      E          造 E（B 的右孩子）；建 E 的左
 *    7      #          E 的左 = NULL
 *    8      #          E 的右 = NULL  → E 建完
 *                      → B 建完，返回给 A 作为左孩子
 *    9      C          造 C（A 的右孩子）；建 C 的左
 *   10      #          C 的左 = NULL
 *   11      F          造 F（C 的右孩子）；建 F 的左右
 *   12      #          F 的左 = NULL
 *   13      #          F 的右 = NULL  → F 建完
 *                      → C 建完 → A 建完
 *   14     '\0'        结束
 */
BTNode *CreateBT(const char **s)
{
    /* ① 终止条件之一：字符串读完了 */
    if (s == NULL || *s == NULL || **s == '\0') {
        return NULL;
    }

    char ch = **s;                 /* 取出当前字符 */
    (*s)++;                        /* 读位置往后挪一格（注意括号！） */

    /* ① 终止条件之二：'#' 表示空 */
    if (ch == '#') {
        return NULL;
    }

    /* ② 造结点 */
    BTNode *p = (BTNode *)malloc(sizeof(BTNode));
    if (p == NULL) {
        printf("  [错误] 内存分配失败，建树中止\n");
        return NULL;
    }
    p->data = ch;
    p->lchild = NULL;              /* 先置空，好习惯：绝不留野指针 */
    p->rchild = NULL;

    /* ② 递归建左子树，再递归建右子树（顺序不能换！换了就不是前序了） */
    p->lchild = CreateBT(s);
    p->rchild = CreateBT(s);

    /* ③ 返回这棵子树的根 */
    return p;
}

/*
 * FreeBT —— 释放整棵二叉树
 * 参数：T
 * 返回：无
 *
 * 【顺序必须"先孩子后自己"】
 * 你要是先 free(T)，那 T->lchild 就读不出来了（访问已释放内存）。
 * 正确顺序：释放左 → 释放右 → 释放自己（这就是后序遍历的思想）。
 */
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
 * 二、打印：把树横着画出来
 * ============================================================ */

/*
 * PrintShape —— 横向打印二叉树（顺时针旋转 90 度）
 * 参数：T、depth 缩进层数
 * 返回：无
 *
 * 【诀窍：先打右子树，再打自己，最后打左子树】
 * 屏幕上是从上往下打印的，而树在纸上是左右展开的。
 * 把这个图形顺时针转 90 度，原来的"右边"就变成了"上面"。
 * 所以先打印右子树，它就会出现在屏幕上方；
 * 后打印左子树，它出现在屏幕下方。
 *
 * 【输出示例】A(B(D,E),C(#,F)) 会打成：
 *           F
 *       C
 *   A
 *       B
 *           E
 *           D
 *   把纸顺时针转 90 度看，就是：
 *            A
 *          /   \
 *         B     C
 *        / \     \
 *       D   E     F
 *   （注意：这样打印出来，左孩子在下方，右孩子在上方）
 */
void PrintShape(BTNode *T, int depth)
{
    if (T == NULL) {
        return;
    }

    PrintShape(T->rchild, depth + 1);      /* 右子树 → 屏幕上方 */

    for (int k = 0; k < depth; k++) {
        printf("    ");
    }
    printf("%c\n", T->data);

    PrintShape(T->lchild, depth + 1);      /* 左子树 → 屏幕下方 */
}

/*
 * PrintShapeWithNull —— 带 NULL 的打印版本
 * 参数：T、depth
 * 返回：无
 *
 * 把空位置也打成 [空]，能更清楚地看出哪里缺孩子。
 * 初学阶段强烈建议用这个，比不显示空位直观得多。
 */
void PrintShapeWithNull(BTNode *T, int depth)
{
    for (int k = 0; k < depth; k++) {
        printf("    ");
    }

    if (T == NULL) {
        printf("[空]\n");
        return;
    }

    printf("%c\n", T->data);
    PrintShapeWithNull(T->lchild, depth + 1);
    PrintShapeWithNull(T->rchild, depth + 1);
}

/* ============================================================
 * 三、三种递归遍历（先混个脸熟，04 号文件细讲）
 * ============================================================ */

/*
 * PreOrder —— 先序遍历：根 → 左 → 右
 *
 * 【一句话记忆】先序 = "先访问根"，所以 printf 放在两次递归之前。
 * 打印结果就是建树时用的那串字符去掉所有 '#'。
 */
void PreOrder(BTNode *T)
{
    if (T == NULL) {
        return;
    }
    printf("%c ", T->data);      /* ① 访问根 */
    PreOrder(T->lchild);         /* ② 左 */
    PreOrder(T->rchild);         /* ③ 右 */
}

/*
 * InOrder —— 中序遍历：左 → 根 → 右
 *
 * 【一句话记忆】中序 = "根在中间"，所以 printf 夹在两次递归中间。
 */
void InOrder(BTNode *T)
{
    if (T == NULL) {
        return;
    }
    InOrder(T->lchild);          /* ① 左 */
    printf("%c ", T->data);      /* ② 访问根 */
    InOrder(T->rchild);          /* ③ 右 */
}

/*
 * PostOrder —— 后序遍历：左 → 右 → 根
 *
 * 【一句话记忆】后序 = "最后访问根"，所以 printf 放在两次递归之后。
 * 释放整棵树用的就是后序思想（先释放孩子，再释放自己）。
 */
void PostOrder(BTNode *T)
{
    if (T == NULL) {
        return;
    }
    PostOrder(T->lchild);        /* ① 左 */
    PostOrder(T->rchild);        /* ② 右 */
    printf("%c ", T->data);      /* ③ 访问根 */
}

/*
 * CountNodes / CountLeaves —— 顺手统计一下，确认建树没问题
 */
int CountNodes(BTNode *T)
{
    if (T == NULL) {
        return 0;
    }
    return 1 + CountNodes(T->lchild) + CountNodes(T->rchild);
}

int CountLeaves(BTNode *T)
{
    if (T == NULL) {
        return 0;
    }
    /* 左右都空 → 是叶子。注意必须"两个都空"才算叶子，
     * 只有一个孩子空的结点【不是】叶子，它度是 1。 */
    if (T->lchild == NULL && T->rchild == NULL) {
        return 1;
    }
    return CountLeaves(T->lchild) + CountLeaves(T->rchild);
}

/* ============================================================
 * 四、测试
 * ============================================================ */
int main(void)
{
    printf("========== 二叉树的二叉链表 + 前序建树 ==========\n\n");

    /* 建树用的前序序列：A B D # # E # # C # F # # */
    const char *seq = "ABD##E##C#F##";
    const char *p = seq;          /* p 是"当前读到哪"的游标 */

    printf("【1】前序序列（# 表示空）：%s\n", seq);
    printf("  这串字符唯一确定下面这棵树：\n");
    printf("            A\n");
    printf("          /   \\\n");
    printf("         B     C\n");
    printf("        / \\     \\\n");
    printf("       D   E     F\n\n");

    printf("【2】开始递归建树……\n");
    BTNode *root = CreateBT(&p);
    if (root == NULL) {
        printf("  [错误] 建树失败（可能是空串）\n");
        return 1;
    }
    printf("  建树完成。读指针 p 现在指向：\"%s\"（应为空串）\n\n", p);

    printf("【3】横向打印（把纸顺时针转 90 度看）\n");
    PrintShape(root, 1);
    printf("\n");

    printf("【4】带空位的打印（更容易核对结构）\n");
    PrintShapeWithNull(root, 1);
    printf("\n");

    printf("【5】三种递归遍历\n");
    printf("  先序（根左右）：");
    PreOrder(root);
    printf("\n");
    printf("  中序（左根右）：");
    InOrder(root);
    printf("\n");
    printf("  后序（左右根）：");
    PostOrder(root);
    printf("\n\n");

    printf("【6】统计\n");
    printf("  结点总数 = %d\n", CountNodes(root));
    printf("  叶子数   = %d  （D、E、F 三个）\n", CountLeaves(root));
    printf("  先序序列去掉 # 应该和输入串一致：%s\n", seq);
    printf("\n");

    printf("【7】释放整棵树（后序思想：先孩子后自己）\n");
    FreeBT(root);
    root = NULL;
    printf("  已释放，指针置 NULL\n\n");

    /* ---------- 附加：故意输入一个错误串，看会不会崩 ---------- */
    printf("【8】健壮性测试：输入串字符不够（\"AB#\"）\n");
    const char *bad = "AB#";
    const char *q = bad;
    BTNode *t2 = CreateBT(&q);
    printf("  建出来的树：");
    PreOrder(t2);
    printf("\n  （没崩，缺的部分自动当成空树）\n");
    FreeBT(t2);
    t2 = NULL;

    printf("\n========== 演示结束 ==========\n");
    return 0;
}
