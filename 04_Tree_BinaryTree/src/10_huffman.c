/*
 * ============================================================
 * 10_huffman.c —— 哈夫曼树构造 + 哈夫曼编码 + WPL 计算
 * ============================================================
 *
 * 【这个文件在学什么？】
 * 哈夫曼树是 408 的必考内容，几乎每年都有：
 * 要么让你画哈夫曼树、要么算 WPL、要么求某个字符的编码长度。
 *
 * 【核心概念：带权路径长度 WPL】
 *   - 结点的【路径长度】：从根到该结点经过的【边数】
 *   - 结点的【带权路径长度】：权值 × 路径长度
 *   - 树的【WPL】：所有【叶子结点】的带权路径长度之和
 *
 *   WPL = Σ (wi × li)
 *
 * 【生活比喻：聪明的考试分数表】
 * 假设你要给 5 个学生分别用 0/1 串来编号，成绩好的（出现频率高的）
 * 应该用【短编号】，成绩差的用【长编号】。
 * 这样"平均长度"最短 —— 这就是哈夫曼树在做的事。
 * 它是"让总成本最小"的贪心算法。
 *
 * 【哈夫曼树的构造（必须背下来，5 步）】
 *   ① 把 n 个权值看成 n 棵只有根的树（森林）。
 *   ② 从森林里挑出【两个根权值最小】的树。
 *   ③ 造一个新结点，权值 = 两者之和，把这两棵树分别作为它的左右子树。
 *   ④ 把新树放回森林。
 *   ⑤ 重复 ②~④，直到森林里只剩一棵树。这棵树就是哈夫曼树。
 *
 * 【关键性质】
 *   - 没有度为 1 的结点（严格二叉树）：n0 = n2 + 1，总共有 2n-1 个结点
 *   - 权值越大的叶子离根越近
 *   - 哈夫曼树【不唯一】（左右孩子交换还是哈夫曼树），但 WPL 唯一且最小
 *
 * 【本文件的两个例子】
 *   例 1：权值 {5, 29, 7, 8, 14, 23, 3, 11}（408 经典例题，n=8）
 *   例 2：权值 {1, 2, 3, 4, 5}（手算友好的小例子）
 *
 * 编译运行：
 *   gcc -std=c99 -Wall -Wextra 10_huffman.c -o 10_huffman.exe
 *   ./10_huffman.exe
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#define MAXN 50                  /* 最多 50 个叶子 */

/*
 * HTNode —— 哈夫曼树的结点（用【静态数组】存，不用指针！）
 *
 * weight ：权值
 * parent ：双亲下标；0 表示"还没有双亲"
 * lchild ：左孩子下标；0 表示没有
 * rchild ：右孩子下标；0 表示没有
 *
 * 【为什么用数组不用指针？】
 * 哈夫曼树建好之后结构固定，不再增删，
 * 用数组存"下标"比指针更省事（特别是"找双亲"这一步要频繁用），
 * 而且教材就是这么写的，考试也这么画。
 *
 * 【为什么下标从 1 开始？】
 * 因为 0 被用作"空"的标记。如果下标从 0 开始，"0 号结点"和"空"就分不清了。
 * 这是很常见的工程技巧（避免用 -1 这种特殊值）。
 */
typedef struct {
    int weight;
    int parent;
    int lchild;
    int rchild;
} HTNode;

/*
 * HuffmanTree —— 用数组表示整棵树
 * ht[0] 不用；ht[1..n] 是原始叶子；ht[n+1..2n-1] 是新建的内部结点。
 */
typedef HTNode HuffmanTree[2 * MAXN];

/* ============================================================
 * 一、选出两个权值最小的根
 * ============================================================ */

