/*
 * ============================================================
 * 07_struct.c —— 结构体（struct）与 typedef
 * ============================================================
 *
 * 【这个文件在学什么？】
 * 之前我们用的都是"单一类型"的数据：int、char、float……
 * 但描述一个学生，你需要学号(int)、姓名(字符串)、成绩(float)——不同类型的数据属于同一个人。
 * 结构体就是"把不同类型的成员打包成一个新类型"。
 * 这是 408 数据结构题的核心载体：链表结点、树结点、图结点全都是结构体！
 * 而且 408 试卷几乎一定会用 typedef 给结构体起别名，你必须熟到条件反射。
 *
 * 【生活比喻】
 * 结构体就像"一张学生登记表"：
 *   - 表本身是一个整体（一个结构体变量代表一个学生）
 *   - 表上有好几个栏目：学号栏、姓名栏、成绩栏（这就是成员）
 *   - 你按"栏目名"访问信息：张三的姓名栏、李四的成绩栏
 * typedef 就像"给这张表起个外号"，以后喊外号就行，不用每次念全名。
 * ============================================================
 */

#include <stdio.h>
#include <string.h>      /* strcpy：给字符数组（字符串成员）赋值要用它 */

/* ============================================================
 * 一、定义结构体类型
 * ============================================================ */

/* ① struct 语法：
 *   struct 结构体名 {
 *       类型1 成员1;
 *       类型2 成员2;
 *       ...
 *   };     ← 注意分号不能少！
 *
 * 生活比喻：struct Student { ... } 是"设计一种空白表格的模板"，
 * 它本身不占内存，只是告诉编译器"这种表长什么样"。
 * 只有用它定义变量时，才真的分配内存。 */
struct Student {
    int id;             /* 学号 */
    char name[20];      /* 姓名，用字符数组存字符串 */
    float score;        /* 成绩 */
};

/* ② 嵌套结构体：一个结构体的成员也可以是另一个结构体。
 * 比如"生日"本身由年、月、日三部分组成，值得单独打包。 */
struct Date {
    int year;
    int month;
    int day;
};

struct Person {
    char name[20];
    struct Date birthday;    /* 成员的类型是另一个结构体 */
};

/* ③ typedef 的基本用法：给已有类型起个别名。
 *   typedef 原名 新名;
 * 生活比喻：就像给"张三"起外号叫"小张"，以后叫小张也是叫他。
 * 好处：名字更短、更好记，而且以后改类型时只改一处。 */
typedef unsigned int uint;          /* 以后 uint 就是 unsigned int */

/* ④ 408 里最常见的写法：定义结构体同时用 typedef 起别名。
 *   typedef struct LNode {
 *       ...
 *   } LNode, *LinkList;
 * 拆解：
 *   - struct LNode 是结构体类型本名
 *   - LNode 是它的别名（以后可以直接写 LNode 而不写 struct LNode）
 *   - *LinkList 是"指向 LNode 的指针类型"的别名（LinkList 就是 LNode*）
 *
 * 为什么要给指针也起别名？因为链表头指针太常用了。
 * 生活比喻：LNode 是"结点的名字"，LinkList 是"指向结点指针的外号"。
 * 这个写法在考研数据结构中 100% 会遇到，务必记住！ */
typedef struct LNode {
    int data;                       /* 数据域：结点装的数据 */
    struct LNode *next;             /* 指针域：指向下一个结点（链表的关键！） */
} LNode, *LinkList;
/* 注意：结构体内部想引用"自己这种类型"时，不能写 LNode *next（别名还没生效），
 * 必须写 struct LNode *next。这是结构体自引用的标准写法。 */

