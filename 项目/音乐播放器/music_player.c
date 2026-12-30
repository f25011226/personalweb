/*
 * 简易音乐播放器 - 歌曲管理功能
 * 数据结构：链表（歌曲库）、队列（播放队列）、栈（播放历史）
 * 编译：gcc music_player.c -o music_player
 */

#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#endif

#define MAX_TEXT 100
#define MAX_LINE 256

/* ==================== 歌曲结构体（链表节点） ==================== */
typedef struct Song {
    int id;                  /* 歌曲编号 */
    char title[MAX_TEXT];    /* 歌名 */
    char artist[MAX_TEXT];   /* 歌手 */
    int duration;            /* 时长（秒） */
    struct Song *next;       /* 指向下一首歌的指针 */
} Song;

/* ==================== 播放队列（链式队列） ==================== */
typedef struct QNode {
    Song song;               /* 存歌曲副本，避免歌曲被删除后指针失效 */
    struct QNode *next;
} QNode;

typedef struct {
    QNode *front;            /* 队头 */
    QNode *rear;             /* 队尾 */
    int count;
} Queue;

/* ==================== 播放历史（链式栈） ==================== */
typedef struct SNode {
    Song song;
    struct SNode *next;
} SNode;

typedef struct {
    SNode *top;              /* 栈顶（最近播放的歌曲） */
    int count;
} Stack;

/* ==================== 输入辅助函数 ==================== */

/* 清掉这一行剩余的多余输入，防止影响下一次读取 */
static void clear_line(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {
        /* 丢弃 */
    }
}

/* 读取一行文本（去掉换行），成功返回 1，空行返回 0 */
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
        clear_line();        /* 输入过长，丢弃多余部分 */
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

/* 读取一个整数，成功返回 1，失败返回 0 */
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

/* 把秒数格式化成 mm:ss */
static void format_duration(int seconds, char *out, size_t size)
{
    if (seconds < 0) {
        seconds = 0;
    }
    snprintf(out, size, "%02d:%02d", seconds / 60, seconds % 60);
}

/* ==================== 链表：歌曲库 ==================== */

/* 按编号查找歌曲，找不到返回 NULL */
static Song *find_song(Song *head, int id)
{
    Song *p = head;
    while (p != NULL) {
        if (p->id == id) {
            return p;
        }
        p = p->next;
    }
    return NULL;
}

/* 添加歌曲（尾插法） */
static void add_song(Song **head)
{
    Song *node;
    Song *tail;
    int id;
    int duration;

    if (!read_int("请输入歌曲编号（正整数）：", &id)) {
        printf("输入无效，已取消添加。\n");
        return;
    }
    if (id <= 0) {
        printf("编号必须是正整数。\n");
        return;
    }
    if (find_song(*head, id) != NULL) {
        printf("编号 %d 已存在，添加失败。\n", id);
        return;
    }

    node = (Song *)malloc(sizeof(Song));
    if (node == NULL) {
        printf("内存分配失败。\n");
        return;
    }
    node->id = id;
    node->next = NULL;

    if (!read_text("请输入歌名：", node->title, sizeof(node->title))) {
        printf("歌名不能为空，已取消添加。\n");
        free(node);
        return;
    }
    if (!read_text("请输入歌手：", node->artist, sizeof(node->artist))) {
        printf("歌手不能为空，已取消添加。\n");
        free(node);
        return;
    }
    if (!read_int("请输入时长（秒）：", &duration) || duration <= 0) {
        printf("时长无效，已取消添加。\n");
        free(node);
        return;
    }
    node->duration = duration;

    if (*head == NULL) {
        *head = node;
    } else {
        tail = *head;
        while (tail->next != NULL) {
            tail = tail->next;
        }
        tail->next = node;
    }
    printf("添加成功：《%s》- %s\n", node->title, node->artist);
}