/*
 * SelectTwo —— 在 ht[1..n] 中挑出两个【没有双亲】且权值最小的结点
 * 参数：ht   树数组
 *       n    当前要注意的范围（1..n）
 *       s1   带回最小的那个下标
 *       s2   带回第二小的那个下标
 * 返回：无
 *
 * 【实现要点】
 *   ① 用 min1、min2 记录"当前找到的最小、次小权值"
 *   ② 遇到比 min1 更小的：把原来的 min1 挤成 min2，自己当新的 min1
 *   ③ 遇到比 min1 大但比 min2 小的：只更新 min2
 *   ④ 跳过 parent != 0 的（已经有爸爸了，不在森林里了）
 *
 * 【易错点】不能写成"先找最小删掉，再找一次最小"，
 * 那样会把同一个结点算两次。必须一趟扫描同时维护两个值。
 *
 * 【走查】权值 [5, 29, 7, 8, 14, 23, 3, 11]
 *   扫到 5：min1=5(s1=1)
 *   扫到 29：min2=29(s2=2)
 *   扫到 7：7<29 但 7>5 → min2=7(s2=3)
 *   扫到 8：8>7 → 不动
 *   扫到 14：不动
 *   扫到 23：不动
 *   扫到 3：3<5 → min1=5 挤到 min2，min1=3(s1=7)，min2=5(s2=1)
 *   扫到 11：11>5 → 不动
 *   结果：s1 = 7（权 3），s2 = 1（权 5）√
 */
void SelectTwo(const HuffmanTree ht, int n, int *s1, int *s2)
{
    int min1 = INT_MAX;          /* 最小权值 */
    int min2 = INT_MAX;          /* 次小权值 */

    *s1 = 0;
    *s2 = 0;

    for (int i = 1; i <= n; i++) {
        if (ht[i].parent != 0) {
            continue;            /* 已经有爸爸了，不在候选名单里 */
        }

        if (ht[i].weight < min1) {
            /* 比最小的还小：原来最小的退居第二 */
            min2 = min1;
            *s2 = *s1;
            min1 = ht[i].weight;
            *s1 = i;
        } else if (ht[i].weight < min2) {
            /* 只比第二小的小 */
            min2 = ht[i].weight;
            *s2 = i;
        }
    }
}

/* ============================================================
 * 二、构造哈夫曼树
 * ============================================================ */

/*
 * CreateHuffmanTree —— 由 n 个权值构造哈夫曼树
 * 参数：ht     输出参数，建好的树
 *       w[]    权值数组（w[0..n-1]）
 *       n      叶子个数
 * 返回：1 成功，0 失败
 *
 * 【数组布局】
 *   下标 1 ~ n      ：n 个叶子（初始森林）
 *   下标 n+1 ~ 2n-1 ：n-1 个新建的内部结点
 *   总共 2n-1 个结点
 *
 * 【主循环】
 *   for (i = n+1; i <= 2n-1; i++) {
 *       从 1..i-1 里挑两个最小的 s1、s2
 *       新结点 i 的权 = ht[s1].weight + ht[s2].weight
 *       ht[s1].parent = ht[s2].parent = i
 *       ht[i].lchild = s1; ht[i].rchild = s2
 *   }
 *
 * 【为什么范围是 1..i-1？】
 * 因为下标 i 及以后的结点还没造出来，候选只可能是已存在的结点。
 * 而已被合并的结点 parent != 0，会被 SelectTwo 自动跳过，
 * 所以直接传 i-1 作为范围即可。
 *
 * 【走查例 2：权值 {1,2,3,4,5}，n=5，共 9 个结点】
 *   初始：1(1) 2(2) 3(3) 4(4) 5(5)
 *   i=6：挑 1、2 → 新结点权 3，孩子是 1、2
 *        森林：3(3) 4(4) 5(5) 6(3)
 *   i=7：挑 3、6（两个权 3）→ 新结点权 6，孩子 3、6
 *        森林：4(4) 5(5) 7(6)
 *   i=8：挑 4、5 → 新结点权 9，孩子 4、5
 *        森林：7(6) 8(9)
 *   i=9：挑 7、8 → 新结点权 15，孩子 7、8
 *   树根 = 9，权 15
 *
 *   树形：
 *                  9(15)
 *                /       \
 *             7(6)       8(9)
 *            /    \      /   \
 *          3(3)  6(3)  4(4)  5(5)
 *          /  \
 *        1(1) 2(2)
 *
 *   WPL = 1×3 + 2×3 + 3×2 + 4×2 + 5×2 = 3+6+6+8+10 = 33
 */
