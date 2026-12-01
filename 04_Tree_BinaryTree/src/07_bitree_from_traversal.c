/*
 * ============================================================
 * 07_bitree_from_traversal.c —— 由遍历序列还原二叉树
 * ============================================================
 *
 * 【这个文件在学什么？】
 * 408 必考题："已知先序序列和中序序列，画出这棵二叉树"。
 * 本文件把这个"手推过程"翻译成代码，让你彻底搞懂原理。
 *
 * 【三条黄金结论（先背下来）】
 *   ① 先序 + 中序  → 唯一确定一棵二叉树
 *   ② 后序 + 中序  → 唯一确定一棵二叉树
 *   ③ 层次 + 中序  → 唯一确定一棵二叉树
 *   但 先序 + 后序  → 【不能】唯一确定！（后面会解释）
 *
 * 【为什么中序这么关键？】
 * 因为中序是"左 - 根 - 右"，所以一旦在中序序列里找到根，
 * 根的【左边全部是左子树】，【右边全部是右子树】。
 * 这句话就是所有还原算法的命门。
 *
 * 而先序/后序/层次的作用只有一个：【告诉我们谁是根】。
 *   - 先序的第一个 = 根
 *   - 后序的最后一个 = 根
 *   - 层次的第一个 = 根
 *
 * 【生活比喻：切蛋糕】
 * 中序序列就像一块长条蛋糕，你先切开一刀（找到根），
 * 左边那块是左子树的人，右边那块是右子树的人。
 * 然后对每一块重复同样的动作（递归），直到切完。
 *
 * 【本文件用两棵不同的树演示】
 *   树 1：先序 ABDECFG，中序 DBEAFCG
 *   树 2：后序 DEBFGCA，中序 DBEAFCG   （其实是同一棵树的两种给法）
 *
 *            A
 *          /   \
 *         B     C
 *        / \   / \
 *       D   E F   G
 *
 * 编译运行：
 *   gcc -std=c99 -Wall -Wextra 07_bitree_from_traversal.c -o 07_bitree_from_traversal.exe
 *   ./07_bitree_from_traversal.exe
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct BTNode {
    char data;
    struct BTNode *lchild;
    struct BTNode *rchild;
} BTNode;

/* ---------- 基础工具 ---------- */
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

void PreOrder(BTNode *T)
{
    if (T == NULL) return;
    printf("%c", T->data);
    PreOrder(T->lchild);
    PreOrder(T->rchild);
}

void InOrder(BTNode *T)
{
    if (T == NULL) return;
    InOrder(T->lchild);
    printf("%c", T->data);
    InOrder(T->rchild);
}

void PostOrder(BTNode *T)
{
    if (T == NULL) return;
    PostOrder(T->lchild);
    PostOrder(T->rchild);
    printf("%c", T->data);
}

void PrintShape(BTNode *T, int depth)
{
    if (T == NULL) return;
    PrintShape(T->rchild, depth + 1);
    for (int k = 0; k < depth; k++) {
        printf("    ");
    }
    printf("%c\n", T->data);
    PrintShape(T->lchild, depth + 1);
}

/*
 * FindIndex —— 在 in[L..R] 里找字符 ch，返回它的下标；找不到返回 -1
 * 参数：in 中序序列、L 左边界、R 右边界、ch 要找的字符
 * 返回：下标或 -1
 *
 * 【为什么必须限制在 [L, R] 里找？】
 * 因为整棵树里可能有重复字符（虽然本例不重复）。
 * 更重要的原因是：递归到子树时，"根的左边"只是这一段区间，
 * 如果不限制范围，可能会找到别的子树的同名字符，那就全乱了。
 */
int FindIndex(const char in[], int L, int R, char ch)
{
    for (int i = L; i <= R; i++) {
        if (in[i] == ch) {
            return i;
        }
    }
    return -1;
}

/* ============================================================
 * 一、由【先序 + 中序】建树
 * ============================================================ */

