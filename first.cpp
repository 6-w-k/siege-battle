#include <graphics.h>
#include <conio.h>
#include <windows.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include <time.h>

// --- 配置 ---
#define MAP_SIZE 30
#define BLOCK_SIZE 20 // 像素大小
#define MAX_PATH_LEN (MAP_SIZE * MAP_SIZE) // 最大路径长度
#define GAME_TIME 180 // 游戏时间3分钟（180秒）

// --- 结构体定义 ---
typedef struct {
    int x, y;
    int dir_x, dir_y;
    int last_dir_x, last_dir_y; // 上次移动方向
    int score;
    bool isDrawing; // 是否正在画线
    bool hasLeftHome; // 是否已经离开过领地
    int path_x[MAX_PATH_LEN]; // 路径坐标栈 X
    int path_y[MAX_PATH_LEN]; // 路径坐标栈 Y
    int path_len;             // 当前路径长度
    COLORREF color;           // 玩家颜色
    DWORD lastMoveTime;       // 上次移动时间
} Player;

// --- 全局变量 ---
Player playerA, playerB;
int map[MAP_SIZE][MAP_SIZE]; // 地图状态: 0=空, 1=A领地, 2=B领地, 3=A路径, 4=B路径
bool gameOver = false;
int winner = 0; // 0: 无, 1: A赢, 2: B赢
int remainingTime = GAME_TIME; // 剩余时间
DWORD gameStartTime; // 游戏开始时间
int frameCount = 0; // 帧计数器

// --- 函数声明 ---
void InitGame();
void Update();
void Draw();
void ClearPath(int player_id);
void FloodFill(int x, int y, int target_color, int new_color);
bool IsValid(int x, int y);
void ConvertPathToTerritory(int player_id);
void CheckCollision(int player_id, int new_x, int new_y);
void EndGame(int winning_player);
void UpdateTimer();
void DrawTimer();

int main() {
    // 初始化图形窗口
    initgraph(MAP_SIZE * BLOCK_SIZE, MAP_SIZE * BLOCK_SIZE);
    setbkcolor(RGB(240, 240, 240)); // 浅灰色背景
    cleardevice();

    // 设置随机种子
    srand(GetTickCount());

    // 显示操作说明
    printf("====================================\n");
    printf("        圈地大作战 - 计时版\n");
    printf("====================================\n");
    printf("玩家A (红): 方向键移动\n");
    printf("玩家B (蓝): WASD移动\n");
    printf("离开自己领地自动画线，回到领地完成圈地\n");
    printf("撞墙、撞对方路径或自己路径(非起点)则输\n");
    printf("禁止立即回退（防止自杀）\n");
    printf("游戏时间: 3分钟\n");
    printf("时间结束后，领地多者获胜\n");
    printf("====================================\n\n");

    InitGame();

    // 主循环
    while (true) {
        // 检查是否按ESC退出
        if (GetAsyncKeyState(VK_ESCAPE) & 0x8000) {
            break;
        }

        // 游戏结束，按R键重新开始
        if (gameOver && (GetAsyncKeyState('R') & 0x8000)) {
            gameOver = false;
            winner = 0;
            remainingTime = GAME_TIME;
            frameCount = 0;
            printf("\n重新开始游戏...\n");
            InitGame();
        }

        // 游戏进行中
        if (!gameOver) {
            Update();
        }

        Draw();

        // 控制游戏速度
        Sleep(180);
        frameCount++;
    }

    closegraph();
    return 0;
}

