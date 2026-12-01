/*
 * ============================================================
 * 04_linklist_create.c —— 单链表建表：头插法 vs 尾插法
 * ============================================================
 *
 * 【这个文件在学什么？】
 * 两种从零建一条单链表的方法，以及它们最核心的区别：
 *
 *   头插法：每次把新结点插在【头结点之后】，结果是【逆序】。
 *   尾插法：每次把新结点插在【链表末尾】，结果是【正序】。
 *
 * 【生活比喻】
 * 头插法像"洗好一个盘子就摞在最上面"：最后洗的在最上面，
 * 所以拿出来的时候顺序是反的。
 * 尾插法像"排队"：新来的人站到队尾，顺序和来的顺序一致。
 *
 * 【结点结构】
 *   ┌────────┬────────┐
 *   │  data  │  next  │
 *   └────────┴────────┘
 *     数据域    指针域 → 下一个结点
 *
 * 【为什么要有头结点？】
 * 本文件统一用【带头结点】的链表：
 *   head → [头结点(不存数据)] → [第一个数据结点] → ...
 * 好处：空表和非空表、第一个位置和其他位置的插入删除，代码可以统一，
 *       不用每次特判"是不是在改 head 指针"。
 *
 * 【编译运行】
 *   gcc -std=c99 -Wall 04_linklist_create.c -o 04_linklist_create.exe
 *   ./04_linklist_create.exe
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>         /* malloc / free */

/* ============================================================
 * 一、结点定义
 * ============================================================
 *
 * struct LNode *next 里必须写 struct LNode，不能写 LNode。
 * 因为 LNode 这个别名要等整个 typedef 语句结束后才生效，
 * 在结构体内部还看不到它。
 */
typedef struct LNode {
    int data;                       /* 数据域 */
    struct LNode *next;             /* 指针域：指向下一个结点 */
} LNode, *LinkList;                 /* LinkList 就是 LNode* */

/* ============================================================
 * 二、头插法建表
 * ============================================================ */

/*
 * CreateByHead —— 头插法建表
 * 参数：
 *   arr：数据数组
 *   n  ：元素个数
 * 返回：头指针（指向头结点）；内存分配失败返回 NULL
 *
 * 【步骤】
 *   ① 创建头结点，next 置 NULL（空表）
 *   ② 对每个 arr[i]：
 *        a. malloc 一个新结点 s
 *        b. s->data = arr[i]
 *        c. s->next = head->next   ← 新结点接上原来的第一个结点
 *        d. head->next = s         ← 头结点指向新结点
 *
 * 【c、d 的顺序绝对不能反！】
 * 如果先 head->next = s，再 s->next = head->next，
 * 此时 head->next 已经是 s，s->next 就指向自己，形成自环，
 * 原链表丢失，遍历时死循环。
 *
 * 【生活比喻】
 * 往一摞盘子顶上放新盘子：
 *   先让新盘子"看到"原来最上面那个盘子（s->next = head->next），
 *   再让"最上面"的标签指向新盘子（head->next = s）。
 * 顺序反了，新盘子看到的就是它自己。
 */
LinkList CreateByHead(const int arr[], int n)
{
    /* ① 头结点 */
    LinkList head = (LinkList)malloc(sizeof(LNode));
    if (head == NULL) {
        printf("  [建表失败] 头结点分配失败\n");
        return NULL;
    }
    head->data = 0;                 /* 头结点的数据域不用，给个 0 */
    head->next = NULL;              /* 初始为空表 */

    /* ② 逐个头插 */
    for (int i = 0; i < n; i++) {
        LNode *s = (LNode *)malloc(sizeof(LNode));
        if (s == NULL) {
            printf("  [建表失败] 第 %d 个结点分配失败\n", i + 1);
            return head;            /* 返回已建好的部分（简化处理） */
        }
        s->data = arr[i];

        /* 关键两步：先接后断 */
        s->next = head->next;       /* 新结点指向原来的第一个数据结点 */
        head->next = s;             /* 头结点指向新结点 */
    }

    return head;
}

/* ============================================================
 * 三、尾插法建表
 * ============================================================ */

/*
 * CreateByTail —— 尾插法建表
 * 参数：arr、n
 * 返回：头指针；失败返回 NULL
 *
 * 【步骤】
 *   ① 创建头结点，next 置 NULL
 *   ② tail = head（尾指针一开始指向头结点！不是 NULL）
 *   ③ 对每个 arr[i]：
 *        a. malloc 新结点 s
 *        b. s->data = arr[i]
 *        c. s->next = NULL         ← 新结点将成为新尾巴，next 必须置空
 *        d. tail->next = s         ← 老尾巴接上新结点
 *        e. tail = s               ← 尾指针后移
 *
 * 【为什么 tail 初始化为 head 而不是 NULL？】
 * 空表时，头结点就是"最后一个结点"（虽然它不存数据）。
 * 第一个新结点要接在它后面。如果 tail = NULL，tail->next 直接崩溃。
 *
 * 【为什么 s->next 必须置 NULL？】
 * malloc 返回的内存里是随机值（野指针）。新结点是新的尾巴，
 * 它的 next 必须是 NULL 表示"后面没有了"。忘了置空，遍历时会
 * 跳到随机地址，程序崩溃。
 */
