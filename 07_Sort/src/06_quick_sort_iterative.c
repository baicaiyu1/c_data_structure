/*
 * ============================================================
 * 06_quick_sort_iterative.c —— 快速排序的非递归实现（用栈模拟递归）
 * ============================================================
 *
 * 【这个文件在学什么？】
 * 上一节 05_quick_sort.c 里的快排是"递归"写的：
 * 函数自己调用自己，靠**系统调用栈**保存"等下还要处理哪一段"。
 *
 * 本文件要做的事是：**把系统栈换成我们自己 malloc 出来的数组栈。**
 * 这在 408 里有两个考点：
 *   ① 概念题："递归算法可以用栈改写成非递归"，为什么？
 *   ② 算法题：让你手写一个非递归快排。
 *
 * 【为什么递归可以用栈改写？】
 *   递归的本质：函数执行到一半，暂停，去处理子问题，
 *   子问题处理完再回来接着干。这就需要记住"回来以后从哪继续"。
 *   计算机是用"函数调用栈"记的：每次调用压一个栈帧，返回时弹一个。
 *   所以只要我们**手动维护一个栈**，把"待处理的区间 (low, high)"压进去，
 *   每次弹一个区间出来处理，处理完把新的两个区间压回去，
 *   就完全等价于递归 —— 而且不会因为递归太深而爆栈。
 *
 *   生活比喻：
 *     递归像"领导把活交给下属，下属再交给下属的下属……"，
 *     层层委托，每层都占着一个人（栈帧）。
 *     非递归像"领导把任务写在小纸条上放进待办盒（栈），
 *     谁有空谁拿一张出来干，干完把拆出的新任务再写纸条放回去"。
 *     盒子就是我们的数组栈。
 *
 * 【栈里存什么？】
 *   存"一个区间"：左端点 low、右端点 high。用结构体打包：
 *     typedef struct { int low, high; } Range;
 *   注意：**必须存两个下标**，只存一个不够。
 *
 * 【入栈出栈的顺序有讲究吗？】
 *   有，但只影响"先处理左半还是先处理右半"，不影响最终结果。
 *   本文件先压右半、后压左半，这样弹出时会先处理左半（后进先出），
 *   和递归版的执行顺序一致，方便对照输出。
 *
 * 【编译运行】
 *   gcc -std=c99 -Wall -Wextra 06_quick_sort_iterative.c -o 06_quick_sort_iterative.exe
 *   ./06_quick_sort_iterative.exe
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>

/* ============================================================
 * 一、栈的数据结构定义
 * ============================================================ */

/*
 * Range —— 栈里存的一个"待处理区间"
 *
 * low  ：区间左端点下标（闭区间）
 * high ：区间右端点下标（闭区间）
 */
typedef struct {
    int low;
    int high;
} Range;

/*
 * Stack —— 手写的顺序栈
 *
 * data ：指向一块 Range 数组，malloc 出来的
 * top  ：栈顶指针（指向"下一个可以放东西的位置"）
 *          所以栈里实际元素个数就是 top；
 *          元素是 data[0] ~ data[top-1]；
 *          压栈 data[top++] = x；
 *          弹栈 x = data[--top]；
 *          top == 0 表示空栈。
 * cap  ：容量（最多能放几个），用来做越界检查
 *
 * 【为什么习惯用 top 指向"下一个空位"而不是"栈顶元素"？】
 *   两种写法都对，但这种写法的好处是：
 *   空栈时 top == 0，判断"空"和"元素个数"都用同一个值，代码更短。
 *   如果 top 指向栈顶元素，空栈就得用 -1 表示，容易写错下标。
 */
typedef struct {
    Range *data;
    int top;
    int cap;
} Stack;

/* ============================================================
 * 二、栈的基本操作
 * ============================================================ */

/*
 * stackInit —— 初始化栈
 *
 * 参数：s 栈指针；cap 容量
 * 返回：1 成功，0 失败（malloc 失败）
 *
 * 【为什么容量要传进来，而不是写死？】
 *   因为快排递归树最多有 O(n) 个待处理区间同时存在（最坏情况），
 *   所以容量必须跟 n 挂钩，由调用者决定。
 */
int stackInit(Stack *s, int cap)
{
    s->data = (Range *)malloc((size_t)cap * sizeof(Range));
    if (s->data == NULL) {      /* malloc 必须检查 NULL，这是纪律 */
        printf("  [错误] 栈内存分配失败\n");
        s->cap = 0;
        s->top = 0;
        return 0;
    }
    s->top = 0;
    s->cap = cap;
    return 1;
}