// 初始化游戏状态
void InitGame() {
    // 记录游戏开始时间
    gameStartTime = GetTickCount();

    // 初始化地图全为0
    for (int i = 0; i < MAP_SIZE; i++) {
        for (int j = 0; j < MAP_SIZE; j++) {
            map[i][j] = 0;
        }
    }

    // 初始化玩家A (左上角)
    playerA.x = 5;
    playerA.y = 5;
    playerA.dir_x = 1;
    playerA.dir_y = 0; // 初始向右
    playerA.last_dir_x = 1;
    playerA.last_dir_y = 0;
    playerA.score = 0;
    playerA.path_len = 0;
    playerA.isDrawing = false;
    playerA.hasLeftHome = false;
    playerA.color = RED;
    playerA.lastMoveTime = 0;

    // 给A一个初始领地区域
    for (int i = 4; i <= 6; i++) {
        for (int j = 4; j <= 6; j++) {
            map[i][j] = 1; // A领地
        }
    }

    // 初始化玩家B (右下角)
    playerB.x = MAP_SIZE - 6;
    playerB.y = MAP_SIZE - 6;
    playerB.dir_x = -1;
    playerB.dir_y = 0; // 初始向左
    playerB.last_dir_x = -1;
    playerB.last_dir_y = 0;
    playerB.score = 0;
    playerB.path_len = 0;
    playerB.isDrawing = false;
    playerB.hasLeftHome = false;
    playerB.color = BLUE;
    playerB.lastMoveTime = 0;

    // 给B一个初始领地区域
    for (int i = MAP_SIZE - 7; i <= MAP_SIZE - 5; i++) {
        for (int j = MAP_SIZE - 7; j <= MAP_SIZE - 5; j++) {
            map[i][j] = 2; // B领地
        }
    }

    // 初始分数
    playerA.score = 9; // 3x3的初始领地
    playerB.score = 9;

    // 显示初始分数
    printf("游戏开始！时间：3分钟\n");
    printf("玩家A: %d分, 玩家B: %d分\n", playerA.score, playerB.score);
}

// 清除玩家的路径
void ClearPath(int player_id) {
    if (player_id == 1) {
        // 清除地图上的A路径标记
        for (int i = 0; i < playerA.path_len; i++) {
            int x = playerA.path_x[i];
            int y = playerA.path_y[i];
            // 如果当前是A路径(3)且不是A领地(1)，则清除
            if (map[x][y] == 3) {
                map[x][y] = 0;
            }
        }
        playerA.path_len = 0;
        playerA.hasLeftHome = false;
        playerA.isDrawing = false;
        // 重置方向
        playerA.last_dir_x = playerA.dir_x;
        playerA.last_dir_y = playerA.dir_y;
    }
    else {
        // 清除地图上的B路径标记
        for (int i = 0; i < playerB.path_len; i++) {
            int x = playerB.path_x[i];
            int y = playerB.path_y[i];
            if (map[x][y] == 4) {
                map[x][y] = 0;
            }
        }
        playerB.path_len = 0;
        playerB.hasLeftHome = false;
        playerB.isDrawing = false;
        // 重置方向
        playerB.last_dir_x = playerB.dir_x;
        playerB.last_dir_y = playerB.dir_y;
    }
}

// 检查坐标是否有效
bool IsValid(int x, int y) {
    return (x >= 0 && x < MAP_SIZE && y >= 0 && y < MAP_SIZE);
}

// 洪水填充算法 - 正确的实现
void FloodFill(int x, int y, int target_color, int new_color) {
    if (!IsValid(x, y)) return;
    if (map[x][y] != target_color) return;

    // 使用栈来实现洪水填充
    int stack_x[MAP_SIZE * MAP_SIZE];
    int stack_y[MAP_SIZE * MAP_SIZE];
    int top = 0;

    stack_x[top] = x;
    stack_y[top] = y;
    top++;

    while (top > 0) {
        top--;
        int cx = stack_x[top];
        int cy = stack_y[top];

        if (!IsValid(cx, cy)) continue;
        if (map[cx][cy] != target_color) continue;

        // 设置为新颜色
        map[cx][cy] = new_color;

        // 更新分数
        if (new_color == 1) {
            playerA.score++;
            if (target_color == 2) playerB.score--;
        }
        else if (new_color == 2) {
            playerB.score++;
            if (target_color == 1) playerA.score--;
        }

        // 四个方向入栈
        if (IsValid(cx - 1, cy) && map[cx - 1][cy] == target_color) {
            stack_x[top] = cx - 1;
            stack_y[top] = cy;
            top++;
        }
        if (IsValid(cx + 1, cy) && map[cx + 1][cy] == target_color) {
            stack_x[top] = cx + 1;
            stack_y[top] = cy;
            top++;
        }
        if (IsValid(cx, cy - 1) && map[cx][cy - 1] == target_color) {
            stack_x[top] = cx;
            stack_y[top] = cy - 1;
            top++;
        }
        if (IsValid(cx, cy + 1) && map[cx][cy + 1] == target_color) {
            stack_x[top] = cx;
            stack_y[top] = cy + 1;
            top++;
        }
    }
}

