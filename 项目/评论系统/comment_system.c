/*
 * 简易评论系统（模拟抖音评论）
 * 数据结构：多叉树（孩子兄弟表示法：first_child + next_sibling）
 * 编译：gcc comment_system.c -o comment_system
 */

#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#endif

#define MAX_USER 50
#define MAX_CONTENT 300
#define MAX_LINE 512

/* ==================== 评论节点（多叉树） ==================== */
typedef struct Comment {
    int id;                          /* 评论编号（自动递增，全系统唯一） */
    char user[MAX_USER];             /* 用户名 */
    char content[MAX_CONTENT];       /* 评论内容 */
    int likes;                       /* 点赞数 */
    struct Comment *parent;          /* 父评论，顶级评论的父节点是哨兵 root */
    struct Comment *first_child;     /* 第一条回复 */
    struct Comment *next_sibling;    /* 下一条同级评论/回复 */
} Comment;

/* 哨兵根节点：root.first_child 是所有顶级评论 */
static Comment root;
static int next_id = 1;

/* ==================== 输入辅助 ==================== */

static void clear_line(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {
        /* 丢弃多余输入 */
    }
}

/* 读取一行文本（去换行）。成功返回 1，空行返回 0 */
static int read_text(const char *prompt, char *buf, size_t size)
{
    char line[MAX_LINE];
    size_t len;

    printf("%s", prompt);
    fflush(stdout);
    if (fgets(line, sizeof(line), stdin) == NULL) {
        return 0;
    }
    if (strchr(line, '\n') == NULL) {
        clear_line();
    }
    line[strcspn(line, "\r\n")] = '\0';
    len = strlen(line);
    if (len == 0) {
        return 0;
    }
    if (len >= size) {
        len = size - 1;
    }
    memcpy(buf, line, len);
    buf[len] = '\0';
    return 1;
}

/* 读取整数，成功返回 1 */
static int read_int(const char *prompt, int *out)
{
    char line[MAX_LINE];
    char extra;

    printf("%s", prompt);
    fflush(stdout);
    if (fgets(line, sizeof(line), stdin) == NULL) {
        return 0;
    }
    if (sscanf(line, "%d %c", out, &extra) != 1) {
        return 0;
    }
    return 1;
}

/* ==================== 多叉树基础操作 ==================== */

/* 创建一个评论节点 */
static Comment *create_comment(const char *user, const char *content)
{
    Comment *node = (Comment *)malloc(sizeof(Comment));
    if (node == NULL) {
        return NULL;
    }
    node->id = next_id++;
    strncpy(node->user, user, sizeof(node->user) - 1);
    node->user[sizeof(node->user) - 1] = '\0';
    strncpy(node->content, content, sizeof(node->content) - 1);
    node->content[sizeof(node->content) - 1] = '\0';
    node->likes = 0;
    node->parent = NULL;
    node->first_child = NULL;
    node->next_sibling = NULL;
    return node;
}

/* 把 child 追加为 parent 的最后一条回复（保持发表顺序） */
static void attach_child(Comment *parent, Comment *child)
{
    child->parent = parent;
    if (parent->first_child == NULL) {
        parent->first_child = child;
        return;
    }
    {
        Comment *p = parent->first_child;
        while (p->next_sibling != NULL) {
            p = p->next_sibling;
        }
        p->next_sibling = child;
    }
}

/* 按编号查找评论（递归遍历整棵树），找不到返回 NULL */
static Comment *find_by_id(Comment *node, int id)
{
    Comment *p;
    Comment *found;

    if (node == NULL) {
        return NULL;
    }
    for (p = node->first_child; p != NULL; p = p->next_sibling) {
        if (p->id == id) {
            return p;
        }
        found = find_by_id(p, id);
        if (found != NULL) {
            return found;
        }
    }
    return NULL;
}

/* ==================== 业务功能 ==================== */

/* 发布顶级评论 */
static void post_comment(void)
{
    char user[MAX_USER];
    char content[MAX_CONTENT];
    Comment *node;

    if (!read_text("请输入你的昵称：", user, sizeof(user))) {
        printf("昵称不能为空，已取消。\n");
        return;
    }
    if (!read_text("请输入评论内容：", content, sizeof(content))) {
        printf("评论内容不能为空，已取消。\n");
        return;
    }
    node = create_comment(user, content);
    if (node == NULL) {
        printf("内存分配失败。\n");
        return;
    }
    attach_child(&root, node);
    printf("评论发布成功，编号 #%d。\n", node->id);
}