/* 删除歌曲（按编号） */
static void delete_song(Song **head)
{
    int id;
    Song *cur;
    Song *prev;

    if (*head == NULL) {
        printf("歌曲库是空的，没有可删除的歌曲。\n");
        return;
    }
    if (!read_int("请输入要删除的歌曲编号：", &id)) {
        printf("输入无效，已取消删除。\n");
        return;
    }

    cur = *head;
    prev = NULL;
    while (cur != NULL && cur->id != id) {
        prev = cur;
        cur = cur->next;
    }
    if (cur == NULL) {
        printf("没有找到编号为 %d 的歌曲。\n", id);
        return;
    }

    if (prev == NULL) {
        *head = cur->next;
    } else {
        prev->next = cur->next;
    }
    printf("已删除：《%s》- %s\n", cur->title, cur->artist);
    free(cur);
}

/* 修改歌曲信息（按编号） */
static void modify_song(Song *head)
{
    int id;
    Song *song;
    char buf[MAX_TEXT];

    if (head == NULL) {
        printf("歌曲库是空的。\n");
        return;
    }
    if (!read_int("请输入要修改的歌曲编号：", &id)) {
        printf("输入无效。\n");
        return;
    }
    song = find_song(head, id);
    if (song == NULL) {
        printf("没有找到编号为 %d 的歌曲。\n", id);
        return;
    }

    printf("当前歌名：%s（直接回车表示不修改）\n", song->title);
    if (read_text("新歌名：", buf, sizeof(buf))) {
        strcpy(song->title, buf);
    }
    printf("当前歌手：%s（直接回车表示不修改）\n", song->artist);
    if (read_text("新歌手：", buf, sizeof(buf))) {
        strcpy(song->artist, buf);
    }
    printf("当前时长：%d 秒（直接回车表示不修改）\n", song->duration);
    {
        int duration;
        if (read_int("新时长（秒）：", &duration)) {
            if (duration > 0) {
                song->duration = duration;
            } else {
                printf("时长无效，保持原值。\n");
            }
        }
    }
    printf("修改完成。\n");
}

/* 显示全部歌曲 */
static void show_songs(Song *head)
{
    Song *p;
    char dur[16];
    int index = 0;

    if (head == NULL) {
        printf("歌曲库是空的，请先添加歌曲。\n");
        return;
    }
    printf("\n%-6s %-24s %-20s %s\n", "编号", "歌名", "歌手", "时长");
    printf("------------------------------------------------------\n");
    for (p = head; p != NULL; p = p->next) {
        format_duration(p->duration, dur, sizeof(dur));
        printf("%-6d %-24s %-20s %s\n", p->id, p->title, p->artist, dur);
        index++;
    }
    printf("------------------------------------------------------\n");
    printf("共 %d 首歌。\n", index);
}

/* 按关键字搜索歌名或歌手 */
static void search_song(Song *head)
{
    char keyword[MAX_TEXT];
    Song *p;
    char dur[16];
    int found = 0;

    if (head == NULL) {
        printf("歌曲库是空的。\n");
        return;
    }
    if (!read_text("请输入要搜索的关键字：", keyword, sizeof(keyword))) {
        printf("关键字不能为空。\n");
        return;
    }

    printf("\n%-6s %-24s %-20s %s\n", "编号", "歌名", "歌手", "时长");
    printf("------------------------------------------------------\n");
    for (p = head; p != NULL; p = p->next) {
        if (strstr(p->title, keyword) != NULL ||
            strstr(p->artist, keyword) != NULL) {
            format_duration(p->duration, dur, sizeof(dur));
            printf("%-6d %-24s %-20s %s\n", p->id, p->title, p->artist, dur);
            found++;
        }
    }
    printf("------------------------------------------------------\n");
    if (found == 0) {
        printf("没有找到包含“%s”的歌曲。\n", keyword);
    } else {
        printf("共找到 %d 首。\n", found);
    }
}

/* 释放整个歌曲链表 */
static void free_songs(Song **head)
{
    Song *cur = *head;
    Song *next;
    while (cur != NULL) {
        next = cur->next;
        free(cur);
        cur = next;
    }
    *head = NULL;
}

