/*
 * ============================================================
 * 07_deque.c —— 双端队列 + 输出序列合法性判定
 * ============================================================
 *
 * 【双端队列是什么？】
 *
 * 双端队列（Deque，Double-Ended Queue）是队列的"解除限制版"：
 * 两端都可以插入，两端都可以删除。
 *
 *     push_front --> [ d  c  b  a ] --> push_back
 *     pop_front  <-- [ d  c  b  a ] <-- pop_back
 *                       （两端都能进出）
 *
 * 【生活比喻】
 *   一根两头都开口的水管，两头都能往里塞东西，也都能往外掏东西。
 *   比栈（只有一个口）和队列（一头进一头出）都自由。
 *
 * 但是考试不会让你实现完整的双端队列，而是考它的两个"受限版本"：
 *
 * ------------------------------------------------------------
 * 考点：输入受限 与 输出受限
 * ------------------------------------------------------------
 *
 * 【输入受限的双端队列】（Input-Restricted Deque）
 *   定义：允许在一端进行插入和删除，但在另一端【只允许删除】。
 *   也就是说：插入只能在一端做，删除两端都能做。
 *
 *     push 只能在右端（后端）  →  "输入"受限
 *     pop  两端都可以
 *
 * 【输出受限的双端队列】（Output-Restricted Deque）
 *   定义：允许在一端进行插入和删除，但在另一端【只允许插入】。
 *   也就是说：删除只能在一端做，插入两端都能做。
 *
 *     push 两端都可以
 *     pop  只能在左端（前端）  →  "输出"受限
 *
 * 【记忆口诀】
 *   "输入受限" = 进的门只有一个，出的门有两个。
 *   "输出受限" = 出的门只有一个，进的门有两个。
 *   受限的那个方向就是"只留一个门"。
 *
 * ------------------------------------------------------------
 * 典型考题形式
 * ------------------------------------------------------------
 *
 *   "输入序列为 1 2 3 4，下列哪个输出序列是【栈】不可能得到的？"
 *   "输入序列为 1 2 3 4，下列哪个输出序列是【输入受限双端队列】可能得到的？"
 *
 * 解题方法：**模拟**。
 * 依次把 1 2 3 4 放进去，每次可以"放一个"或"取一个"，
 * 看能不能凑出目标输出序列。
 *
 * 本文件的程序就是把这个"模拟"过程写成代码：
 * 用【回溯搜索（DFS）】穷举所有合法的操作序列，
 * 只要能凑出目标序列就判定"合法"。
 * 对于 n = 4，一共只有 4! = 24 种排列，程序会把每种都判定一遍，
 * 并统计三类结构（栈 / 输入受限 / 输出受限）各自能产生多少种。
 *
 * 【结论先剧透（你可以用程序验证）】
 *   n = 4 时：
 *     栈能产生的排列数 = 14 = 卡特兰数 C(4)
 *     输入受限双端队列能产生的排列数 = 22（只有 4 2 1 3 和 4 2 3 1 不行）
 *     输出受限双端队列能产生的排列数 = 22（只有 4 1 3 2 和 4 2 3 1 不行）
 *   22 这个数叫"大施罗德数"（Large Schroeder Number），
 *   数列是 1, 2, 6, 22, 90, 394 ...，双端队列的排列数正好是它。
 *   注意：双端队列比栈自由，所以能产生的排列一定【不少于】栈。
 *
 * ------------------------------------------------------------
 * 代码里的核心思想：回溯搜索
 * ------------------------------------------------------------
 *
 * 把"当前状态"定义为四个量：
 *   next    —— 下一个待入队的数字（从 1 到 n，入到 n+1 就没得入了）
 *   deque   —— 当前双端队列里的元素（用一个小小的结构体表示）
 *   outpos  —— 目标序列 target 已经匹配到第几个了
 *   kind    —— 结构类型，决定允许哪些操作
 *
 * 每一步尝试所有合法操作（入前端 / 入后端 / 出前端 / 出后端），
 * 递归下去；任何一条路径能走到 outpos == n，就说明目标序列可产生。
 *
 * 【★ 一个非常容易踩的编程坑（本文件第一版就踩了）★】
 *
 * 最开始我用一个全局数组 buf[] 来当双端队列，用 l、r 两个下标标记范围，
 * 递归时只把 l、r 作为参数往下传，不复制数组内容。
 * 结果出现了"祖先状态被污染"的 bug：
 *
 *   假设某层状态是 deque=[1]（占着 buf[10]），
 *   它往深处搜索时，某条更深的路径先出队腾空了，
 *   然后再 push_front 一个新元素，写到了 buf[10]，
 *   正好把祖先那一层的 1 覆盖掉了！
 *   等 dfs 回溯回来，祖先那一层再读 buf[10]，读到的已经是别人的值。
 *
 * 这种 bug 在 408 手算时不会出现，但在写程序时非常常见，
 * 本质原因是"递归的不同分支共用同一块存储"。
 *
 * 【正确做法】每次递归时把整个 deque 结构体【按值拷贝】一份传下去，
 * 这样每个分支都有自己独立的一份，互不干扰。
 * 代价是每层复制一次数组，但 n 很小，完全无所谓。
 * 这也叫"用拷贝换正确性"。
 *
 * 【编译运行】
 *   C:/msys64/ucrt64/bin/gcc.exe -std=c99 -Wall -Wextra 07_deque.c -o 07_deque.exe
 *   ./07_deque.exe
 * ============================================================
 */