/*
 * stackEmpty —— 判断栈是否为空
 * 返回：1 空，0 非空
 */
int stackEmpty(const Stack *s)
{
    return s->top == 0;
}

/*
 * stackPush —— 压栈
 *
 * 参数：s 栈；r 要压入的区间
 * 返回：1 成功，0 失败（栈满）
 *
 * 【为什么要判满？】
 *   数组栈容量固定，压满了还往里写就是数组越界，属于未定义行为。
 *   真实工程里可能动态扩容，这里为了简单直接报错返回。
 *   （本文件的容量给的是 2n+8，对 n 个元素的快排绝对够用，
 *     实际不会触发"栈满"，但判满的代码不能省 —— 这是好习惯。）
 */
int stackPush(Stack *s, Range r)
{
    if (s->top >= s->cap) {
        printf("  [错误] 栈满，容量 %d 不够\n", s->cap);
        return 0;
    }
    s->data[s->top] = r;
    s->top++;
    return 1;
}

/*
 * stackPop —— 弹栈
 *
 * 参数：s 栈；out 用来接住弹出的区间
 * 返回：1 成功，0 失败（栈空）
 *
 * 注意：先 --top 再取值，因为 top 指向"下一个空位"，
 * 真正的栈顶元素在 top-1 处。
 */
int stackPop(Stack *s, Range *out)
{
    if (s->top == 0) {
        return 0;
    }
    s->top--;
    *out = s->data[s->top];
    return 1;
}

/*
 * stackDestroy —— 释放栈底数组
 * 参数：s 栈
 * 返回：无
 *
 * 【malloc 和 free 必须成对出现】
 *   这是 C 语言铁律。忘掉 free 就是内存泄漏，
 *   虽然这个程序跑完就退出、操作系统会回收，但在 408 的算法题里
 *   以及真实项目中，漏 free 都是要扣分/挨批的。
 */
void stackDestroy(Stack *s)
{
    free(s->data);
    s->data = NULL;    /* 置 NULL，防止之后误用野指针 */
    s->top = 0;
    s->cap = 0;
}

/* ============================================================
 * 三、划分函数（和递归版一字不差）
 * ============================================================ */

/*
 * partition —— 挖坑法划分（同上一个文件，这里不再重复长篇解释）
 *
 * 参数：a 数组；low 左端；high 右端
 * 返回：基准最终下标
 *
 * 唯一要强调的：这个函数**不依赖递归**，纯粹是"给定区间、原地重排"，
 * 所以递归版和非递归版可以共用它。这也是把算法拆成
 * "划分" + "调度"两层的好处。
 */
int partition(int a[], int low, int high)
{
    int pivot = a[low];

    while (low < high) {
        while (low < high && a[high] >= pivot) {
            high--;
        }
        a[low] = a[high];

        while (low < high && a[low] <= pivot) {
            low++;
        }
        a[high] = a[low];
    }

    a[low] = pivot;
    return low;
}

/* ============================================================
 * 四、非递归快速排序
 * ============================================================ */

/*
 * quickSortIterative —— 非递归快速排序
 *
 * 参数：a 数组；n 元素个数
 * 返回：1 成功，0 失败（栈分配失败）
 *
 * 【算法流程，一步一步对着代码看】
 *   ① 分配一个容量 2n+8 的栈
 *   ② 把整个数组 [0, n-1] 压栈（作为"第一个待办任务"）
 *   ③ while (栈不空)：
 *       弹出一个区间 [low, high]
 *       如果 low >= high，这段不用排，跳过（对应递归的终止条件）
 *       否则 partition 一次，得到 pivotPos
 *       把 [low, pivotPos-1] 和 [pivotPos+1, high] 压栈
 *         —— 注意只压"长度 >= 2"的，长度 1 的压了也是白压，
 *            不过压了也不会错（弹出后会因为 low >= high 被跳过）
 *   ④ 释放栈
 *
 * 【容量 2n+8 够不够？证明一下】
 *   栈里同时存在的区间，都来自"当前正在处理这条路径上的兄弟区间"。
 *   任何时刻，栈中区间个数不超过 n（因为每个区间至少包含 1 个元素，
 *   且区间互不重叠）。所以容量 n 就够，给 2n+8 是留足余量。
 *   （有的教材写 O(log n) 栈，那是"平均情况"下的深度，
 *     而栈容量要按最坏情况准备，回答"最坏 O(n)"才严谨。）
 *
 * 【和递归版对比】
 *   时间/空间复杂度完全一样：O(n log n) 时间，O(log n) 平均空间
 *   （这里的"空间"指栈里最多存多少个区间，而不是 malloc 的总量）。
 *   优点：不会因为递归太深导致"栈溢出"崩溃（系统栈通常只有几 MB，
 *         n 很大且数据有序时递归版真的会崩）。
 *   缺点：代码更长，可读性差一点。
 */
