/*
 * ============================================================
 * 12_kmp.c —— 字符串模式匹配：BF 朴素算法 + KMP + next/nextval
 * ============================================================
 *
 * 【这个文件在学什么？】
 * 在主串 S 里找模式串 P 第一次出现的位置，这叫【模式匹配】。
 * 比如在文章里搜关键词、在 DNA 里找片段，都是这个问题。
 *
 * 【BF（Brute Force，暴力）算法】
 * 把 P 对准 S 的第 1 个位置，逐字符比；
 * 不一样就把 P 往右挪一格，从头再比。
 * 最坏情况 O(n*m)，比如 S = "aaaaab"，P = "aaab"，
 * 每次都在最后一位失败，前面的字符白比了。
 *
 * 【生活比喻】
 * 拿一张透明卡片（模式串）盖在纸上（主串），一个字一个字对；
 * 对不上就把卡片往右挪一格，重新从卡片第一个字对起。
 * 前面已经对上的内容完全浪费了——这就是 BF 的笨地方。
 *
 * 【KMP 的聪明之处】
 * KMP 三位作者 Knuth、Morris、Pratt。
 * 它的核心观察是：某次失配时，已经匹配上的那一段前缀，
 * 我们其实是知道的。利用这段信息，可以让模式串"多滑几步"，
 * 而且主串指针【永不回退】。
 *
 * 关键工具是 next 数组：
 *     next[j] = 模式串前 j 个字符中，最长相等前后缀的长度
 *               （规定 next[0] = -1）
 *
 * 失配时执行 j = next[j]，相当于：
 *     "主串不动，模式串向右滑到下一个可能匹配的位置"。
 *
 * 【手工求 next 的口诀】
 *   看 p[0..j-1] 这一段，找最长的"前缀 == 后缀"，
 *   长度就是 next[j]。注意前缀不能是整段本身。
 *
 *   以 P = "abaabcac" 为例：
 *     j=0: 规定 next[0] = -1
 *     j=1: "a"        最长相等前后缀长度 0  → 0
 *     j=2: "ab"       0                      → 0
 *     j=3: "aba"      "a" 长度 1             → 1
 *     j=4: "abaa"     "a" 长度 1             → 1
 *     j=5: "abaab"    "ab" 长度 2            → 2
 *     j=6: "abaabc"   0                      → 0
 *     j=7: "abaabca"  "a" 长度 1             → 1
 *   所以 next = {-1, 0, 0, 1, 1, 2, 0, 1}
 *
 * 【nextval 优化】
 * 如果 p[j] == p[next[j]]，那么按 next 滑过去之后，
 * 第一次比较必然还是失败，白比一次。
 * 于是令 nextval[j] = nextval[next[j]]，跳过这种必然失败。
 * 本题 nextval = {-1, 0, -1, 1, 0, 2, -1, 1}
 *
 * 【为什么 KMP 是 O(n+m)？】
 * 主串指针 i 只增不减，最多走 n 步；
 * 模式串指针 j 每次失配最多回退到 next[j] 且 j 的总增量不超过 n，
 * 均摊下来 j 的回退次数也是 O(n)。
 * 预处理 next 是 O(m)，匹配是 O(n)，合计 O(n+m)。
 *
 * 【编译运行】
 *   gcc -std=c99 -Wall -Wextra 12_kmp.c -o 12_kmp.exe
 *   ./12_kmp.exe
 * ============================================================
 */

#include <stdio.h>
#include <string.h>

/* ============================================================
 * 一、BF 朴素匹配
 * ============================================================
 *
 * 参数：s 主串，p 模式串，cmp 带回字符比较次数
 * 返回：第一次匹配的下标；失败返回 -1
 *
 * 【两层循环】
 *   外层 i：模式串在主干上的起始位置，从 0 试到 n-m；
 *   内层 j：逐字符比较。
 *   一旦失配，i 回退到 i+1（注意：主串指针回退了！），j 归零。
 */
int BF_Search(const char *s, const char *p, int *cmp)
{
    int n = (int)strlen(s);
    int m = (int)strlen(p);
    int i, j;

    *cmp = 0;

    for (i = 0; i <= n - m; i++) {
        for (j = 0; j < m; j++) {
            (*cmp)++;
            if (s[i + j] != p[j]) {
                break;              /* 失配，换下一个起点 */
            }
        }
        if (j == m) {
            return i;               /* 整个模式串都比完了 */
        }
    }

    return -1;
}

