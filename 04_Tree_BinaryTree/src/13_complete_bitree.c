/*
 * ============================================================
 * 13_complete_bitree.c —— 完全二叉树的顺序存储与判定
 * ============================================================
 *
 * 【这个文件在学什么？】
 * ① 完全二叉树为什么能用数组存，而且一点空间都不浪费
 * ② 父子下标关系怎么推、怎么验证
 * ③ 完全二叉树的 5 个必背公式
 * ④ 怎么判断一棵二叉树是不是完全二叉树（重要算法题）
 *
 * 【先分清三个概念（超高频易错）】
 *
 *   满二叉树：每一层都是满的。高度 h 的满二叉树有 2^h - 1 个结点。
 *             形状像一座金字塔，一个空位都没有。
 *
 *   完全二叉树：除了最后一层，上面每层都是满的；
 *              最后一层的结点【全部靠左连续排列】，中间不能有空。
 *              "完全"的意思是：按层编号 1,2,3... 中间不断号。
 *
 *   普通二叉树：随便长，左边缺一块右边缺一块都行。
 *
 * 【图示对比】
 *   满二叉树（高 3，7 个结点）      完全二叉树（6 个结点）
 *          1                        1
 *        /   \                    /   \
 *       2     3                  2     3
 *      / \   / \                / \   /
 *     4   5 6   7              4   5 6
 *
 *   不是完全二叉树（中间断号）：
 *          1
 *        /   \
 *       2     3
 *      / \     \
 *     4   5     7      ← 6 号位置空了，7 号却有了 → 不连续 → 不是完全二叉树
 *
 * 【为什么完全二叉树适合顺序存储？】
 * 因为它的结点"从上到下、从左到右"挨个排，中间没有空洞，
 * 放进数组里下标 1,2,3,...,n 完全连续，一个格子都不浪费。
 * 而普通二叉树中间可能有大量空洞，用数组存就会浪费很多空间（见本文件【5】）。
 *
 * 编译运行：
 *   gcc -std=c99 -Wall -Wextra 13_complete_bitree.c -o 13_complete_bitree.exe
 *   ./13_complete_bitree.exe
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#define MAXN 100

/* ============================================================
 * 结点定义
 * ============================================================ */

/* 链式存储的二叉树结点 */
typedef struct BTNode {
    char data;
    struct BTNode *lchild;
    struct BTNode *rchild;
} BTNode;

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
 * 一、顺序存储的完全二叉树：父子下标关系
 * ============================================================ */

/*
 * SeqTree —— 顺序存储的二叉树
 * data[1..n] 存结点，n 是结点个数，data[0] 空着不用。
 *
 * 【为什么从 1 开始？】
 * 为了让"左孩子 = 2i、右孩子 = 2i+1、父 = i/2"这三个公式成立。
 * 如果从 0 开始，公式会变成 2i+1、2i+2、(i-1)/2，多一个减法，不美观。
 */
typedef struct {
    char data[MAXN + 1];
    int n;
} SeqTree;

/*
 * BuildSeqFromArray —— 直接把一个数组当成完全二叉树
 * 参数：t、arr[]（arr[0..n-1]）、n
 * 返回：1 成功，0 失败
 *
 * 这里不需要任何"建树"操作！因为数组本身就是树。
 * 这就是顺序存储的最大优点：零成本建树。
 */
int BuildSeqFromArray(SeqTree *t, const char arr[], int n)
{
    if (n <= 0 || n > MAXN) {
        return 0;
    }
    t->n = n;
    for (int i = 0; i < n; i++) {
        t->data[i + 1] = arr[i];
    }
    return 1;
}

/*
 * PrintSeqTree —— 按层打印顺序存储的树
 * 参数：t
 * 返回：无
 */
void PrintSeqTree(const SeqTree *t)
{
    printf("    下标 :");
    for (int i = 1; i <= t->n; i++) {
        printf("%3d", i);
    }
    printf("\n    数据 :");
    for (int i = 1; i <= t->n; i++) {
        printf("%3c", t->data[i]);
    }
    printf("\n");

    /* 按层分行 */
    int start = 1, level = 1;
    while (start <= t->n) {
        int end = start * 2 - 1;
        if (end > t->n) {
            end = t->n;
        }
        printf("    第%d层:", level);
        for (int i = start; i <= end; i++) {
            printf(" %c", t->data[i]);
        }
        printf("\n");
        start = end + 1;
        level++;
    }
}