LinkList CreateByTail(const int arr[], int n)
{
    /* ① 头结点 */
    LinkList head = (LinkList)malloc(sizeof(LNode));
    if (head == NULL) {
        printf("  [建表失败] 头结点分配失败\n");
        return NULL;
    }
    head->data = 0;
    head->next = NULL;

    /* ② 尾指针从头结点开始 */
    LNode *tail = head;

    /* ③ 逐个尾插 */
    for (int i = 0; i < n; i++) {
        LNode *s = (LNode *)malloc(sizeof(LNode));
        if (s == NULL) {
            printf("  [建表失败] 第 %d 个结点分配失败\n", i + 1);
            return head;
        }
        s->data = arr[i];
        s->next = NULL;             /* 新尾巴的 next 必须为空 */

        tail->next = s;             /* 老尾巴指向新结点 */
        tail = s;                   /* 尾指针后移 */
    }

    return head;
}

/* ============================================================
 * 四、辅助函数：打印、求长、销毁
 * ============================================================ */

/*
 * PrintList —— 打印链表
 * 参数：name 是表的名字（用于输出区分），head 是头指针
 *
 * 注意：从 head->next 开始！头结点的 data 是无效数据，不能打印。
 * 新手最常犯的错就是从 head 开始，结果打印出第一个 0。
 *
 * 输出格式：10 -> 20 -> 30 -> NULL
 */
void PrintList(const char *name, LinkList head)
{
    printf("  %s: ", name);

    if (head == NULL) {
        printf("（NULL）\n");
        return;
    }

    LNode *p = head->next;          /* 跳过头结点 */
    while (p != NULL) {
        printf("%d -> ", p->data);
        p = p->next;
    }
    printf("NULL\n");
}

/*
 * Length —— 求表长（不数头结点）
 */
int Length(LinkList head)
{
    int len = 0;
    if (head == NULL) {
        return 0;
    }
    for (LNode *p = head->next; p != NULL; p = p->next) {
        len++;
    }
    return len;
}

/*
 * FreeList —— 销毁整条链表（包括头结点）
 *
 * 【关键】必须先保存 next，再 free 当前结点！
 * 因为 free(p) 之后，p->next 就是访问已释放内存（use-after-free）。
 */
void FreeList(LinkList head)
{
    LNode *p = head;
    while (p != NULL) {
        LNode *next = p->next;      /* 先保存下一个 */
        free(p);                    /* 再释放当前 */
        p = next;                   /* 走到下一个 */
    }
}

/* ============================================================
 * 五、测试
 * ============================================================ */
int main(void)
{
    int arr[] = {10, 20, 30, 40, 50};
    int n = 5;

    printf("========== 单链表建表测试 ==========\n\n");
    printf("输入序列：");
    for (int i = 0; i < n; i++) {
        printf("%d ", arr[i]);
    }
    printf("\n\n");

    /* ---------- 头插法 ---------- */
    printf("【头插法】每次插在头结点之后\n");
    LinkList h1 = CreateByHead(arr, n);
    if (h1 == NULL) {
        return 1;
    }
    PrintList("结果", h1);
    printf("  表长 = %d\n", Length(h1));
    printf("  ★ 注意：输出顺序和输入【相反】，这就是头插法的特征\n\n");
    FreeList(h1);
    h1 = NULL;

    /* ---------- 尾插法 ---------- */
    printf("【尾插法】每次插在链表末尾\n");
    LinkList h2 = CreateByTail(arr, n);
    if (h2 == NULL) {
        return 1;
    }
    PrintList("结果", h2);
    printf("  表长 = %d\n", Length(h2));
    printf("  ★ 注意：输出顺序和输入【相同】，这就是尾插法的特征\n\n");
    FreeList(h2);
    h2 = NULL;

    /* ---------- 空表测试 ---------- */
    printf("【空表测试】\n");
    LinkList h3 = CreateByTail(arr, 0);
    if (h3 != NULL) {
        PrintList("空表", h3);
        printf("  表长 = %d（头结点存在，但没有数据结点）\n", Length(h3));
        FreeList(h3);
        h3 = NULL;
    }
    printf("\n");

    /* ---------- 单元素测试 ---------- */
    printf("【单元素测试】\n");
    LinkList h4 = CreateByHead(arr, 1);
    if (h4 != NULL) {
        PrintList("头插 1 个", h4);
        FreeList(h4);
        h4 = NULL;
    }
    LinkList h5 = CreateByTail(arr, 1);
    if (h5 != NULL) {
        PrintList("尾插 1 个", h5);
        FreeList(h5);
        h5 = NULL;
    }

    printf("\n========== 测试结束 ==========\n");
    return 0;
}