/* ==================== 队列：播放队列 ==================== */

static void queue_init(Queue *q)
{
    q->front = NULL;
    q->rear = NULL;
    q->count = 0;
}

/* 入队（队尾） */
static int queue_push(Queue *q, const Song *song)
{
    QNode *node = (QNode *)malloc(sizeof(QNode));
    if (node == NULL) {
        return 0;
    }
    node->song = *song;
    node->next = NULL;

    if (q->rear == NULL) {
        q->front = node;
        q->rear = node;
    } else {
        q->rear->next = node;
        q->rear = node;
    }
    q->count++;
    return 1;
}

/* 出队（队头），队列空返回 0 */
static int queue_pop(Queue *q, Song *out)
{
    QNode *node;
    if (q->front == NULL) {
        return 0;
    }
    node = q->front;
    *out = node->song;
    q->front = node->next;
    if (q->front == NULL) {
        q->rear = NULL;
    }
    q->count--;
    free(node);
    return 1;
}

/* 把歌曲加入播放队列 */
static void add_to_queue(Queue *q, Song *head)
{
    int id;
    Song *song;

    if (head == NULL) {
        printf("歌曲库是空的，请先添加歌曲。\n");
        return;
    }
    if (!read_int("请输入要加入播放队列的歌曲编号：", &id)) {
        printf("输入无效。\n");
        return;
    }
    song = find_song(head, id);
    if (song == NULL) {
        printf("没有找到编号为 %d 的歌曲。\n", id);
        return;
    }
    if (!queue_push(q, song)) {
        printf("内存分配失败。\n");
        return;
    }
    printf("已加入播放队列：《%s》- %s（当前队列共 %d 首）\n",
           song->title, song->artist, q->count);
}

/* 查看播放队列（从队头到队尾） */
static void show_queue(const Queue *q)
{
    QNode *p;
    char dur[16];
    int i = 1;

    if (q->front == NULL) {
        printf("播放队列是空的。\n");
        return;
    }
    printf("\n播放队列（按播放顺序）：\n");
    for (p = q->front; p != NULL; p = p->next) {
        format_duration(p->song.duration, dur, sizeof(dur));
        printf("  %d. 《%s》- %s  [%s]\n", i, p->song.title, p->song.artist, dur);
        i++;
    }
    printf("共 %d 首。\n", q->count);
}

/* 释放播放队列 */
static void queue_free(Queue *q)
{
    QNode *cur = q->front;
    QNode *next;
    while (cur != NULL) {
        next = cur->next;
        free(cur);
        cur = next;
    }
    q->front = NULL;
    q->rear = NULL;
    q->count = 0;
}

/* ==================== 栈：播放历史 ==================== */

static void stack_init(Stack *s)
{
    s->top = NULL;
    s->count = 0;
}

/* 入栈 */
static int stack_push(Stack *s, const Song *song)
{
    SNode *node = (SNode *)malloc(sizeof(SNode));
    if (node == NULL) {
        return 0;
    }
    node->song = *song;
    node->next = s->top;
    s->top = node;
    s->count++;
    return 1;
}

/* 出栈，栈空返回 0 */
static int stack_pop(Stack *s, Song *out)
{
    SNode *node;
    if (s->top == NULL) {
        return 0;
    }
    node = s->top;
    *out = node->song;
    s->top = node->next;
    s->count--;
    free(node);
    return 1;
}

/* 查看栈顶，不修改栈 */
static const Song *stack_peek(const Stack *s)
{
    if (s->top == NULL) {
        return NULL;
    }
    return &s->top->song;
}

/* 查看播放历史（从最近到最早） */
static void show_history(const Stack *s)
{
    SNode *p;
    char dur[16];
    int i = 1;

    if (s->top == NULL) {
        printf("播放历史是空的，还没有播放过歌曲。\n");
        return;
    }
    printf("\n播放历史（最近播放的在最上面）：\n");
    for (p = s->top; p != NULL; p = p->next) {
        format_duration(p->song.duration, dur, sizeof(dur));
        printf("  %d. 《%s》- %s  [%s]\n", i, p->song.title, p->song.artist, dur);
        i++;
    }
    printf("共播放过 %d 次。\n", s->count);
}