// 将路径转换为领地 - 边界渗透算法
void ConvertPathToTerritory(int player_id) {
    Player* player = (player_id == 1) ? &playerA : &playerB;
    if (player->path_len < 4) {
        //printf("%d", player->path_len);
        ClearPath(player_id);
        printf("路径太短(%d)，无法形成闭合区域\n", player->path_len);
        return;
    }

    printf("玩家%s开始圈地，路径长度: %d\n", player_id == 1 ? "A" : "B", player->path_len);

    int territory_color = (player_id == 1) ? 1 : 2;
    int path_color = (player_id == 1) ? 3 : 4;

    // 1. 首先将路径上的所有点变为自己的领地
    for (int i = 0; i < player->path_len; i++) {
        int x = player->path_x[i];
        int y = player->path_y[i];

        if (map[x][y] == path_color) {
            map[x][y] = territory_color;
        }
    }

    // 2. 找到路径的边界框
    int min_x = MAP_SIZE, max_x = 0, min_y = MAP_SIZE, max_y = 0;
    for (int i = 0; i < player->path_len; i++) {
        int x = player->path_x[i];
        int y = player->path_y[i];
        if (x < min_x) min_x = x;
        if (x > max_x) max_x = x;
        if (y < min_y) min_y = y;
        if (y > max_y) max_y = y;
    }

    // 扩大边界框1格，确保不会漏掉边缘
    min_x = (min_x > 0) ? min_x - 1 : 0;
    max_x = (max_x < MAP_SIZE - 1) ? max_x + 1 : MAP_SIZE - 1;
    min_y = (min_y > 0) ? min_y - 1 : 0;
    max_y = (max_y < MAP_SIZE - 1) ? max_y + 1 : MAP_SIZE - 1;

    // 3. 创建一个临时地图来标记访问状态
    bool visited[MAP_SIZE][MAP_SIZE];
    for (int i = 0; i < MAP_SIZE; i++) {
        for (int j = 0; j < MAP_SIZE; j++) {
            visited[i][j] = false;
        }
    }

    // 4. 从边界框的四个角开始，标记所有可以到达边界的区域
    // 使用队列进行广度优先搜索
    int queue_x[MAP_SIZE * MAP_SIZE];
    int queue_y[MAP_SIZE * MAP_SIZE];
    int front = 0, rear = 0;

    // 将边界框边界上的点加入队列（如果它们不是路径或领地）
    for (int x = min_x; x <= max_x; x++) {
        // 上边界
        if (map[x][min_y] != path_color && map[x][min_y] != territory_color) {
            queue_x[rear] = x;
            queue_y[rear] = min_y;
            rear++;
            visited[x][min_y] = true;
        }
        // 下边界
        if (map[x][max_y] != path_color && map[x][max_y] != territory_color) {
            queue_x[rear] = x;
            queue_y[rear] = max_y;
            rear++;
            visited[x][max_y] = true;
        }
    }

    for (int y = min_y; y <= max_y; y++) {
        // 左边界
        if (map[min_x][y] != path_color && map[min_x][y] != territory_color) {
            queue_x[rear] = min_x;
            queue_y[rear] = y;
            rear++;
            visited[min_x][y] = true;
        }
        // 右边界
        if (map[max_x][y] != path_color && map[max_x][y] != territory_color) {
            queue_x[rear] = max_x;
            queue_y[rear] = y;
            rear++;
            visited[max_x][y] = true;
        }
    }

    // 广度优先搜索标记所有可以到达边界的区域
    int dx[4] = { 1, -1, 0, 0 };
    int dy[4] = { 0, 0, 1, -1 };

    while (front < rear) {
        int x = queue_x[front];
        int y = queue_y[front];
        front++;

        // 检查四个方向
        for (int i = 0; i < 4; i++) {
            int nx = x + dx[i];
            int ny = y + dy[i];

            if (nx >= min_x && nx <= max_x && ny >= min_y && ny <= max_y) {
                if (!visited[nx][ny] && map[nx][ny] != path_color && map[nx][ny] != territory_color) {
                    queue_x[rear] = nx;
                    queue_y[rear] = ny;
                    rear++;
                    visited[nx][ny] = true;
                }
            }
        }
    }
    // 5. 所有没有被标记的点都是被路径包围的点，将它们变为领地
    for (int x = min_x; x <= max_x; x++) {
        for (int y = min_y; y <= max_y; y++) {
            if (!visited[x][y] && map[x][y] != path_color && map[x][y] != territory_color) {
                FloodFill(x, y, map[x][y], territory_color);
            }
        }
    }

    // 6. 清除路径记录
    ClearPath(player_id);

    // 7. 输出圈地成功信息
    printf("玩家%s圈地成功！当前分数: A=%d, B=%d 剩余时间: %d秒\n",
        player_id == 1 ? "A" : "B", playerA.score, playerB.score, remainingTime);
}