/*
 * BuildByPreIn —— 由先序和中序序列递归建树
 * 参数：
 *   pre[]        先序序列
 *   preL, preR   当前子树在先序里的范围 [preL, preR]（闭区间）
 *   in[]         中序序列
 *   inL, inR     当前子树在中序里的范围 [inL, inR]
 * 返回：建好的子树根指针；范围为空返回 NULL
 *
 * 【算法四步（背下来，考试直接套）】
 *   ① 若 preL > preR，说明这个区间没东西了，返回 NULL
 *   ② 先序的第一个 pre[preL] 就是当前子树的根 root
 *   ③ 在中序区间 [inL, inR] 里找到 root 的位置 k
 *        - root 左边有 k - inL 个结点（左子树结点数，记为 leftLen）
 *   ④ 递归建左右子树：
 *        左子树：先序区间 [preL+1, preL+leftLen]，中序区间 [inL, k-1]
 *        右子树：先序区间 [preL+leftLen+1, preR]，中序区间 [k+1, inR]
 *
 * 【为什么左子树的先序区间是 preL+1 到 preL+leftLen？】
 * 先序是"根、左子树全部、右子树全部"。
 * 根占了 preL 这一格；
 * 接下来紧跟的 leftLen 个结点，正好是左子树的先序；
 * 再往后的，是右子树的先序。
 *
 * 【用例子走一遍】pre = "ABDECFG", in = "DBEAFCG"
 *
 *  ① 根 = pre[0] = 'A'；在 in 里找 'A'。
 *     中序下标对照：0=D  1=B  2=E  3=A  4=F  5=C  6=G
 *     所以 k = 3，leftLen = k - inL = 3 - 0 = 3
 *        → 左子树 3 个结点 {D, B, E}，占中序 [0, 2]
 *        → 右子树 3 个结点 {F, C, G}，占中序 [4, 6]
 *
 *  ② 左子树：先序 [1, 1+3-1] = [1,3] = "BDE"，中序 [0, 2] = "DBE"
 *     根 = 'B'；在 "DBE" 里 B 的下标是 1，leftLen = 1 - 0 = 1
 *       左左子树：先序 "D"，中序 "D" → 根 'D'，左右都空
 *       左右子树：先序 "E"，中序 "E" → 根 'E'，左右都空
 *
 *  ③ 右子树：先序 [4, 6] = "CFG"，中序 [4, 6] = "FCG"
 *     根 = 'C'；在 "FCG" 里 C 的下标是 5，leftLen = 5 - 4 = 1
 *       左：先序 "F"，中序 "F" → 根 'F'
 *       右：先序 "G"，中序 "G" → 根 'G'
 *
 *  最终：
 *          A
 *        /   \
 *       B     C
 *      / \   / \
 *     D   E F   G
 */
BTNode *BuildByPreIn(const char pre[], int preL, int preR,
                     const char in[], int inL, int inR)
{
    /* ① 区间为空 → 空树 */
    if (preL > preR || inL > inR) {
        return NULL;
    }

    /* ② 先序第一个就是根 */
    char rootData = pre[preL];

    /* ③ 在中序里定位根 */
    int k = FindIndex(in, inL, inR, rootData);
    if (k == -1) {
        printf("  [错误] 中序序列里找不到 '%c'，输入数据有误\n", rootData);
        return NULL;
    }

    int leftLen = k - inL;      /* 左子树的结点个数 */

    /* 建根 */
    BTNode *root = NewNode(rootData);
    if (root == NULL) {
        return NULL;
    }

    /* ④ 递归建左右子树 */
    root->lchild = BuildByPreIn(pre, preL + 1, preL + leftLen,
                                in, inL, k - 1);
    root->rchild = BuildByPreIn(pre, preL + leftLen + 1, preR,
                                in, k + 1, inR);

    return root;
}

/* ============================================================
 * 二、由【后序 + 中序】建树
 * ============================================================ */

/*
 * BuildByPostIn —— 由后序和中序序列递归建树
 * 参数：post[] 后序序列、postL/postR 后序区间、in[] 中序、inL/inR 中序区间
 * 返回：子树根指针
 *
 * 【和先序版本的唯一区别：根在哪 + 区间怎么切】
 *   后序是"左、右、根"，所以根在【最后一个】post[postR]。
 *   切分时：
 *     左子树在【后序的前面一段】：[postL, postL+leftLen-1]
 *     右子树在【后序的后面一段】：[postL+leftLen, postR-1]
 *
 * 【为什么右子树结束时是 postR-1？】
 * 因为 postR 这一格已经被根占了，右子树必须在根的前面结束。
 *
 * 【走查】post = "DEBFGCA"，in = "DBEAFCG"
 *   根 = post[6] = 'A'；在中序里 k=3；leftLen=3
 *   左子树：后序 [0, 2] = "DEB"，中序 [0, 2] = "DBE"
 *           根 = post[2] = 'B'；k=1；leftLen=1
 *             左：后序 [0,0]="D"，中序 "D"
 *             右：后序 [1,1]="E"，中序 "E"
 *   右子树：后序 [3, 5] = "FGC"，中序 [4, 6] = "FCG"
 *           根 = post[5] = 'C'；k=5；leftLen=1
 *             左：后序 [3,3]="F"，中序 "F"
 *             右：后序 [4,4]="G"，中序 "G"
 *   结果和先序版本一模一样 √
 */