#include <stdio.h>

#define MAXN 10         /* 支持的最大 n */
#define BUFCAP (2 * MAXN)

/*
 * 三种"受限线性结构"的类型编号
 * 用枚举比用魔法数字 0/1/2 可读性好得多。
 */
typedef enum {
    KIND_STACK = 0,         /* 栈：只能在一端进出 */
    KIND_IN_RESTRICTED = 1, /* 输入受限双端队列：只允许一端进，两端出 */
    KIND_OUT_RESTRICTED = 2 /* 输出受限双端队列：两端进，只允许一端出 */
} Kind;

/*
 * Deque —— 用一个定长数组模拟的双端队列
 *
 * a[] —— 真正装元素的缓冲区
 * l   —— 左边界（前端），元素从 a[l] 开始
 * r   —— 右边界（后端）的后一位，元素到 a[r-1] 结束
 *
 * 队列里的元素就是 a[l] ~ a[r-1]，元素个数 = r - l。
 *   l == r 表示空。
 *
 * 为什么数组要开 2*MAXN 这么大？
 * 因为 push_front 会让 l 向左移动。我们从中间（下标 MAXN）开始，
 * 最多左移 MAXN 次也不会越界。这是一种"预留两头空间"的懒办法，
 * 好处是【完全不用处理环形回绕】，代码最简单。
 * 如果只开 MAXN 大小，就得像 04 文件那样搞 % 取模，麻烦。
 */
typedef struct {
    int a[BUFCAP];
    int l;
    int r;
} Deque;

static int n_global;            /* 当前测试的 n */
static int target_global[MAXN]; /* 当前要判定的目标序列 */

/*
 * dfs —— 深度优先搜索，判断能否凑出目标序列
 *
 * 参数：
 *   next   —— 下一个要入队的数字
 *   d      —— 当前双端队列【按值传递】，每个分支各有一份，互不影响
 *   outpos —— 目标序列已匹配的个数
 *   kind   —— 结构类型
 *
 * 返回：1 能凑出，0 不能
 *
 * 【为什么 d 要按值传？】
 * 见文件头"★ 一个非常容易踩的编程坑 ★"那段。
 * 按值传 = 每次递归自动复制一份，分支之间不会互相覆盖。
 *
 * 【递归一定会停吗？】
 * 每次递归调用，要么 next 加一（入队），要么 outpos 加一（出队），
 * 两个量都只增不减、且有上界 n，所以最多递归 2n 层，
 * 不存在死循环。
 */
static int dfs(int next, Deque d, int outpos, Kind kind)
{
    /* 成功条件：目标序列全部凑出来了 */
    if (outpos == n_global) {
        return 1;
    }

    /* ============ 尝试所有"入队"操作 ============ */

    if (next <= n_global) {
        /*
         * ① 入后端（push_back）：
         *    栈、输入受限、输出受限【都允许】。
         *    因为我们约定"右端"是那个所有人都有的保底可插入端。
         *
         *    新状态 nd 是 d 的一份拷贝，改动 nd 不会影响 d。
         */
        Deque nd = d;
        nd.a[nd.r] = next;
        nd.r++;
        if (dfs(next + 1, nd, outpos, kind)) {
            return 1;
        }

        /*
         * ② 入前端（push_front）：
         *    只有【输出受限】允许两端插入。
         *    栈和输入受限都只能在右端插入，所以这里排除掉。
         */
        if (kind == KIND_OUT_RESTRICTED) {
            Deque nd2 = d;
            nd2.a[nd2.l - 1] = next;
            nd2.l--;
            if (dfs(next + 1, nd2, outpos, kind)) {
                return 1;
            }
        }
    }

    /* ============ 尝试所有"出队"操作 ============ */

    if (d.l < d.r) {        /* 队列非空才可能出队 */
        /*
         * ③ 出前端（pop_front）：
         *    双端队列（输入受限、输出受限）都允许在前端出。
         *    但【栈】不允许——栈只能在一端进出，我们约定那一端是"后端"，
         *    所以栈不能从前端出，否则它就成了双端队列。
         */
        if (kind != KIND_STACK) {
            if (d.a[d.l] == target_global[outpos]) {
                Deque nd = d;
                nd.l++;
                if (dfs(next, nd, outpos + 1, kind)) {
                    return 1;
                }
            }
        }

        /*
         * ④ 出后端（pop_back）：
         *    栈允许（栈顶就是这一端）；
         *    输入受限允许（两端都能出）；
         *    输出受限【不允许】（只能在前端出）。
         */
        if (kind != KIND_OUT_RESTRICTED) {
            if (d.a[d.r - 1] == target_global[outpos]) {
                Deque nd = d;
                nd.r--;
                if (dfs(next, nd, outpos + 1, kind)) {
                    return 1;
                }
            }
        }
    }

    return 0;
}