int CreateHuffmanTree(HuffmanTree ht, const int w[], int n)
{
    if (n <= 1 || n > MAXN) {
        printf("  [错误] 叶子个数必须在 2 ~ %d 之间\n", MAXN);
        return 0;
    }

    int m = 2 * n - 1;           /* 总结点数 */

    /* ① 初始化所有结点：parent/lchild/rchild 全为 0 */
    for (int i = 1; i <= m; i++) {
        ht[i].weight = 0;
        ht[i].parent = 0;
        ht[i].lchild = 0;
        ht[i].rchild = 0;
    }

    /* ② 填叶子的权值 */
    for (int i = 1; i <= n; i++) {
        ht[i].weight = w[i - 1];
    }

    /* ③ 反复合并，造出 n-1 个内部结点 */
    for (int i = n + 1; i <= m; i++) {
        int s1 = 0, s2 = 0;
        SelectTwo(ht, i - 1, &s1, &s2);

        if (s1 == 0 || s2 == 0) {
            printf("  [错误] 第 %d 步找不到两个可合并的结点\n", i - n);
            return 0;
        }

        ht[i].weight = ht[s1].weight + ht[s2].weight;
        ht[i].lchild = s1;
        ht[i].rchild = s2;
        ht[s1].parent = i;
        ht[s2].parent = i;
    }

    return 1;
}

/* ============================================================
 * 三、打印树
 * ============================================================ */

/*
 * PrintHTTable —— 打印哈夫曼树的存储表
 * 参数：ht、m（总结点数）
 * 返回：无
 *
 * 这张表就是考试时你要画的东西，看清楚每个结点的 parent 和两个孩子。
 */
void PrintHTTable(const HuffmanTree ht, int m, int n)
{
    printf("  下标 | weight | parent | lchild | rchild | 类型\n");
    printf("  -----+--------+--------+--------+--------+-------\n");
    for (int i = 1; i <= m; i++) {
        printf("  %4d | %6d | %6d | %6d | %6d | %s\n",
               i, ht[i].weight, ht[i].parent, ht[i].lchild, ht[i].rchild,
               (i <= n) ? "叶子" : "内部");
    }
}

/*
 * PrintHTShape —— 递归打印哈夫曼树的形状（横着打）
 * 参数：ht、root 根下标、depth
 * 返回：无
 *
 * 注意：这里 child 是【下标】不是指针，所以递归要传下标。
 * 递归终止条件：root == 0（表示空）。
 */
void PrintHTShape(const HuffmanTree ht, int root, int depth)
{
    if (root == 0) {
        return;
    }

    PrintHTShape(ht, ht[root].rchild, depth + 1);

    for (int k = 0; k < depth; k++) {
        printf("        ");
    }
    printf("%d(权%d)\n", root, ht[root].weight);

    PrintHTShape(ht, ht[root].lchild, depth + 1);
}

/* ============================================================
 * 四、生成哈夫曼编码
 * ============================================================ */

/*
 * GenerateCodes —— 为每个叶子生成哈夫曼编码
 * 参数：ht   树
 *       n    叶子个数
 *       codes 输出：codes[i] 是第 i 个叶子（下标 i+1）的编码字符串
 *             注意调用者要先为 codes[i] 分配 n+1 字节
 * 返回：无
 *
 * 【核心思路：从叶子往根走，再倒过来】
 * 为什么不能从根往下走？因为你不知道每个叶子的编码长度，
 * 而且从根往叶子走需要回溯。
 * 从叶子往根走最简单：
 *   ① 从叶子出发，看它是爸爸的左孩子还是右孩子
 *      左 → 记 '0'；右 → 记 '1'
 *   ② 走到爸爸，重复 ①，直到根（parent == 0）
 *   ③ 这时记下的是【逆序】的编码，把它反转过来就是答案
 *
 * 【生活比喻】从家门口一路往村委会走，每过一个路口就记"左转/右转"，
 * 走到底之后把记录倒过来念，就是从村委会到你家的路线。
 *
 * 【走查】例 2 里下标 1（权 1）：
 *   1 是 6 的左孩子 → 记 0，到 6
 *   6 是 7 的左孩子 → 记 1，到 7  （此时串是 "01"，逆序的）
 *   7 是 9 的左孩子 → 记 1，到 9  （"011"）
 *   9 是根 → 停
 *   反转 "011" → "110"
 *   所以权 1 的编码是 110，长度 3 √（和 WPL 计算里的 l=3 对得上）
 */