/*
 * VerifyRelations —— 逐结点验证父子下标关系
 * 参数：t
 * 返回：无
 *
 * 【验证的三个公式（必背）】
 *   若 i > 1，则 i 的双亲是 [i/2]
 *   若 2i <= n，则 i 的左孩子是 2i
 *   若 2i+1 <= n，则 i 的右孩子是 2i+1
 *
 * 【另外两个常用的判定】
 *   若 i > n/2，则 i 是叶子（因为 2i > n，没有孩子）
 *   若 i <= n/2，则 i 是分支结点（至少有一个孩子）
 */
void VerifyRelations(const SeqTree *t)
{
    printf("    结点 | 双亲 | 左孩子 | 右孩子 | 类型\n");
    printf("    -----+------+--------+--------+-------\n");

    int ok = 1;
    for (int i = 1; i <= t->n; i++) {
        int p = i / 2;
        int l = 2 * i;
        int r = 2 * i + 1;

        char pch = (i == 1) ? '-' : t->data[p];
        char lch = (l <= t->n) ? t->data[l] : '-';
        char rch = (r <= t->n) ? t->data[r] : '-';
        const char *type = (i > t->n / 2) ? "叶子" : "分支";

        printf("     %c   |  %c   |   %c    |   %c    | %s\n",
               t->data[i], pch, lch, rch, type);

        /* 顺便做一致性校验：不能出现"有右孩子却没左孩子"的情况
         * （完全二叉树的性质要求孩子从左往右连续） */
        if (r <= t->n && l > t->n) {
            ok = 0;
        }
    }
    printf("    结构检查：%s\n", ok ? "合法（没有空洞，确实是完全二叉树）" : "非法");
}

/* ============================================================
 * 二、完全二叉树的 5 个必背公式
 * ============================================================ */

/*
 * CalcFormulas —— 计算并打印完全二叉树的几个常用量
 * 参数：t
 * 返回：无
 *
 * 【公式清单】
 *   ① 高度 h = [log2(n+1)] = [log2 n] + 1
 *   ② 叶子数 n0 = [n/2]
 *   ③ 度为 1 的结点数 n1 = 0（n 为偶数时是 1）
 *   ④ 度为 2 的结点数 n2 = n0 - 1
 *   ⑤ 第 i 个结点的层次 = [log2 i] + 1
 *
 * 【公式 ② 怎么来的？】
 * 完全二叉树里，编号 > n/2 的结点都是叶子（因为 2i > n）。
 * 编号 1 ~ n 中，大于 n/2 的整数有 n - [n/2] = [n/2] 个。
 * 所以 n0 = [n/2]。
 *
 * 【公式 ③ 怎么理解？】
 * 完全二叉树只可能有一个度为 1 的结点（就是最后一个分支结点），
 * 而且只在 n 为【偶数】时存在。
 *   例：n=6，第 3 个结点（6/2=3）只有一个左孩子（6 号），没有右孩子。
 *   例：n=5，第 3 个结点有两个孩子 4、5，没有度为 1 的。
 */