/*
 * CanProduce —— 对外接口：判断 kind 结构能否产生 target 序列
 *
 * 参数：n 序列长度；target 目标序列；kind 结构类型
 * 返回：1 能，0 不能
 *
 * 初始状态：next = 1（从 1 开始入），队列空（l = r = MAXN），outpos = 0。
 */
int CanProduce(int n, const int *target, Kind kind)
{
    if (n <= 0 || n > MAXN) {
        return 0;
    }

    n_global = n;
    for (int i = 0; i < n; i++) {
        target_global[i] = target[i];
    }

    Deque d;
    d.l = MAXN;
    d.r = MAXN;

    return dfs(1, d, 0, kind);
}

/* 全局统计变量：记录三种结构各能产生多少种排列 */
static int cnt_stack = 0;
static int cnt_in = 0;
static int cnt_out = 0;

/*
 * JudgeOne —— 判定一个排列，并打印每一类结构的结果
 */
void JudgeOne(const int *perm, int n)
{
    int s = CanProduce(n, perm, KIND_STACK);
    int a = CanProduce(n, perm, KIND_IN_RESTRICTED);
    int b = CanProduce(n, perm, KIND_OUT_RESTRICTED);

    printf("  ");
    for (int i = 0; i < n; i++) {
        printf("%d", perm[i]);
        if (i != n - 1) {
            printf(" ");
        }
    }
    printf("   |  栈:%-3s  输入受限:%-3s  输出受限:%-3s\n",
           s ? "OK" : "NO", a ? "OK" : "NO", b ? "OK" : "NO");

    cnt_stack += s;
    cnt_in += a;
    cnt_out += b;
}

/*
 * 递归生成 1..n 的全排列，对每个排列调用 JudgeOne
 *
 * 参数：
 *   perm  —— 当前正在构造的排列
 *   used  —— used[v] 表示数字 v 是否已被用过（v 从 1 到 n）
 *   depth —— 已经填了几个位置
 *   n     —— 总长度
 */
void GeneratePerm(int *perm, int *used, int depth, int n)
{
    if (depth == n) {
        JudgeOne(perm, n);
        return;
    }

    for (int v = 1; v <= n; v++) {
        if (!used[v]) {
            used[v] = 1;
            perm[depth] = v;
            GeneratePerm(perm, used, depth + 1, n);
            used[v] = 0;        /* 回溯：撤销选择，才能尝试别的数字 */
        }
    }
}

/*
 * Catalan —— 第 n 个卡特兰数，用来验证栈的合法排列数
 * 递推公式：C(0) = 1；C(k) = C(k-1) * 2*(2k-1) / (k+1)
 * 这个公式每一步都能整除，用整数算不会溢出（n <= 10 范围内）。
 */
long long Catalan(int n)
{
    long long c = 1;
    for (int k = 1; k <= n; k++) {
        c = c * 2 * (2 * k - 1) / (k + 1);
    }
    return c;
}

/* ============================================================
 * 主函数
 * ============================================================ */