int quickSortIterative(int a[], int n)
{
    if (n <= 1) {
        return 1;    /* 无需排序，直接成功 */
    }

    /* ① 建栈 */
    Stack st;
    if (!stackInit(&st, 2 * n + 8)) {
        return 0;
    }

    /* ② 第一个任务：整个数组 */
    Range first;
    first.low = 0;
    first.high = n - 1;
    if (!stackPush(&st, first)) {
        stackDestroy(&st);
        return 0;
    }

    int round = 0;

    /* ③ 不停地取任务、干活、派生子任务 */
    while (!stackEmpty(&st)) {

        Range cur;
        if (!stackPop(&st, &cur)) {
            break;    /* 理论上不会走到这里，防御性写法 */
        }

        if (cur.low >= cur.high) {
            continue; /* 长度 0 或 1，不用排，丢弃这个任务 */
        }

        round++;
        int pivotPos = partition(a, cur.low, cur.high);

        /* 打印：当前处理的是哪一段，处理完数组长什么样 */
        printf("  第 %2d 次划分 [%d..%d]，基准 a[%d]=%d → ", round,
               cur.low, cur.high, pivotPos, a[pivotPos]);
        for (int i = 0; i < n; i++) {
            if (i == pivotPos) {
                printf("[%d]", a[i]);
            } else {
                printf(" %d ", a[i]);
            }
        }
        printf("   (栈内还有 %d 个待办)\n", st.top);

        /*
         * ④ 派生子任务。
         * 先压右半、后压左半 → 左半先弹出、先处理，
         * 这样输出顺序和递归版一致（先左后右），方便你对照。
         * 想反过来也行，结果一样。
         */
        if (pivotPos + 1 < cur.high) {          /* 右半至少 2 个元素才值得压 */
            Range right;
            right.low = pivotPos + 1;
            right.high = cur.high;
            stackPush(&st, right);
        }
        if (cur.low < pivotPos - 1) {           /* 左半至少 2 个元素才值得压 */
            Range left;
            left.low = cur.low;
            left.high = pivotPos - 1;
            stackPush(&st, left);
        }
    }

    /* ⑤ 收尾 */
    stackDestroy(&st);
    return 1;
}

/* ============================================================
 * 五、测试
 * ============================================================ */

/*
 * printArray —— 打印数组
 */
void printArray(const char *tag, const int a[], int n)
{
    printf("%-24s", tag);
    for (int i = 0; i < n; i++) {
        printf("%4d", a[i]);
    }
    printf("\n");
}

int main(void)
{
    printf("==========================================================\n");
    printf("          快速排序（非递归，显式栈）演示\n");
    printf("==========================================================\n\n");

    printf("【测试 1】一般数据\n");
    int a[8] = {49, 38, 65, 97, 76, 13, 27, 49};
    printArray("排序前：", a, 8);
    if (!quickSortIterative(a, 8)) {
        printf("排序失败\n");
        return 1;
    }
    printArray("排序后：", a, 8);
    printf("\n");

    printf("【测试 2】已经有序（会退化成 O(n^2)，但不会栈溢出）\n");
    int b[7] = {1, 2, 3, 4, 5, 6, 7};
    printArray("排序前：", b, 7);
    quickSortIterative(b, 7);
    printArray("排序后：", b, 7);
    printf("\n");

    printf("【测试 3】大量重复元素\n");
    int c[10] = {4, 4, 2, 2, 9, 9, 1, 1, 4, 4};
    printArray("排序前：", c, 10);
    quickSortIterative(c, 10);
    printArray("排序后：", c, 10);
    printf("\n");

    printf("【测试 4】边界：n = 1、n = 0\n");
    int d[1] = {42};
    quickSortIterative(d, 1);
    printf("  n=1：a[0] = %d（正确）\n", d[0]);
    quickSortIterative(d, 0);
    printf("  n=0：直接返回成功（正确）\n\n");

    printf("==========================================================\n");
    printf("  结论：递归 = 系统栈，非递归 = 自己写的栈，两者完全等价\n");
    printf("    时间：平均 O(n log n)，最坏 O(n^2)\n");
    printf("    空间：栈内最多 O(n) 个区间（平均 O(log n) 层）\n");
    printf("    优势：不会因为递归深度过大而栈溢出\n");
    printf("==========================================================\n");

    return 0;
}