// 检查碰撞
void CheckCollision(int player_id, int new_x, int new_y) {
    if (!IsValid(new_x, new_y)) {
        // 撞墙
        printf("玩家%s撞墙！\n", player_id == 1 ? "A" : "B");
        EndGame(player_id == 1 ? 2 : 1);
        return;
    }

    int player_territory = (player_id == 1) ? 1 : 2;
    int player_path = (player_id == 1) ? 3 : 4;
    int opponent_path = (player_id == 1) ? 4 : 3;

    // 检查是否撞到对方路径
    if (map[new_x][new_y] == opponent_path) {
        printf("玩家%s撞到对方路径！\n", player_id == 1 ? "A" : "B");
        EndGame(player_id == 1 ? 1 : 2);
        return;
    }

    // 检查是否撞到自己的路径（非起点）
    if (map[new_x][new_y] == player_path) {
        Player* player = (player_id == 1) ? &playerA : &playerB;
        // 检查是否是起点（形成闭环）
        bool is_start_point = false;
        if (player->path_len >= 4) {
            // 找到路径的起点（第一个路径点）
            int start_x = player->path_x[0];
            int start_y = player->path_y[0];

            // 检查是否回到了起点（允许一定的误差）
            if (abs(new_x - start_x) <= 1 && abs(new_y - start_y) <= 1) {
                is_start_point = true;
                // 进行圈地
                ConvertPathToTerritory(player_id);
                // 玩家可以继续移动
                if (player_id == 1) {
                    playerA.x = new_x;
                    playerA.y = new_y;
                }
                else {
                    playerB.x = new_x;
                    playerB.y = new_y;
                }
                return;
            }
        }

        if (!is_start_point) {
            printf("玩家%s撞到自己的路径！\n", player_id == 1 ? "A" : "B");
            EndGame(player_id == 1 ? 2 : 1);
            return;
        }
    }
}

// 结束游戏
void EndGame(int winning_player) {
    gameOver = true;
    winner = winning_player;

    printf("\n====================================\n");
    printf("            游戏结束！\n");
    if (winner == 1) {
        printf("           玩家A获胜！\n");
    }
    else if (winner == 2) {
        printf("           玩家B获胜！\n");
    }
    printf("最终分数：玩家A: %d分，玩家B: %d分\n", playerA.score, playerB.score);
    printf("====================================\n");
    printf("按R键重新开始游戏，按ESC键退出\n");
}

// 更新计时器
void UpdateTimer() {
    if (gameOver) return;

    // 计算已过时间（秒）
    DWORD currentTime = GetTickCount();
    DWORD elapsedTime = (currentTime - gameStartTime) / 1000; // 转换为秒

    // 更新剩余时间
    remainingTime = GAME_TIME - elapsedTime;

    // 时间到
    if (remainingTime <= 0) {
        remainingTime = 0;
        gameOver = true;

        // 根据分数决定胜利者
        if (playerA.score > playerB.score) {
            winner = 1;
            printf("\n时间到！玩家A获胜！分数：%d vs %d\n", playerA.score, playerB.score);
        }
        else if (playerB.score > playerA.score) {
            winner = 2;
            printf("\n时间到！玩家B获胜！分数：%d vs %d\n", playerA.score, playerB.score);
        }
        else {
            winner = 0; // 平局
            printf("\n时间到！平局！分数：%d vs %d\n", playerA.score, playerB.score);
        }

        printf("====================================\n");
        printf("按R键重新开始游戏，按ESC键退出\n");
    }
}