int main(void)
{
    /* ========================================================
     * 二、结构体变量与成员访问
     * ======================================================== */
    printf("===== 二、结构体变量与成员访问 =====\n");

    /* ⑤ 定义结构体变量：
     *   struct Student stu1;   —— 像 int a; 一样，只是类型换成了 struct Student。
     * 初始化有几种写法：
     *   a) 定义时按成员顺序给值：struct Student s = {成员1值, 成员2值, ...}
     *   b) 指定成员初始化（C99）：struct Student s = {.id=1, .score=90}
     *   c) 先定义后逐个赋值（最常用） */
    struct Student stu1 = {1001, "张三", 92.5f};
    printf("stu1：学号=%d, 姓名=%s, 成绩=%.1f\n", stu1.id, stu1.name, stu1.score);

    struct Student stu2;            /* 先定义，里面是随机值 */
    stu2.id = 1002;                 /* 再逐个成员赋值 */
    strcpy(stu2.name, "李四");       /* 字符串成员要用 strcpy 赋值，不能直接 stu2.name = "李四"！ */
    stu2.score = 88.0f;
    printf("stu2：学号=%d, 姓名=%s, 成绩=%.1f\n", stu2.id, stu2.name, stu2.score);

    /* ⑥ 访问成员用"点号 ."：
     * 生活比喻：stu1.name 就是"翻到 stu1 这张表，看姓名那一栏"。
     * 修改成员：stu1.score = 95; 就是"把成绩栏擦掉重写"。 */
    stu1.score = 95.0f;
    printf("修改后 stu1 的成绩 = %.1f\n", stu1.score);

    /* ⑦ 结构体变量的大小 sizeof：
     * 结构体大小并不是简单的"成员大小相加"，因为编译器会做"内存对齐"
     *（像排队时按固定间隔站，方便 CPU 快速读取）。
     * 408 有时考"结构体对齐后占多少字节"，要会用 sizeof 实测。 */
    printf("sizeof(struct Student) = %zu 字节\n", sizeof(struct Student));
    printf("sizeof(int)+sizeof(name)+sizeof(float) = %zu（实际通常更大，因为对齐）\n",
           sizeof(int) + sizeof(stu1.name) + sizeof(float));

    /* ========================================================
     * 三、结构体数组
     * ======================================================== */
    printf("\n===== 三、结构体数组 =====\n");

    /* ⑧ 结构体数组 = 一张"学生名单表"，每个元素是一个学生。
     * 定义和初始化：struct Student 数组名[个数] = {{...}, {...}}; */
    struct Student class[3] = {
        {1, "小明", 90.0f},
        {2, "小红", 85.5f},
        {3, "小刚", 77.0f}
    };

    printf("班级学生：\n");
    for (int i = 0; i < 3; i++) {
        printf("  第%d个：学号=%d, 姓名=%s, 成绩=%.1f\n",
               i, class[i].id, class[i].name, class[i].score);
    }
    /* 访问第 i 个学生的姓名：class[i].name
     * 生活比喻：class 是一摞表，class[i] 是第 i 张表，.name 是这张表的姓名栏。 */

    /* ========================================================
     * 四、结构体指针
     * ======================================================== */
    printf("\n===== 四、结构体指针 =====\n");

    /* ⑨ 指向结构体的指针：struct Student *p = &stu1;
     * 通过指针访问成员有两种写法：
     *   (*p).name   —— 先解引用得到结构体变量，再用点号
     *   p->name     —— 箭头 -> 是 (*p).name 的简写，最常用！
     * 生活比喻：p 是指向某张表的指示牌，p->name 就是"顺着指示牌找到那张表，看姓名栏"。 */
    struct Student *pstu = &stu1;
    printf("用 (*pstu).name 访问：%s\n", (*pstu).name);
    printf("用 pstu->name 访问：%s\n", pstu->name);
    pstu->score = 98.0f;             /* 通过指针改成员，等价于 (*pstu).score = 98 */
    printf("通过指针改成绩后，stu1.score = %.1f\n", stu1.score);

    /* 结构体数组名也是指针，可以配合 -> 遍历： */
    printf("用指针遍历结构体数组：");
    struct Student *q = class;       /* class 是数组首元素的地址 */
    for (int i = 0; i < 3; i++) {
        printf("%s ", (q + i)->name);  /* (q+i) 指向第 i 个学生，->name 取姓名 */
    }
    printf("\n");

    /* ========================================================
     * 五、typedef 的实际使用
     * ======================================================== */
    printf("\n===== 五、typedef 起别名 =====\n");

    /* ⑩ 用 typedef 后，定义变量不用再写 struct 关键字： */
    uint a = 4000000000u;            /* uint = unsigned int */
    printf("uint a = %u\n", a);

    /* 用结构体别名定义变量： */
    LNode node;                      /* 等价于 struct LNode node; */
    node.data = 10;
    node.next = NULL;                /* 这是链表的最后一个结点，next 指向 NULL */
    printf("LNode node: data=%d, next=%p\n", node.data, (void*)node.next);

    /* 用指针别名 LinkList 定义头指针： */
    LinkList head = &node;           /* LinkList 本身就是 LNode*，所以 head 是 LNode* */
    printf("head->data = %d（LinkList 就是指向结点的指针）\n", head->data);

    /* 思考题：有了 head 和 node，怎么再加一个结点接在 node 后面？
     *   LNode second;
     *   second.data = 20;
     *   second.next = NULL;
     *   node.next = &second;
     * 这样 node -> second 就形成了一条有两个结点的链——这就是链表的雏形！ */

    /* 11 嵌套结构体访问：一层一层点下去 */
    struct Person person = {"王五", {2000, 5, 20}};
    printf("person：姓名=%s, 生日=%d年%d月%d日\n",
           person.name, person.birthday.year, person.birthday.month, person.birthday.day);

    /* ========================================================
     * 【本节常见错误总结】
     * 1. struct 定义结尾忘了分号 } ; —— 必考的编译错误。
     * 2. 字符串成员不能直接赋值 s.name = "abc" —— 数组不能整体赋值，要 strcpy。
     * 3. 结构体指针访问成员写成 p.name —— 指针要用 p->name 或 (*p).name。
     * 4. (*p).name 的括号不能省 —— *p.name 会被理解成 *(p.name)，错的。
     * 5. 链表结点自引用写 LNode *next —— 别名还没生效，要写 struct LNode *next。
     * 6. 以为结构体大小等于成员大小之和 —— 有内存对齐，用 sizeof 实测。
     * 7. 函数里传结构体想改内容，要传结构体指针（地址传递），否则是值传递改不了。
     * ======================================================== */
    return 0;
}