BTNode *BuildByPostIn(const char post[], int postL, int postR,
                      const char in[], int inL, int inR)
{
    if (postL > postR || inL > inR) {
        return NULL;
    }

    /* 根在最后 */
    char rootData = post[postR];

    int k = FindIndex(in, inL, inR, rootData);
    if (k == -1) {
        printf("  [错误] 中序里找不到 '%c'\n", rootData);
        return NULL;
    }

    int leftLen = k - inL;

    BTNode *root = NewNode(rootData);
    if (root == NULL) {
        return NULL;
    }

    /* 左：后序 [postL, postL+leftLen-1]；右：后序 [postL+leftLen, postR-1] */
    root->lchild = BuildByPostIn(post, postL, postL + leftLen - 1,
                                 in, inL, k - 1);
    root->rchild = BuildByPostIn(post, postL + leftLen, postR - 1,
                                 in, k + 1, inR);

    return root;
}

/* ============================================================
 * 三、由【层次 + 中序】建树
 * ============================================================ */

/*
 * BuildByLevelIn —— 由层次序列和中序序列建树
 * 参数：level[] 层次序列、n 层次序列长度（也是结点总数）
 *       in[] 中序、inL/inR 中序区间
 * 返回：子树根
 *
 * 【思路】层次的第一个字符就是当前子树的根。
 * 但这还不够——我们要知道"层次序列里哪些结点属于左子树"。
 * 做法：
 *   ① 在中序里找到根，把中序切成两半，知道左子树有 leftLen 个结点
 *   ② 扫一遍层次序列，凡是【落在左半边中序里】的字符，就是左子树的；
 *      剩下的（除了根）就是右子树的
 *   ③ 分别递归
 *
 * 【为什么这样可行？】
 * 因为"层次序列"只保证【从上到下】的顺序，同一层内从左到右。
 * 对于一棵子树来说，把它自己的结点按原层次顺序抽出来，
 * 依然构成这棵子树的合法层次序列。这个"抽取"操作保持了相对顺序。
 *
 * 【缺点】每次递归都要扫一遍层次数组，时间复杂度 O(n^2)。
 * 考试里这种题一般给很小的树，手推即可。
 */
BTNode *BuildByLevelIn(const char level[], int n,
                       const char in[], int inL, int inR)
{
    if (n <= 0 || inL > inR) {
        return NULL;
    }

    /* ① 层次序列里第一个还落在当前中序区间内的字符，就是当前的根 */
    char rootData = 0;
    for (int i = 0; i < n; i++) {
        if (FindIndex(in, inL, inR, level[i]) != -1) {
            rootData = level[i];
            break;
        }
    }
    if (rootData == 0) {
        return NULL;
    }

    int k = FindIndex(in, inL, inR, rootData);
    if (k == -1) {
        return NULL;
    }

    BTNode *root = NewNode(rootData);
    if (root == NULL) {
        return NULL;
    }

    /* ② 把层次序列拆成两半 */
    char leftLevel[100], rightLevel[100];
    int ln = 0, rn = 0;

    for (int i = 0; i < n; i++) {
        if (level[i] == rootData) {
            continue;                       /* 根自己不要 */
        }
        int pos = FindIndex(in, inL, inR, level[i]);
        if (pos == -1) {
            continue;                       /* 不属于当前子树 */
        }
        if (pos < k) {
            leftLevel[ln++] = level[i];     /* 落在根的左边 → 左子树 */
        } else {
            rightLevel[rn++] = level[i];    /* 落在根的右边 → 右子树 */
        }
    }

    /* ③ 递归 */
    root->lchild = BuildByLevelIn(leftLevel, ln, in, inL, k - 1);
    root->rchild = BuildByLevelIn(rightLevel, rn, in, k + 1, inR);

    return root;
}

/* ============================================================
 * 四、验证 + 演示"先序+后序为什么不行"
 * ============================================================ */

/*
 * PrintFour —— 把四种序列一口气打出来，方便核对
 */
void PrintFour(BTNode *T)
{
    printf("    先序：");  PreOrder(T);  printf("\n");
    printf("    中序：");  InOrder(T);   printf("\n");
    printf("    后序：");  PostOrder(T); printf("\n");
}

/*
 * 构造一棵"先序 = ABC、后序 = CBA"的两棵不同树
 * 用来证明"先序 + 后序不能唯一确定二叉树"
 */