/* 释放播放历史 */
static void stack_free(Stack *s)
{
    SNode *cur = s->top;
    SNode *next;
    while (cur != NULL) {
        next = cur->next;
        free(cur);
        cur = next;
    }
    s->top = NULL;
    s->count = 0;
}

/* ==================== 播放操作 ==================== */

/* 播放下一首：从队列出队，并压入播放历史 */
static void play_next(Queue *q, Stack *history)
{
    Song song;
    char dur[16];

    if (!queue_pop(q, &song)) {
        printf("播放队列是空的，请先把歌曲加入播放队列。\n");
        return;
    }
    format_duration(song.duration, dur, sizeof(dur));
    printf("\n>>> 正在播放：《%s》- %s  [%s]\n", song.title, song.artist, dur);
    printf("（队列剩余 %d 首）\n", q->count);

    if (!stack_push(history, &song)) {
        printf("警告：播放历史写入失败（内存不足）。\n");
    }
}

/* 重播上一首：查看栈顶并再次播放 */
static void replay_previous(const Stack *history)
{
    const Song *song = stack_peek(history);
    char dur[16];

    if (song == NULL) {
        printf("播放历史是空的，没有上一首可重播。\n");
        return;
    }
    format_duration(song->duration, dur, sizeof(dur));
    printf("\n>>> 重播上一首：《%s》- %s  [%s]\n", song->title, song->artist, dur);
}

/* ==================== 菜单与主循环 ==================== */

static void print_menu(void)
{
    printf("\n");
    printf("==========================================\n");
    printf("          简易音乐播放器 - 歌曲管理\n");
    printf("==========================================\n");
    printf("  1. 添加歌曲\n");
    printf("  2. 删除歌曲\n");
    printf("  3. 修改歌曲\n");
    printf("  4. 显示全部歌曲\n");
    printf("  5. 搜索歌曲\n");
    printf("  6. 加入播放队列\n");
    printf("  7. 播放下一首\n");
    printf("  8. 查看播放队列\n");
    printf("  9. 查看播放历史\n");
    printf(" 10. 重播上一首\n");
    printf("  0. 退出\n");
    printf("==========================================\n");
}

int main(void)
{
    Song *songs = NULL;      /* 歌曲库（链表） */
    Queue queue;             /* 播放队列 */
    Stack history;           /* 播放历史 */
    int choice;

#ifdef _WIN32
    SetConsoleOutputCP(65001);   /* 控制台按 UTF-8 输出，避免中文乱码 */
    SetConsoleCP(65001);
#endif

    queue_init(&queue);
    stack_init(&history);

    printf("欢迎使用简易音乐播放器！\n");

    for (;;) {
        print_menu();
        if (!read_int("请选择功能（0-10）：", &choice)) {
            printf("输入无效，请输入数字 0-10。\n");
            continue;
        }

        switch (choice) {
        case 1:
            add_song(&songs);
            break;
        case 2:
            delete_song(&songs);
            break;
        case 3:
            modify_song(songs);
            break;
        case 4:
            show_songs(songs);
            break;
        case 5:
            search_song(songs);
            break;
        case 6:
            add_to_queue(&queue, songs);
            break;
        case 7:
            play_next(&queue, &history);
            break;
        case 8:
            show_queue(&queue);
            break;
        case 9:
            show_history(&history);
            break;
        case 10:
            replay_previous(&history);
            break;
        case 0:
            printf("正在退出...\n");
            free_songs(&songs);
            queue_free(&queue);
            stack_free(&history);
            printf("已释放全部内存，再见！\n");
            return 0;
        default:
            printf("无效的选项，请输入 0-10 之间的数字。\n");
            break;
        }
    }
}