// 绘制计时器
void DrawTimer() {
    // 设置文本样式
    settextstyle(16, 0, _T("宋体"));
    settextcolor(BLACK);
    setbkmode(TRANSPARENT);

    // 显示剩余时间
    char time_text[50];
    int minutes = remainingTime / 60;
    int seconds = remainingTime % 60;
}

// 更新游戏逻辑
void Update() {
    if (gameOver) return;

    // 更新计时器
    UpdateTimer();
    if (gameOver) return;

    // 处理输入
    // ================== 玩家A 输入处理 (方向键) ==================
    int a_new_dir_x = playerA.dir_x;
    int a_new_dir_y = playerA.dir_y;

    if (GetAsyncKeyState(VK_UP)) {
        a_new_dir_x = 0;
        a_new_dir_y = -1;
    }
    if (GetAsyncKeyState(VK_DOWN)) {
        a_new_dir_x = 0;
        a_new_dir_y = 1;
    }
    if (GetAsyncKeyState(VK_LEFT)) {
        a_new_dir_x = -1;
        a_new_dir_y = 0;
    }
    if (GetAsyncKeyState(VK_RIGHT)) {
        a_new_dir_x = 1;
        a_new_dir_y = 0;
    }

    // 检查是否试图立即回退（防止自杀）
    if (playerA.isDrawing && playerA.path_len > 0) {
        // 如果新方向与当前方向完全相反，则禁止回退
        if (a_new_dir_x == -playerA.dir_x && a_new_dir_y == -playerA.dir_y) {
            // 保持当前方向不变
            a_new_dir_x = playerA.dir_x;
            a_new_dir_y = playerA.dir_y;
        }
    }

    playerA.dir_x = a_new_dir_x;
    playerA.dir_y = a_new_dir_y;

    // ================== 玩家B 输入处理 (WASD) ==================
    int b_new_dir_x = playerB.dir_x;
    int b_new_dir_y = playerB.dir_y;

    if (GetAsyncKeyState('W')) {
        b_new_dir_x = 0;
        b_new_dir_y = -1;
    }
    if (GetAsyncKeyState('S')) {
        b_new_dir_x = 0;
        b_new_dir_y = 1;
    }
    if (GetAsyncKeyState('A')) {
        b_new_dir_x = -1;
        b_new_dir_y = 0;
    }
    if (GetAsyncKeyState('D')) {
        b_new_dir_x = 1;
        b_new_dir_y = 0;
    }

    // 检查是否试图立即回退（防止自杀）
    if (playerB.isDrawing && playerB.path_len > 0) {
        // 如果新方向与当前方向完全相反，则禁止回退
        if (b_new_dir_x == -playerB.dir_x && b_new_dir_y == -playerB.dir_y) {
            // 保持当前方向不变
            b_new_dir_x = playerB.dir_x;
            b_new_dir_y = playerB.dir_y;
        }
    }

    playerB.dir_x = b_new_dir_x;
    playerB.dir_y = b_new_dir_y;

    // ================== 逻辑更新 ==================
    DWORD currentTime = GetTickCount();

    // --- 移动玩家A ---
    // A玩家每100ms移动一次（较慢）
    if (currentTime - playerA.lastMoveTime >= 100) {
        playerA.lastMoveTime = currentTime;

        int new_ax = playerA.x + playerA.dir_x;
        int new_ay = playerA.y + playerA.dir_y;

        // 检查碰撞
        CheckCollision(1, new_ax, new_ay);
        if (gameOver) return;

        // 移动玩家A
        playerA.x = new_ax;
        playerA.y = new_ay;

        // 检查当前是否在A的领地
        int cell_a = map[playerA.x][playerA.y];

        if (cell_a == 1) {
            // 在A的领地内
            if (playerA.isDrawing) {
                // 刚刚回到领地，结束画线
                playerA.isDrawing = false;
                // 检查是否可以圈地（路径长度足够）
                if (playerA.path_len >= 4 && playerA.hasLeftHome) {
                    // 检查是否回到了起点附近
                    bool near_start = false;
                    if (playerA.path_len > 0) {
                        int start_x = playerA.path_x[0];
                        int start_y = playerA.path_y[0];
                        /*if (abs(playerA.x - start_x) <= 1 && abs(playerA.y - start_y) <= 1) {
                            near_start = true;
                        }*/
                        if (map[playerA.x][playerA.y] == 1)
                            near_start = true;
                    }

                    if (near_start) {
                        ConvertPathToTerritory(1);
                    }
                    else {
                        // 没有回到起点，清除路径
                        ClearPath(1);
                    }
                }
                else {
                    // 路径太短，清除路径
                    ClearPath(1);
                }
            }
        }
        else {
            // 不在A的领地内
            if (!playerA.isDrawing && cell_a != 1) {
                // 第一次离开领地，开始画线
                playerA.isDrawing = true;
                playerA.hasLeftHome = true;
                // 记录起点
                playerA.path_len = 0;
                // 将当前位置加入路径（如果不在对方的路径上）
                if (cell_a != 4) {
                    playerA.path_x[playerA.path_len] = playerA.x;
                    playerA.path_y[playerA.path_len] = playerA.y;
                    playerA.path_len++;
                    map[playerA.x][playerA.y] = 3; // A路径
                }
            }
            else if (playerA.isDrawing) {
                // 已经在画线状态，继续记录路径
                // 检查是否可以记录路径（不能记录在对方路径上）
                if (cell_a != 4) {
                    // 检查是否撞到自己的路径
                    bool hit_own_path = false;
                    for (int i = 0; i < playerA.path_len; i++) {
                        if (playerA.path_x[i] == playerA.x && playerA.path_y[i] == playerA.y) {
                            hit_own_path = true;
                            break;
                        }
                    }

                    if (!hit_own_path) {
                        if (playerA.path_len < MAX_PATH_LEN) {
                            playerA.path_x[playerA.path_len] = playerA.x;
                            playerA.path_y[playerA.path_len] = playerA.y;
                            playerA.path_len++;
                            map[playerA.x][playerA.y] = 3; // A路径
                        }
                    }
                }
            }
        }
    }

    // --- 移动玩家B ---
    // B玩家每80ms移动一次（较快）
    if (currentTime - playerB.lastMoveTime >= 80) {
        playerB.lastMoveTime = currentTime;

        int new_bx = playerB.x + playerB.dir_x;
        int new_by = playerB.y + playerB.dir_y;

        // 检查碰撞
        CheckCollision(2, new_bx, new_by);
        if (gameOver) return;

        // 移动玩家B
        playerB.x = new_bx;
        playerB.y = new_by;

        // 检查当前是否在B的领地
        int cell_b = map[playerB.x][playerB.y];

        if (cell_b == 2) {
            // 在B的领地内
            if (playerB.isDrawing) {
                // 刚刚回到领地，结束画线
                playerB.isDrawing = false;
                // 检查是否可以圈地
                if (playerB.path_len >= 4 && playerB.hasLeftHome) {
                    bool near_start = false;
                    if (playerB.path_len > 0) {
                        int start_x = playerB.path_x[0];
                        int start_y = playerB.path_y[0];
                        /*if (abs(playerB.x - start_x) <= 1 && abs(playerB.y - start_y) <= 1) {
                            near_start = true;
                        }*/
                        if (map[playerB.x][playerB.y] == 2)
                            near_start = true;
                    }

                    if (near_start) {
                        ConvertPathToTerritory(2);
                    }
                    else {
                        ClearPath(2);
                    }
                }
                else {
                    ClearPath(2);
                }
            }
        }
        else {
            // 不在B的领地内
            if (!playerB.isDrawing && cell_b != 2) {
                // 第一次离开领地，开始画线
                playerB.isDrawing = true;
                playerB.hasLeftHome = true;
                playerB.path_len = 0;
                if (cell_b != 3) {
                    playerB.path_x[playerB.path_len] = playerB.x;
                    playerB.path_y[playerB.path_len] = playerB.y;
                    playerB.path_len++;
                    map[playerB.x][playerB.y] = 4; // B路径
                }
            }
            else if (playerB.isDrawing) {
                // 已经在画线状态，继续记录路径
                if (cell_b != 3) {
                    bool hit_own_path = false;
                    for (int i = 0; i < playerB.path_len; i++) {
                        if (playerB.path_x[i] == playerB.x && playerB.path_y[i] == playerB.y) {
                            hit_own_path = true;
                            break;
                        }
                    }

                    if (!hit_own_path) {
                        if (playerB.path_len < MAX_PATH_LEN) {
                            playerB.path_x[playerB.path_len] = playerB.x;
                            playerB.path_y[playerB.path_len] = playerB.y;
                            playerB.path_len++;
                            map[playerB.x][playerB.y] = 4; // B路径
                        }
                    }
                }
            }
        }
    }
}