/* ============================================================
 * 二、求 next 数组
 * ============================================================
 *
 * 参数：p 模式串，next 输出数组（长度至少 strlen(p)）
 *
 * 【代码怎么理解？】
 *   i 是"当前正在求 next 的位置"，j 是"候选的最长前后缀长度"。
 *   - p[i] == p[j]：前后缀又对上一个字符，i、j 同时后移，
 *     next[i] = j；
 *   - 不相等：j 回退到 next[j]，继续找更短的前后缀；
 *   - j == -1：退无可退，next[i] = 0，i 前进。
 *
 * 【注意】循环条件是 i < n-1，因为每次先 i++ 再赋值 next[i]，
 * 当 i 走到 n-1 时正好把最后一个位置填完。
 */
void GetNext(const char *p, int next[])
{
    int n = (int)strlen(p);
    int i = 0;
    int j = -1;

    next[0] = -1;

    while (i < n - 1) {
        if (j == -1 || p[i] == p[j]) {
            i++;
            j++;
            next[i] = j;            /* 前 i+1 个字符的最长相等前后缀 */
        } else {
            j = next[j];            /* 回退，找更短的候选 */
        }
    }
}

/* ============================================================
 * 三、求 nextval 数组（优化版）
 * ============================================================
 *
 * 在 next 的基础上多判断一步：
 *   如果 p[i] == p[j]，那么滑到 j 之后必然再次失配，
 *   所以直接继承 nextval[j]，一步跳到底。
 *
 * 【举例】P = "aaaab"，next = {-1,0,1,2,3}，
 *   nextval = {-1,-1,-1,-1,3}：
 *   前四个 a 失配时都直接跳到 -1，不用一个一个试。
 */
void GetNextval(const char *p, int nextval[])
{
    int n = (int)strlen(p);
    int i = 0;
    int j = -1;

    nextval[0] = -1;

    while (i < n - 1) {
        if (j == -1 || p[i] == p[j]) {
            i++;
            j++;
            if (p[i] != p[j]) {
                nextval[i] = j;         /* 不同，保留 j */
            } else {
                nextval[i] = nextval[j];/* 相同，继承更早的跳转 */
            }
        } else {
            j = nextval[j];
        }
    }
}

/* ============================================================
 * 四、KMP 匹配
 * ============================================================
 *
 * 参数：s 主串，p 模式串，next 数组，cmp 带回比较次数
 * 返回：第一次匹配下标；失败 -1
 *
 * 【最精髓的一行】
 *       else j = next[j];
 * 主串指针 i 一动不动，只把模式串往右滑。
 *
 * 【j == -1 是什么意思？】
 * 表示模式串第一个字符就和当前主串字符对不上，
 * 这时 i 前进一格，j 归零，相当于整体右移一位。
 */
int KMP_Search(const char *s, const char *p, const int next[], int *cmp)
{
    int n = (int)strlen(s);
    int m = (int)strlen(p);
    int i = 0;
    int j = 0;

    *cmp = 0;

    while (i < n && j < m) {
        (*cmp)++;
        if (j == -1 || s[i] == p[j]) {
            i++;
            j++;
        } else {
            j = next[j];            /* 主串不回退，模式串右滑 */
        }
    }

    if (j >= m) {
        return i - m;               /* 匹配起点 */
    }
    return -1;
}

/* ============================================================
 * 五、辅助打印
 * ============================================================ */

/* 打印 next / nextval 数组，同时标出每个位置的含义 */
void PrintNextTable(const char *p, const int next[], const int nextval[])
{
    int n = (int)strlen(p);
    int i;

    printf("  下标 j ：");
    for (i = 0; i < n; i++) {
        printf("%4d", i);
    }
    printf("\n  字符 p ：");
    for (i = 0; i < n; i++) {
        printf("%4c", p[i]);
    }
    printf("\n  next   ：");
    for (i = 0; i < n; i++) {
        printf("%4d", next[i]);
    }
    printf("\n  nextval：");
    for (i = 0; i < n; i++) {
        printf("%4d", nextval[i]);
    }
    printf("\n\n");

    printf("  逐个位置解释（next[j] = 前 j 个字符的最长相等前后缀长度）：\n");
    for (i = 0; i < n; i++) {
        if (i == 0) {
            printf("    j=0：规定 next[0] = -1，作为\"退无可退\"的标志\n");
        } else {
            printf("    j=%d：\"%.*s\" 的最长相等前后缀长度 = %d\n",
                   i, i, p, next[i]);
        }
    }
    printf("\n");
}