void CalcFormulas(const SeqTree *t)
{
    int n = t->n;

    printf("    n = %d\n", n);

    /* ① 高度：两种写法都验证一下 */
    int h1 = (int)ceil(log2((double)n + 1.0));
    int h2 = (int)floor(log2((double)n)) + 1;
    printf("    ① 高度 h = [log2(n+1)] = %d = [log2 n]+1 = %d  %s\n",
           h1, h2, (h1 == h2) ? "√" : "×");

    /* ② 叶子数 */
    int n0 = (n + 1) / 2;              /* 等价于 [n/2]：整数除法 (n+1)/2 */
    printf("    ② 叶子数 n0 = [n/2] = %d\n", n0);

    /* ③ 度为 1 的结点数 */
    int n1 = (n % 2 == 0) ? 1 : 0;
    printf("    ③ 度为1的结点数 n1 = %d（n 为%s数）\n", n1, (n % 2 == 0) ? "偶" : "奇");

    /* ④ 度为 2 的结点数：n = n0 + n1 + n2 且 n0 = n2 + 1 */
    int n2 = n - n0 - n1;
    printf("    ④ 度为2的结点数 n2 = n - n0 - n1 = %d\n", n2);
    printf("       验证 n0 = n2 + 1 → %d = %d + 1  %s\n",
           n0, n2, (n0 == n2 + 1) ? "√" : "×");

    /* ⑤ 每个结点的层次 */
    printf("    ⑤ 各结点所在层次：\n       ");
    for (int i = 1; i <= n; i++) {
        printf("%c在第%d层  ", t->data[i], (int)floor(log2((double)i)) + 1);
    }
    printf("\n");
}

/* ============================================================
 * 三、由数组建出链式二叉树（验证顺序存储 <-> 链式存储）
 * ============================================================ */

/*
 * SeqToLink —— 由顺序存储递归建出链式二叉树
 * 参数：t、i（当前处理下标）
 * 返回：建好的子树根
 *
 * 【递归三要素】
 *   ① 终止条件：i > n（越界，说明这里没有结点）→ 返回 NULL
 *   ② 每层做什么：造结点 data[i]；递归建左 2i；递归建右 2i+1
 *   ③ 返回值：以 i 为根的子树
 *
 * 【这个函数说明了一件事】
 * 顺序存储和链式存储可以互相转换，
 * 关键是"下标 2i / 2i+1"这个映射关系。
 */
BTNode *SeqToLink(const SeqTree *t, int i)
{
    if (i > t->n) {
        return NULL;
    }

    BTNode *p = NewNode(t->data[i]);
    if (p == NULL) {
        return NULL;
    }

    p->lchild = SeqToLink(t, 2 * i);
    p->rchild = SeqToLink(t, 2 * i + 1);
    return p;
}

/*
 * PrintBTShape —— 横向打印链式二叉树
 */
void PrintBTShape(BTNode *T, int depth)
{
    if (T == NULL) {
        return;
    }
    PrintBTShape(T->rchild, depth + 1);
    for (int k = 0; k < depth; k++) {
        printf("    ");
    }
    printf("%c\n", T->data);
    PrintBTShape(T->lchild, depth + 1);
}

/* ============================================================
 * 四、判定一棵二叉树是不是完全二叉树（重要算法）
 * ============================================================ */

/*
 * IsCompleteBT —— 判断链式二叉树是不是完全二叉树
 * 参数：T
 * 返回：1 是完全二叉树，0 不是
 *
 * 【核心思路：层次遍历 + 一个"已经出现空缺"的标记】
 *
 * 想象你按层从左到右给结点编号。完全二叉树的要求是：
 * 编号中间不能断。等价的说法是：
 * "一旦遇到一个空位置，后面就【不允许】再出现非空结点。"
 *
 * 【算法】
 *   ① 队列里放根（允许放 NULL 进去！这点很关键）
 *   ② 循环出队：
 *        a. 如果出队的是 NULL → 标记 flag = 1（"已经见过空缺了"），继续
 *        b. 如果 flag 已经是 1，却又出了个非空结点 → 不是完全二叉树，返回 0
 *        c. 否则把左右孩子【不管空不空】都入队
 *   ③ 队列空了都没违规 → 是完全二叉树
 *
 * 【为什么允许 NULL 入队？】
 * 因为我们需要"知道某个位置是空的"，并且要保证它后面的所有位置也都空。
 * 如果把 NULL 直接跳过（不入队），就丢失了"这里有个空位"的信息，
 * 后面再来个非空的你也发现不了。
 *
 * 【走查】树：1(2(4,5),3(6,-))
 *   初始队：[1]
 *   出 1（非空，flag=0）→ 入 2、3        队：[2,3]
 *   出 2（非空）→ 入 4、5                队：[3,4,5]
 *   出 3（非空）→ 入 6、NULL             队：[4,5,6,NULL]
 *   出 4 → 入 NULL,NULL                  队：[5,6,NULL,NULL,NULL]
 *   出 5 → 入 NULL,NULL                  队：[6,NULL,NULL,NULL,NULL,NULL]
 *   出 6 → 入 NULL,NULL                  队：[NULL×8]
 *   出 NULL → flag=1
 *   后面全是 NULL，没有非空 → 返回 1，是完全二叉树 √
 *
 * 【再走一个反例】树：1(2(4,5),3(-,7))
 *   队列变化到出 3 时：入 NULL、7 → 队：[4,5,NULL,7]
 *   出 4 → 入 NULL,NULL                 队：[5,NULL,7,NULL,NULL]
 *   出 5 → 入 NULL,NULL                 队：[NULL,7,...]
 *   出 NULL → flag=1                    队：[7,...]
 *   出 7 → flag=1 且结点非空 → 返回 0 √ 正确识别
 */