// 绘制游戏界面
void Draw() {
    // 清空缓冲区
    cleardevice();

    // 绘制地图格子
    for (int i = 0; i < MAP_SIZE; i++) {
        for (int j = 0; j < MAP_SIZE; j++) {
            int cell = map[i][j];
            int x = i * BLOCK_SIZE;
            int y = j * BLOCK_SIZE;

            // 设置填充颜色
            switch (cell) {
            case 0: // 空地
                setfillcolor(WHITE);
                break;
            case 1: // A领地
                setfillcolor(RGB(255, 200, 200)); // 淡红色
                break;
            case 2: // B领地
                setfillcolor(RGB(200, 200, 255)); // 淡蓝色
                break;
            case 3: // A路径
                setfillcolor(RED);
                break;
            case 4: // B路径
                setfillcolor(BLUE);
                break;
            }

            solidrectangle(x, y, x + BLOCK_SIZE, y + BLOCK_SIZE);

            // 绘制网格线
            setlinecolor(LIGHTGRAY);
            rectangle(x, y, x + BLOCK_SIZE, y + BLOCK_SIZE);
        }
    }

    // 绘制玩家A
    setfillcolor(RED);
    solidcircle(playerA.x * BLOCK_SIZE + BLOCK_SIZE / 2,
        playerA.y * BLOCK_SIZE + BLOCK_SIZE / 2,
        BLOCK_SIZE / 2 - 2);

    // 绘制玩家B
    setfillcolor(BLUE);
    solidcircle(playerB.x * BLOCK_SIZE + BLOCK_SIZE / 2,
        playerB.y * BLOCK_SIZE + BLOCK_SIZE / 2,
        BLOCK_SIZE / 2 - 2);

    // 绘制计时器和分数
    DrawTimer();

    // 游戏结束显示胜利信息
    if (gameOver) {
        settextstyle(40, 0, _T("黑体"));
        settextcolor(BLACK);
        setbkmode(TRANSPARENT);

        if (winner == 1) {
            outtextxy(MAP_SIZE * BLOCK_SIZE / 2 - 100, MAP_SIZE * BLOCK_SIZE / 2 - 50, _T("玩家A获胜!"));
        }
        else if (winner == 2) {
            outtextxy(MAP_SIZE * BLOCK_SIZE / 2 - 100, MAP_SIZE * BLOCK_SIZE / 2 - 50, _T("玩家B获胜!"));
        }
        else if (winner == 0) {
            outtextxy(MAP_SIZE * BLOCK_SIZE / 2 - 100, MAP_SIZE * BLOCK_SIZE / 2 - 50, _T("平局!"));
        }

        settextstyle(20, 0, _T("宋体"));
        outtextxy(MAP_SIZE * BLOCK_SIZE / 2 - 120, MAP_SIZE * BLOCK_SIZE / 2 + 10, _T("按R键重新开始，ESC键退出"));
    }

    // 显示到屏幕
    FlushBatchDraw();
}