/* 打印所有匹配位置（允许重叠） */
void PrintAllMatches(const char *s, const char *p, const int next[])
{
    int n = (int)strlen(s);
    int m = (int)strlen(p);
    int i = 0;
    int j = 0;
    int found = 0;

    while (i < n) {
        if (j == -1 || s[i] == p[j]) {
            i++;
            j++;
            if (j == m) {
                printf("    匹配位置：下标 %d\n", i - m);
                found = 1;
                j = next[j - 1];    /* 继续找下一个（允许重叠） */
                if (j < 0) {
                    j = 0;
                }
            }
        } else {
            j = next[j];
        }
    }

    if (!found) {
        printf("    没有匹配\n");
    }
}

/* ============================================================
 * 六、主函数
 * ============================================================ */
int main(void)
{
    const char *s = "acabaabaabcacaabc";
    const char *p = "abaabcac";
    int next[64];               /* 模式串最长 64，够用 */
    int nextval[64];
    int cmpBF, cmpKMP, idxBF, idxKMP;

    printf("========== 字符串模式匹配 BF vs KMP ==========\n\n");
    printf("主串 S = \"%s\"（长度 %d）\n", s, (int)strlen(s));
    printf("模式 P = \"%s\"（长度 %d）\n\n", p, (int)strlen(p));

    /* ---------- 1. 求 next 与 nextval ---------- */
    GetNext(p, next);
    GetNextval(p, nextval);

    printf("【1】next 与 nextval\n");
    PrintNextTable(p, next, nextval);

    /* ---------- 2. BF ---------- */
    printf("【2】BF 朴素匹配\n");
    idxBF = BF_Search(s, p, &cmpBF);
    if (idxBF >= 0) {
        printf("  第一次匹配下标 = %d，字符比较 %d 次\n\n", idxBF, cmpBF);
    } else {
        printf("  未找到，字符比较 %d 次\n\n", cmpBF);
    }

    /* ---------- 3. KMP ---------- */
    printf("【3】KMP 匹配\n");
    idxKMP = KMP_Search(s, p, next, &cmpKMP);
    if (idxKMP >= 0) {
        printf("  第一次匹配下标 = %d，字符比较 %d 次\n", idxKMP, cmpKMP);
    } else {
        printf("  未找到，字符比较 %d 次\n", cmpKMP);
    }
    printf("  对比：BF 比较 %d 次，KMP 比较 %d 次，节省 %d 次\n\n",
           cmpBF, cmpKMP, cmpBF - cmpKMP);

    /* ---------- 4. 所有匹配位置 ---------- */
    printf("【4】所有匹配位置（KMP 继续扫描）\n");
    PrintAllMatches(s, p, next);
    printf("\n");

    /* ---------- 5. 另一个例子：连续重复字符 ---------- */
    printf("【5】nextval 的威力：P = \"aaaab\"\n");
    {
        const char *p2 = "aaaab";
        int nx[64], nxv[64];
        int i;

        GetNext(p2, nx);
        GetNextval(p2, nxv);

        printf("  下标 ：");
        for (i = 0; i < (int)strlen(p2); i++) {
            printf("%4d", i);
        }
        printf("\n  next ：");
        for (i = 0; i < (int)strlen(p2); i++) {
            printf("%4d", nx[i]);
        }
        printf("\n  nextval：");
        for (i = 0; i < (int)strlen(p2); i++) {
            printf("%4d", nxv[i]);
        }
        printf("\n");
        printf("  可以看到 nextval 把前面几个 a 的跳转全部压成了 -1，\n");
        printf("  失配时一步回到起点，避免逐个回退。\n\n");
    }

    /* ---------- 6. 复杂度总结 ---------- */
    printf("【6】复杂度\n");
    printf("  BF ：最坏 O(n*m)，例如 S=\"aaaaab\"、P=\"aaab\"\n");
    printf("  KMP：预处理 O(m) + 匹配 O(n) = O(n+m)\n");
    printf("  KMP 的关键：主串指针 i 永不回退，next 数组提前算好。\n\n");

    printf("========== 演示结束 ==========\n");
    return 0;
}