/* 回复某条评论（在该评论下添加子节点） */
static void reply_comment(void)
{
    int parent_id;
    Comment *parent;
    char user[MAX_USER];
    char content[MAX_CONTENT];
    Comment *node;

    if (root.first_child == NULL) {
        printf("还没有任何评论，请先发布一条评论。\n");
        return;
    }
    if (!read_int("要回复哪条评论？请输入它的编号：", &parent_id)) {
        printf("输入无效。\n");
        return;
    }
    parent = find_by_id(&root, parent_id);
    if (parent == NULL) {
        printf("没有找到编号为 #%d 的评论。\n", parent_id);
        return;
    }
    printf("正在回复 #%d %s：%s\n", parent->id, parent->user, parent->content);

    if (!read_text("请输入你的昵称：", user, sizeof(user))) {
        printf("昵称不能为空，已取消。\n");
        return;
    }
    if (!read_text("请输入回复内容：", content, sizeof(content))) {
        printf("回复内容不能为空，已取消。\n");
        return;
    }
    node = create_comment(user, content);
    if (node == NULL) {
        printf("内存分配失败。\n");
        return;
    }
    attach_child(parent, node);
    printf("回复成功，编号 #%d。\n", node->id);
}

/* 递归显示一条评论及其所有回复 */
static void print_subtree(Comment *node, int depth)
{
    Comment *child;
    int i;

    for (i = 0; i < depth; i++) {
        printf("    ");
    }
    if (depth > 0) {
        printf("└─ ");
    }
    printf("#%d %s：%s  (赞 %d)", node->id, node->user, node->content, node->likes);
    if (node->first_child == NULL) {
        printf("  [%d 条回复]", 0);
    } else {
        int replies = 0;
        for (child = node->first_child; child != NULL; child = child->next_sibling) {
            replies++;
        }
        printf("  [%d 条回复]", replies);
    }
    printf("\n");

    for (child = node->first_child; child != NULL; child = child->next_sibling) {
        print_subtree(child, depth + 1);
    }
}

/* 显示全部评论（树形缩进） */
static void show_comments(void)
{
    Comment *p;

    if (root.first_child == NULL) {
        printf("还没有评论，快来抢沙发吧～\n");
        return;
    }
    printf("\n------------------ 评论区 ------------------\n");
    for (p = root.first_child; p != NULL; p = p->next_sibling) {
        print_subtree(p, 0);
    }
    printf("--------------------------------------------\n");
}

/* 在子树中按关键字搜索（匹配内容或昵称） */
static int search_subtree(Comment *node, const char *keyword, int depth)
{
    Comment *child;
    int found = 0;
    int i;

    if (strstr(node->content, keyword) != NULL ||
        strstr(node->user, keyword) != NULL) {
        for (i = 0; i < depth; i++) {
            printf("    ");
        }
        if (depth > 0) {
            printf("└─ ");
        }
        printf("#%d %s：%s  (赞 %d)\n", node->id, node->user, node->content, node->likes);
        found++;
    }
    for (child = node->first_child; child != NULL; child = child->next_sibling) {
        found += search_subtree(child, keyword, depth + 1);
    }
    return found;
}

/* 搜索评论 */
static void search_comment(void)
{
    char keyword[MAX_CONTENT];
    Comment *p;
    int total = 0;

    if (root.first_child == NULL) {
        printf("还没有评论。\n");
        return;
    }
    if (!read_text("请输入搜索关键字（匹配评论内容或昵称）：", keyword, sizeof(keyword))) {
        printf("关键字不能为空。\n");
        return;
    }
    printf("\n------------------ 搜索结果 ------------------\n");
    for (p = root.first_child; p != NULL; p = p->next_sibling) {
        total += search_subtree(p, keyword, 0);
    }
    if (total == 0) {
        printf("没有找到包含“%s”的评论。\n", keyword);
    } else {
        printf("共找到 %d 条。\n", total);
    }
}

/* 给评论点赞 */
static void like_comment(void)
{
    int id;
    Comment *node;

    if (root.first_child == NULL) {
        printf("还没有评论。\n");
        return;
    }
    if (!read_int("要给哪条评论点赞？请输入编号：", &id)) {
        printf("输入无效。\n");
        return;
    }
    node = find_by_id(&root, id);
    if (node == NULL) {
        printf("没有找到编号为 #%d 的评论。\n", id);
        return;
    }
    node->likes++;
    printf("已点赞 #%d %s 的评论，当前 %d 赞。\n", node->id, node->user, node->likes);
}