void GenerateCodes(const HuffmanTree ht, int n, char *codes[])
{
    char buf[2 * MAXN];          /* 临时缓冲区，最长编码不会超过 n */

    for (int i = 1; i <= n; i++) {
        int len = 0;
        int cur = i;
        int p = ht[cur].parent;

        /* ① 从叶子往根走，边走边记 */
        while (p != 0) {
            if (ht[p].lchild == cur) {
                buf[len++] = '0';       /* 我是左孩子 → 0 */
            } else {
                buf[len++] = '1';       /* 我是右孩子 → 1 */
            }
            cur = p;
            p = ht[cur].parent;
        }

        /* ② 反转，写入结果 */
        for (int k = 0; k < len; k++) {
            codes[i][k] = buf[len - 1 - k];
        }
        codes[i][len] = '\0';
    }
}

/*
 * CalcWPL —— 计算哈夫曼树的 WPL
 * 参数：ht、n
 * 返回：WPL
 *
 * 【算法一】逐个叶子算：WPL = Σ 权值 × 深度
 * 深度 = 从叶子走到根的步数（边的条数）。
 */
int CalcWPL(const HuffmanTree ht, int n)
{
    int wpl = 0;

    for (int i = 1; i <= n; i++) {
        int depth = 0;
        int p = ht[i].parent;
        while (p != 0) {
            depth++;
            p = ht[p].parent;
        }
        wpl += ht[i].weight * depth;
    }

    return wpl;
}

/*
 * CalcWPLByInternal —— 用"内部结点权值之和"算 WPL
 * 参数：ht、n
 * 返回：WPL
 *
 * 【这是最省事的算法，也是重要性质】
 *   WPL = 所有【非叶子结点】的权值之和
 *
 * 【为什么？】每个叶子的权值，在它往根走的每一步都会被"计入一次"，
 * 走了几步（深度）就计入几次。而每一步经过的正是某个内部结点。
 * 把所有内部结点的权值加起来，正好等于"每个叶子被重复计入深度次"。
 *
 * 例 2 验证：内部结点是 6(3)、7(6)、8(9)、9(15)
 *   3 + 6 + 9 + 15 = 33 √ 和逐个叶子算的一样
 *
 * 【考场用法】老师让你算 WPL，你可以先把所有内部结点的权值加起来，
 * 又快又不容易错。
 */
int CalcWPLByInternal(const HuffmanTree ht, int n)
{
    int sum = 0;
    for (int i = n + 1; i <= 2 * n - 1; i++) {
        sum += ht[i].weight;
    }
    return sum;
}

/*
 * CheckPrefix —— 检查编码是否满足"前缀性质"
 * 参数：codes[]、n
 * 返回：1 满足，0 不满足
 *
 * 【前缀性质】任何一个编码都不是另一个编码的前缀。
 * 这是"解码不歧义"的保证：
 *   如果 A = "0"，B = "01"，那么收到 "01" 时，到底是 A 后面跟个 1，还是 B？
 *   分不清 → 无法解码。
 * 哈夫曼编码天生满足前缀性质，因为所有字符都在【叶子】上，
 * 没有一个字符是另一个字符的祖先。
 *
 * 【检查方法】两两比较，看短的是否是长的前缀。
 */
int CheckPrefix(char *codes[], int n)
{
    for (int i = 1; i <= n; i++) {
        for (int j = 1; j <= n; j++) {
            if (i == j) {
                continue;
            }
            int li = (int)strlen(codes[i]);
            int lj = (int)strlen(codes[j]);
            if (li <= lj && strncmp(codes[i], codes[j], (size_t)li) == 0) {
                return 0;               /* codes[i] 是 codes[j] 的前缀 → 违规 */
            }
        }
    }
    return 1;
}

/* ============================================================
 * 五、一个完整的演示流程
 * ============================================================ */

/*
 * RunDemo —— 跑一整个"建树 → 编码 → 算 WPL"的流程
 * 参数：w[]、n、名字
 * 返回：无
 *
 * 把重复逻辑抽出来，两个例子共用。
 */