int IsCompleteBT(BTNode *T)
{
    if (T == NULL) {
        return 1;                    /* 空树约定为完全二叉树 */
    }

    BTNode *q[200];                  /* 队列，容量开大一点，因为 NULL 也占位置 */
    int front = 0, rear = 0;
    int flag = 0;                    /* 0 = 还没遇到空缺；1 = 已经遇到空缺 */

    q[rear++] = T;

    while (front < rear) {
        BTNode *p = q[front++];

        if (p == NULL) {
            flag = 1;                /* 见到空缺了 */
            continue;
        }

        if (flag) {
            return 0;                /* 空缺之后又冒出非空结点 → 违规 */
        }

        /* 左右孩子都入队，哪怕是 NULL */
        if (rear < 199) {
            q[rear++] = p->lchild;
        }
        if (rear < 199) {
            q[rear++] = p->rchild;
        }
    }

    return 1;
}

/* ============================================================
 * 五、顺序存储的浪费问题
 * ============================================================ */

/*
 * DemonstrateWaste —— 演示"一般二叉树用顺序存储有多浪费"
 * 参数：无
 * 返回：无
 *
 * 【极端例子：一棵只有右孩子的单支树】
 *
 *      A
 *       \
 *        B
 *         \
 *          C
 *           \
 *            D
 *
 * 按完全二叉树的编号规则，A=1、B=3、C=7、D=15。
 * 只要 4 个结点，却需要长度为 15 的数组，浪费了 11 个格子！
 * 这就是"顺序存储只适合完全二叉树"的原因。
 *
 * 【公式】高度为 h 的单支树（h 个结点），
 * 需要数组长度 2^h - 1，浪费率高达 (2^h - 1 - h)/(2^h - 1) → 接近 100%。
 */
void DemonstrateWaste(void)
{
    printf("    单支树：\n");
    printf("      A\n");
    printf("       \\\n");
    printf("        B\n");
    printf("         \\\n");
    printf("          C\n");
    printf("           \\\n");
    printf("            D\n\n");

    printf("    按完全二叉树编号：A=1, B=3, C=7, D=15\n");
    printf("    需要数组长度 = 15，实际只用了 4 个格子，浪费 11 个（73.3%%）\n");
    printf("    数组内容（□ 表示空）：\n      ");

    char arr[16];
    for (int i = 0; i <= 15; i++) {
        arr[i] = 0;
    }
    arr[1] = 'A';
    arr[3] = 'B';
    arr[7] = 'C';
    arr[15] = 'D';

    for (int i = 1; i <= 15; i++) {
        if (arr[i] == 0) {
            printf("□ ");
        } else {
            printf("%c ", arr[i]);
        }
    }
    printf("\n");
    printf("    结论：一般二叉树要用【链式存储】，别用数组\n");
}

/* ============================================================
 * 六、测试
 * ============================================================ */