/* 递归释放整棵子树 */
static void free_subtree(Comment *node)
{
    Comment *child = node->first_child;
    Comment *next;

    while (child != NULL) {
        next = child->next_sibling;
        free_subtree(child);
        child = next;
    }
    free(node);
}

/* 删除评论以及它下面的所有回复 */
static void delete_comment(void)
{
    int id;
    Comment *node;
    Comment **pp;

    if (root.first_child == NULL) {
        printf("还没有评论。\n");
        return;
    }
    if (!read_int("要删除哪条评论？请输入编号（它的所有回复会一起删除）：", &id)) {
        printf("输入无效。\n");
        return;
    }
    node = find_by_id(&root, id);
    if (node == NULL) {
        printf("没有找到编号为 #%d 的评论。\n", id);
        return;
    }

    /* 从父节点的孩子链表中摘除 */
    pp = &node->parent->first_child;
    while (*pp != NULL && *pp != node) {
        pp = &(*pp)->next_sibling;
    }
    if (*pp == node) {
        *pp = node->next_sibling;
    }
    free_subtree(node);
    printf("已删除 #%d 及其全部回复。\n", id);
}

/* 统计某棵子树中的评论数 */
static int count_subtree(Comment *node)
{
    Comment *child;
    int n = 1;

    for (child = node->first_child; child != NULL; child = child->next_sibling) {
        n += count_subtree(child);
    }
    return n;
}

/* 统计某棵子树的最大深度（这条评论本身算 1 层） */
static int depth_subtree(Comment *node)
{
    Comment *child;
    int best = 0;
    int d;

    for (child = node->first_child; child != NULL; child = child->next_sibling) {
        d = depth_subtree(child);
        if (d > best) {
            best = d;
        }
    }
    return best + 1;
}

/* 显示统计信息 */
static void show_stats(void)
{
    Comment *p;
    int top = 0;
    int total = 0;
    int max_depth = 0;
    int d;

    for (p = root.first_child; p != NULL; p = p->next_sibling) {
        top++;
        total += count_subtree(p);
        d = depth_subtree(p);
        if (d > max_depth) {
            max_depth = d;
        }
    }
    printf("\n------------------ 评论区统计 ------------------\n");
    printf("顶级评论：%d 条\n", top);
    printf("评论总数（含回复）：%d 条\n", total);
    printf("最大嵌套深度：%d 层\n", max_depth);
    printf("------------------------------------------------\n");
}

/* ==================== 菜单 ==================== */

static void print_menu(void)
{
    printf("\n");
    printf("==========================================\n");
    printf("        简易评论系统（模拟抖音评论）\n");
    printf("==========================================\n");
    printf("  1. 发布评论\n");
    printf("  2. 回复评论\n");
    printf("  3. 显示全部评论\n");
    printf("  4. 搜索评论\n");
    printf("  5. 点赞评论\n");
    printf("  6. 删除评论（连同回复）\n");
    printf("  7. 评论统计\n");
    printf("  0. 退出\n");
    printf("==========================================\n");
}

int main(void)
{
    int choice;

#ifdef _WIN32
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif

    root.id = 0;
    root.parent = NULL;
    root.first_child = NULL;
    root.next_sibling = NULL;
    root.user[0] = '\0';
    root.content[0] = '\0';
    root.likes = 0;

    printf("欢迎使用简易评论系统！\n");

    for (;;) {
        print_menu();
        if (!read_int("请选择功能（0-7）：", &choice)) {
            printf("输入无效，请输入数字 0-7。\n");
            continue;
        }
        switch (choice) {
        case 1:
            post_comment();
            break;
        case 2:
            reply_comment();
            break;
        case 3:
            show_comments();
            break;
        case 4:
            search_comment();
            break;
        case 5:
            like_comment();
            break;
        case 6:
            delete_comment();
            break;
        case 7:
            show_stats();
            break;
        case 0:
            printf("正在退出，释放内存...\n");
            while (root.first_child != NULL) {
                Comment *child = root.first_child;
                root.first_child = child->next_sibling;
                free_subtree(child);
            }
            printf("再见！\n");
            return 0;
        default:
            printf("无效的选项，请输入 0-7。\n");
            break;
        }
    }
}