void RunDemo(const int w[], int n, const char *title)
{
    HuffmanTree ht;
    char *codes[MAXN + 1];

    printf("==================================================\n");
    printf("  %s\n", title);
    printf("==================================================\n\n");

    printf("【1】原始权值：");
    for (int i = 0; i < n; i++) {
        printf("%d ", w[i]);
    }
    printf("（共 %d 个）\n\n", n);

    if (!CreateHuffmanTree(ht, w, n)) {
        return;
    }

    int m = 2 * n - 1;

    printf("【2】哈夫曼树的存储表（共 %d = 2×%d-1 个结点）\n", m, n);
    PrintHTTable(ht, m, n);
    printf("\n");

    printf("【3】树形（横着看，顺时针转 90 度）：\n");
    PrintHTShape(ht, m, 1);      /* 最后一个结点 2n-1 一定是根 */
    printf("\n");

    printf("【4】每个叶子的哈夫曼编码\n");

    /* 分配编码缓冲区：最长的编码最多 n-1 位，+1 放 '\0' */
    int ok = 1;
    for (int i = 1; i <= n; i++) {
        codes[i] = (char *)malloc((size_t)n + 1);
        if (codes[i] == NULL) {
            printf("  [错误] 内存分配失败\n");
            ok = 0;
            break;
        }
        codes[i][0] = '\0';
    }

    if (!ok) {
        for (int i = 1; i <= n; i++) {
            free(codes[i]);          /* free(NULL) 是安全的 */
        }
        return;
    }

    GenerateCodes(ht, n, codes);

    for (int i = 1; i <= n; i++) {
        printf("  权值 %-3d → 编码 %-8s （长度 %d）\n",
               ht[i].weight, codes[i], (int)strlen(codes[i]));
    }
    printf("\n");

    printf("【5】WPL 计算（两种算法互相验证）\n");
    int wpl1 = CalcWPL(ht, n);
    int wpl2 = CalcWPLByInternal(ht, n);
    printf("  算法一（逐个叶子：Σ 权×深度） = %d\n", wpl1);
    printf("  算法二（内部结点权值之和）     = %d\n", wpl2);
    printf("  %s\n\n", (wpl1 == wpl2) ? "两者相等，计算正确 √" : "两者不等，出错了 ×");

    printf("【6】编码总长度 = Σ(权值 × 编码长度)\n");
    int totalBits = 0;
    for (int i = 1; i <= n; i++) {
        totalBits += ht[i].weight * (int)strlen(codes[i]);
    }
    printf("  总长度 = %d 位，这正好等于 WPL = %d\n\n", totalBits, wpl1);

    printf("【7】前缀性质检查\n");
    printf("  %s\n", CheckPrefix(codes, n) ? "满足前缀性质 √（任何一个编码都不是别人的前缀）"
                                          : "违反前缀性质 ×");
    printf("\n");

    printf("【8】平均码长 = WPL / 总权值\n");
    int totalW = 0;
    for (int i = 0; i < n; i++) {
        totalW += w[i];
    }
    printf("  总权值 = %d，平均码长 = %.3f 位/字符\n\n",
           totalW, (double)wpl1 / (double)totalW);

    for (int i = 1; i <= n; i++) {
        free(codes[i]);
        codes[i] = NULL;
    }
    printf("\n");
}

/* ============================================================
 * 六、测试
 * ============================================================ */
int main(void)
{
    printf("========== 哈夫曼树与哈夫曼编码 ==========\n\n");

    /* 例 1：408 经典例题 */
    int w1[] = {5, 29, 7, 8, 14, 23, 3, 11};
    RunDemo(w1, 8, "例 1：权值 {5, 29, 7, 8, 14, 23, 3, 11}（n = 8）");

    /* 例 2：手算小例子 */
    int w2[] = {1, 2, 3, 4, 5};
    RunDemo(w2, 5, "例 2：权值 {1, 2, 3, 4, 5}（n = 5）");

    /* ---------- 收尾：几个必须记住的结论 ---------- */
    printf("==================================================\n");
    printf("  哈夫曼树必背结论\n");
    printf("==================================================\n");
    printf("  ① 构造方法：每次挑【两个权值最小】的树合并，重复 n-1 次\n");
    printf("  ② 结点总数：2n-1（n 个叶子 + n-1 个内部结点）\n");
    printf("  ③ 没有度为 1 的结点：n1 = 0，所以 n0 = n2 + 1\n");
    printf("     验证：n0 = n，n2 = n-1，n = (n-1) + 1 √\n");
    printf("  ④ WPL = Σ(权值×深度) = 所有【内部结点权值】之和\n");
    printf("  ⑤ 哈夫曼树不唯一（左右可互换），但 WPL 唯一且最小\n");
    printf("  ⑥ 哈夫曼编码是【前缀码】：任何编码都不是另一个的前缀\n");
    printf("  ⑦ 权值越大，编码越短；权值越小，编码越长\n");
    printf("  ⑧ 编码长度 = 该叶子在树中的深度\n\n");

    printf("========== 演示结束 ==========\n");
    return 0;
}