int main(void)
{
    printf("========== 完全二叉树与顺序存储 ==========\n\n");

    /* ---------- 1. 顺序存储 ---------- */
    char arr[] = {'A', 'B', 'C', 'D', 'E', 'F'};
    int n = 6;

    SeqTree t;
    if (!BuildSeqFromArray(&t, arr, n)) {
        return 1;
    }

    printf("【1】顺序存储的完全二叉树（n = 6）\n");
    printf("    树形：\n");
    printf("          A(1)\n");
    printf("        /      \\\n");
    printf("      B(2)     C(3)\n");
    printf("     /   \\    /\n");
    printf("   D(4) E(5) F(6)\n\n");
    PrintSeqTree(&t);
    printf("\n");

    /* ---------- 2. 验证下标关系 ---------- */
    printf("【2】逐结点验证父子下标关系（2i、2i+1、i/2）\n");
    VerifyRelations(&t);
    printf("\n");

    /* ---------- 3. 五个公式 ---------- */
    printf("【3】完全二叉树的必背公式（逐个验证）\n");
    CalcFormulas(&t);
    printf("\n");

    /* ---------- 4. 顺序 → 链式 ---------- */
    printf("【4】由顺序存储建出链式二叉树（验证两种存储可以互换）\n");
    BTNode *root = SeqToLink(&t, 1);
    if (root == NULL) {
        return 1;
    }
    PrintBTShape(root, 1);
    printf("\n");

    /* ---------- 5. 判定完全二叉树 ---------- */
    printf("【5】判定完全二叉树的算法（层次遍历 + 空缺标记）\n");
    printf("    上面这棵树（A~F，6 个结点，最后一层只有左孩子）：\n");
    printf("      是完全二叉树吗？%s\n\n", IsCompleteBT(root) ? "是 √" : "不是 ×");

    /* 造一棵"不是完全二叉树"的：把 F 挪到 C 的右孩子位置
     *      A
     *     / \
     *    B   C
     *   / \   \
     *  D   E   F        ← C 只有右孩子，中间缺了左孩子 → 不是完全二叉树
     */
    BTNode *x = NewNode('A');
    BTNode *y = NewNode('B');
    BTNode *z = NewNode('C');
    BTNode *d = NewNode('D');
    BTNode *e = NewNode('E');
    BTNode *f = NewNode('F');

    if (!x || !y || !z || !d || !e || !f) {
        return 1;
    }
    x->lchild = y;  x->rchild = z;
    y->lchild = d;  y->rchild = e;
    z->rchild = f;                 /* 故意只给右孩子 */

    printf("    再看这棵树（C 只有右孩子，中间空了一块）：\n");
    printf("          A\n");
    printf("        /   \\\n");
    printf("       B     C\n");
    printf("      / \\     \\\n");
    printf("     D   E     F\n");
    printf("      是完全二叉树吗？%s\n\n", IsCompleteBT(x) ? "是 √" : "不是 ×（正确识别）");

    /* 再试一个"全部是右孩子"的单支树 */
    BTNode *s1 = NewNode('A');
    BTNode *s2 = NewNode('B');
    BTNode *s3 = NewNode('C');
    if (!s1 || !s2 || !s3) {
        return 1;
    }
    s1->rchild = s2;
    s2->rchild = s3;
    printf("    单支树（全在右边）：是完全二叉树吗？%s\n\n",
           IsCompleteBT(s1) ? "是 √" : "不是 ×（正确识别）");

    /* ---------- 6. 浪费演示 ---------- */
    printf("【6】为什么一般二叉树不能用顺序存储\n");
    DemonstrateWaste();
    printf("\n");

    /* ---------- 7. 结论 ---------- */
    printf("【7】必背结论\n");
    printf("  ① 完全二叉树结点 i 的双亲 [i/2]，左孩子 2i，右孩子 2i+1\n");
    printf("  ② 高度 h = [log2(n+1)] = [log2 n] + 1\n");
    printf("  ③ 叶子数 n0 = [n/2]\n");
    printf("  ④ 判定完全二叉树：层次遍历，遇到空位后不能再有非空结点\n");
    printf("  ⑤ 顺序存储适合完全二叉树；一般二叉树用链式存储\n\n");

    FreeBT(root);
    FreeBT(x);
    FreeBT(s1);
    printf("全部释放。\n");
    printf("\n========== 演示结束 ==========\n");
    return 0;
}