void DemonstrateAmbiguity(void)
{
    printf("【5】反例：先序 + 后序为什么不能唯一确定？\n\n");

    /* 树 1：A 只有左孩子 B，B 只有左孩子 C
     *        A
     *       /
     *      B
     *     /
     *    C
     */
    BTNode *t1a = NewNode('A');
    BTNode *t1b = NewNode('B');
    BTNode *t1c = NewNode('C');
    t1a->lchild = t1b;
    t1b->lchild = t1c;

    /* 树 2：A 只有右孩子 B，B 只有右孩子 C
     *        A
     *         \
     *          B
     *           \
     *            C
     */
    BTNode *t2a = NewNode('A');
    BTNode *t2b = NewNode('B');
    BTNode *t2c = NewNode('C');
    t2a->rchild = t2b;
    t2b->rchild = t2c;

    printf("  树 1（全部是左孩子）：\n");
    PrintFour(t1a);
    printf("  树 2（全部是右孩子）：\n");
    PrintFour(t2a);

    printf("  两棵树的先序都是 ABC，后序都是 CBA，但结构完全不同！\n");
    printf("  结论：先序 + 后序 【不能】唯一确定二叉树。\n");
    printf("        必须带上【中序】才行。\n\n");

    FreeBT(t1a);
    FreeBT(t2a);
}

/* ============================================================
 * 五、测试
 * ============================================================ */
int main(void)
{
    printf("========== 由遍历序列还原二叉树 ==========\n\n");

    const char pre[]   = "ABDECFG";
    const char in[]    = "DBEAFCG";
    const char post[]  = "DEBFGCA";
    const char level[] = "ABCDEFG";

    int n = (int)strlen(in);

    /* ---------- 1. 先序 + 中序 ---------- */
    printf("【1】由 先序 + 中序 建树\n");
    printf("  先序 = %s\n  中序 = %s\n", pre, in);

    BTNode *t1 = BuildByPreIn(pre, 0, n - 1, in, 0, n - 1);
    if (t1 == NULL) {
        printf("  建树失败\n");
        return 1;
    }
    printf("  重建出的树：\n");
    PrintShape(t1, 1);
    printf("  验证序列：\n");
    PrintFour(t1);
    printf("  与输入核对：先序 = %s ，中序 = %s\n\n", pre, in);

    /* ---------- 2. 后序 + 中序 ---------- */
    printf("【2】由 后序 + 中序 建树\n");
    printf("  后序 = %s\n  中序 = %s\n", post, in);

    BTNode *t2 = BuildByPostIn(post, 0, n - 1, in, 0, n - 1);
    if (t2 == NULL) {
        printf("  建树失败\n");
        FreeBT(t1);
        return 1;
    }
    printf("  重建出的树：\n");
    PrintShape(t2, 1);
    printf("  验证序列：\n");
    PrintFour(t2);
    printf("\n");

    /* ---------- 3. 层次 + 中序 ---------- */
    printf("【3】由 层次 + 中序 建树\n");
    printf("  层次 = %s\n  中序 = %s\n", level, in);

    BTNode *t3 = BuildByLevelIn(level, n, in, 0, n - 1);
    if (t3 == NULL) {
        printf("  建树失败\n");
        FreeBT(t1);
        FreeBT(t2);
        return 1;
    }
    printf("  重建出的树：\n");
    PrintShape(t3, 1);
    printf("  验证序列：\n");
    PrintFour(t3);
    printf("\n");

    /* ---------- 4. 三棵树是否完全一样 ---------- */
    printf("【4】三棵树的先序序列对比（应该完全相同）\n");
    printf("  树1 先序：");  PreOrder(t1);  printf("\n");
    printf("  树2 先序：");  PreOrder(t2);  printf("\n");
    printf("  树3 先序：");  PreOrder(t3);  printf("\n\n");

    /* ---------- 5. 反例 ---------- */
    DemonstrateAmbiguity();

    /* ---------- 6. 手推口诀总结 ---------- */
    printf("【6】手推口诀（考场上照做，30 秒出答案）\n");
    printf("  第一步：从先序（或后序、层次）里找出【根】\n");
    printf("  第二步：拿根去中序里切一刀，左边是左子树，右边是右子树\n");
    printf("  第三步：数一数左边有几个结点（leftLen）\n");
    printf("  第四步：按 leftLen 把先序/后序也切成两段\n");
    printf("  第五步：对左右两段分别重复 1~4\n");
    printf("  第六步：画图（每切一刀就在纸上画一个结点，左右各伸一根线）\n\n");

    FreeBT(t1);
    FreeBT(t2);
    FreeBT(t3);
    t1 = t2 = t3 = NULL;
    printf("全部释放完毕。\n");
    printf("\n========== 演示结束 ==========\n");
    return 0;
}