int main(void)
{
    int perm[MAXN];
    int used[MAXN + 1];
    int n = 4;              /* 经典考题就是 n = 4 */

    printf("============================================================\n");
    printf("  07 双端队列 / 栈 的输出序列合法性判定（n = %d）\n", n);
    printf("  输入顺序固定为 1 2 3 4，判定每个输出排列是否可能\n");
    printf("============================================================\n\n");

    printf("【规则回顾】\n");
    printf("  栈              : 只有一端能进能出（后进先出）\n");
    printf("  输入受限双端队列: 只能一端【进】，两端都能【出】\n");
    printf("  输出受限双端队列: 两端都能【进】，只能一端【出】\n\n");

    printf("【逐排列判定结果】\n");
    printf("  排列    |  结构判定\n");
    printf("  --------+---------------------------------------------------\n");

    for (int i = 0; i <= n; i++) {
        used[i] = 0;
    }
    GeneratePerm(perm, used, 0, n);

    printf("\n【统计】\n");
    printf("  栈              合法排列数 = %d\n", cnt_stack);
    printf("  输入受限双端队列 合法排列数 = %d\n", cnt_in);
    printf("  输出受限双端队列 合法排列数 = %d\n", cnt_out);
    printf("  卡特兰数 C(%d) = %lld（应等于栈的合法排列数）\n", n, Catalan(n));
    if (cnt_stack == (int)Catalan(n)) {
        printf("  → 验证通过：栈的合法出栈序列数正是卡特兰数 √\n");
    } else {
        printf("  → 验证失败（程序有 bug）\n");
    }
    printf("\n");

    /* ---------------------------------------------------------
     * 逐个讲解几个典型例子
     * --------------------------------------------------------- */
    printf("【典型例子手推】\n\n");

    int ex1[] = {1, 2, 3, 4};
    printf("  例子1: 1 2 3 4\n");
    printf("    栈：push1 pop1 push2 pop2 push3 pop3 push4 pop4 → 得到 1 2 3 4 √\n");
    printf("    判定：栈=%s\n\n", CanProduce(4, ex1, KIND_STACK) ? "合法" : "不合法");

    int ex2[] = {4, 3, 2, 1};
    printf("  例子2: 4 3 2 1\n");
    printf("    栈：push1 push2 push3 push4，再连续 pop 四次 → 4 3 2 1 √\n");
    printf("    判定：栈=%s\n\n", CanProduce(4, ex2, KIND_STACK) ? "合法" : "不合法");

    int ex3[] = {4, 1, 2, 3};
    printf("  例子3: 4 1 2 3（经典陷阱）\n");
    printf("    栈：要第一个输出 4，必须先 push1 push2 push3 push4，此时栈里\n");
    printf("        从上到下是 4,3,2,1。pop 出 4 后，栈顶是 3。\n");
    printf("        下一个想要的是 1，但 1 在栈底，上面压着 2、3，出不来。\n");
    printf("        所以栈【不可能】得到 4 1 2 3。\n");
    printf("    判定：栈=%s\n", CanProduce(4, ex3, KIND_STACK) ? "合法" : "不合法");
    printf("          输入受限=%s（前端出队不受限，可以先把 1 从前面取出来）\n",
           CanProduce(4, ex3, KIND_IN_RESTRICTED) ? "合法" : "不合法");
    printf("          输出受限=%s\n\n", CanProduce(4, ex3, KIND_OUT_RESTRICTED) ? "合法" : "不合法");

    int ex4[] = {3, 1, 4, 2};
    printf("  例子4: 3 1 4 2\n");
    printf("    判定：栈=%s  输入受限=%s  输出受限=%s\n\n",
           CanProduce(4, ex4, KIND_STACK) ? "合法" : "不合法",
           CanProduce(4, ex4, KIND_IN_RESTRICTED) ? "合法" : "不合法",
           CanProduce(4, ex4, KIND_OUT_RESTRICTED) ? "合法" : "不合法");

    int ex5[] = {4, 2, 1, 3};
    printf("  例子5: 4 2 1 3（输入受限的死角）\n");
    printf("    判定：栈=%s  输入受限=%s  输出受限=%s\n\n",
           CanProduce(4, ex5, KIND_STACK) ? "合法" : "不合法",
           CanProduce(4, ex5, KIND_IN_RESTRICTED) ? "合法" : "不合法",
           CanProduce(4, ex5, KIND_OUT_RESTRICTED) ? "合法" : "不合法");

    printf("【解题口诀】判断栈的输出序列是否合法：\n");
    printf("  在输出序列中，如果存在下标 i<j<k 使得 a[k] < a[i] < a[j]\n");
    printf("  （也就是出现 '大 ... 小 ... 中' 这种三元组，比如 3 ... 1 ... 2），\n");
    printf("  就一定不合法。这是 408 快速判断的经典技巧。\n");
    printf("  反例：4 1 2 3 里有 4>1<2 且 1<2<4，属于'大-小-中'，不合法。\n");

    printf("\n============================================================\n");
    printf("  演示结束\n");
    printf("============================================================\n");
    return 0;
}
