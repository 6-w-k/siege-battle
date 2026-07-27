#define _CRT_SECURE_NO_WARNINGS

#include <graphics.h>
#include <conio.h>
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <tchar.h>
#include <stdbool.h>

// ==================== 宏定义 ====================
#define MAP_SIZE 30
#define BLOCK_SIZE 20
#define GAME_TIME 180
#define SPEED_UP_TIME 3000
#define SPEED_UP_VALUE 35
#define NORMAL_SPEED 65
#define MAX_PATH_LEN (30 * 30)
#define MAX_BONUSES 10

// 颜色定义。EasyX 的 graphics.h 在部分环境会预定义这些颜色名，先解除再统一使用 RGB 值。
#ifdef RED
#undef RED
#endif
#ifdef BLUE
#undef BLUE
#endif
#ifdef WHITE
#undef WHITE
#endif
#ifdef LIGHTGRAY
#undef LIGHTGRAY
#endif
#ifdef BLACK
#undef BLACK
#endif
#ifdef GREEN
#undef GREEN
#endif
#ifdef YELLOW
#undef YELLOW
#endif
#define RED RGB(255, 0, 0)
#define BLUE RGB(0, 0, 255)
#define WHITE RGB(255, 255, 255)
#define LIGHTGRAY RGB(200, 200, 200)
#define BLACK RGB(0, 0, 0)
#define GREEN RGB(0, 255, 0)
#define YELLOW RGB(255, 255, 0)

// ==================== 结构体声明 ====================

// 地图结构
typedef struct Map {
    int cells[MAP_SIZE][MAP_SIZE];
} Map;

// 玩家结构体
typedef struct Player {
    int x, y;                     // 玩家当前位置的坐标（在地图数组中的索引）
    int dir_x, dir_y;             // 玩家当前的移动方向（-1, 0, 1）
    int last_dir_x, last_dir_y;   // 玩家上一次的移动方向，用于防止立即反向移动
    int score;                    // 玩家的当前得分（占据的领地格子数）
    bool isDrawing;               // 是否正在绘制路径（玩家已离开自己的领地）
    bool hasLeftHome;             // 是否已离开过自己的初始领地
    int path_x[MAX_PATH_LEN];     // 记录的路径x坐标数组（最多可记录30*30个点）
    int path_y[MAX_PATH_LEN];     // 记录的路径y坐标数组
    int path_len;                 // 当前路径的长度（已记录的路径点数）
    COLORREF color;               // 玩家的颜色（用于绘制）
    DWORD lastMoveTime;           // 上一次移动的时间戳（用于控制移动速度）
    int player_id;                // 玩家ID（1为玩家A，2为玩家B）
    bool isSpeedUp;               // 是否处于加速状态（吃了绿色奖励）
    DWORD speedUpStartTime;       // 加速开始的时间（用于计算加速持续时间）
    int baseMoveInterval;         // 基础移动间隔时间（毫秒）
} Player;

// 奖励结构体
typedef struct Bonus {
    int x, y;                     // 奖励方块在地图上的坐标
    int type;                     // 奖励类型（6=绿色加速，7=黄色实体化）
    bool active;                  // 奖励是否激活（是否在地图上显示）
    DWORD spawnTime;              // 奖励生成的时间戳
    DWORD duration;               // 奖励存在的持续时间（毫秒，5000ms=5秒）
} Bonus;

// 游戏主结构体
typedef struct Game {
    Player playerA;               // 玩家A的实例
    Player playerB;               // 玩家B的实例
    Map map;                      // 游戏地图（包含所有格子状态）
    bool gameOver;                // 游戏是否结束
    int winner;                   // 胜利者（0=平局/时间到，1=玩家A，2=玩家B）
    int remainingTime;            // 剩余游戏时间（秒）
    DWORD gameStartTime;          // 游戏开始的时间戳
    int frameCount;               // 游戏帧数计数器（用于定时生成奖励等）
    Bonus bonuses[MAX_BONUSES];   // 奖励方块数组（最多同时存在10个）
    int bonusCount;               // 当前奖励方块数量
} Game;

// ==================== 函数声明 ====================

// 地图相关函数
void InitMap(Map* map);                     // 初始化地图，将所有单元格设为0
int GetMapCell(Map* map, int x, int y);     // 获取指定位置的地图单元格值
void SetMapCell(Map* map, int x, int y, int value); // 设置地图指定位置的值，处理障碍物覆盖逻辑
bool IsValidPosition(int x, int y);         // 检查坐标是否在地图范围内
void InitTerritories(Map* map, Player* playerA, Player* playerB); // 初始化玩家领地和障碍物
void FloodFill(Map* map, int x, int y, int target_color, int new_color, Player* playerA, Player* playerB); // 泛洪填充算法，用于转换领地颜色
void ConvertPathToTerritory(Player* player, Map* map); // 将玩家的路径转换为领地（圈地）
void AddObstacles(Map* map);                // 在地图上添加随机障碍物
void ClearPath(Player* player, Map* map);   // 清除玩家的路径痕迹
bool CheckPointInsidePolygon(int x, int y, int* polyX, int* polyY, int n); // 检查点是否在多边形内部
void ConvertPathToSolidTerritory(Player* player, Map* map); // 立即将路径转换为实体领地（奖励效果）

// 玩家相关函数
void InitPlayer(Player* player, int x, int y, int dir_x, int dir_y, COLORREF color, int player_id); // 初始化玩家属性
void ClearPlayer(Player* player);           // 重置玩家状态
void UpdatePlayer(Player* player, Map* map, Player* opponent, void* game); // 更新玩家状态，处理移动
void MovePlayer(Player* player, Map* map, Player* opponent, void* game); // 移动玩家，处理路径绘制逻辑
void CheckCollision(Player* player, Map* map, Player* opponent, int new_x, int new_y, void* game); // 检查碰撞（墙壁、障碍物、路径等）

// 游戏逻辑函数
void InitGame(Game* game);                  // 初始化游戏状态、地图、玩家等
void UpdateGame(Game* game);                // 更新游戏逻辑（输入、计时、奖励、玩家状态）
void EndGame(Game* game, int winning_player); // 结束游戏，显示胜利者
void ResetGame(Game* game);                 // 重置游戏，重新开始
void UpdateTimer(Game* game);               // 更新游戏计时器
void ProcessInput(Player* playerA, Player* playerB); // 处理玩家输入（键盘控制）
void GenerateBonus(Game* game);             // 在地图上生成奖励方块
void UpdateBonuses(Game* game);             // 更新奖励状态（检查过期）
void CheckBonusCollision(Game* game);       // 检查玩家是否碰到奖励
void ApplyBonus(Game* game, Player* player, int bonusType); // 应用奖励效果（加速或路径实体化）

// 图形绘制函数
void DrawGameScene(Game* game);             // 绘制整个游戏场景（地图、玩家、UI等）
void DrawMap(Map* map);                     // 绘制地图，包括不同颜色的单元格
void DrawPlayer(Player* player);            // 绘制玩家（圆形标识）
void DrawTimer(Game* game);                 // 绘制计时器和分数显示
void DrawGameOver(Game* game);              // 绘制游戏结束画面


// 地图相关函数实现
void InitMap(Map* map) {
    for (int i = 0; i < MAP_SIZE; i++) {
        for (int j = 0; j < MAP_SIZE; j++) {
            map->cells[i][j] = 0;
        }
    }
}

int GetMapCell(Map* map, int x, int y) {
    if (IsValidPosition(x, y)) {
        return map->cells[x][y];
    }
    return -1;
}

void SetMapCell(Map* map, int x, int y, int value) {
    if (IsValidPosition(x, y)) {
        if (map->cells[x][y] == 5) {
            return;
        }

        map->cells[x][y] = value;
    }
}

bool IsValidPosition(int x, int y) {
    return (x >= 0 && x < MAP_SIZE && y >= 0 && y < MAP_SIZE);
}

void InitTerritories(Map* map, Player* playerA, Player* playerB) {
    // 给A初始领地
    for (int i = 4; i <= 6; i++) {
        for (int j = 4; j <= 6; j++) {
            SetMapCell(map, i, j, 1);
        }
    }

    // 给B初始领地
    for (int i = MAP_SIZE - 7; i <= MAP_SIZE - 5; i++) {
        for (int j = MAP_SIZE - 7; j <= MAP_SIZE - 5; j++) {
            SetMapCell(map, i, j, 2);
        }
    }

    // 初始分数
    playerA->score = 9;
    playerB->score = 9;

    // 设置随机种子
    srand((unsigned int)time(NULL));

    // 添加障碍物
    AddObstacles(map);
}

void FloodFill(Map* map, int x, int y, int target_color, int new_color,
    Player* playerA, Player* playerB) {
    if (!IsValidPosition(x, y)) return;
    if (map->cells[x][y] != target_color) return;
    if (map->cells[x][y] == 5) return;

    // 使用简单栈实现
    struct Point {
        int x, y;
    };

    Point stack[MAP_SIZE * MAP_SIZE];
    bool visited[MAP_SIZE][MAP_SIZE] = { false };
    int top = 0;

    stack[top++] = { x, y };
    visited[x][y] = true;

    while (top > 0) {
        Point p = stack[--top];
        int cx = p.x;
        int cy = p.y;

        if (!IsValidPosition(cx, cy) || map->cells[cx][cy] != target_color) {
            continue;
        }

        // 记录旧颜色
        int old_color = map->cells[cx][cy];

        // 更新地图
        map->cells[cx][cy] = new_color;

        // 更新分数
        if (new_color == 1) { // 变为玩家A的领地
            if (playerA) playerA->score++;
            if (old_color == 2 && playerB) {
                playerB->score--;
            }
        }
        else if (new_color == 2) { // 变为玩家B的领地
            if (playerB) playerB->score++;
            if (old_color == 1 && playerA) {
                playerA->score--;
            }
        }

        // 四个方向入栈
        int dx[] = { -1, 1, 0, 0 };
        int dy[] = { 0, 0, -1, 1 };

        for (int i = 0; i < 4; i++) {
            int nx = cx + dx[i];
            int ny = cy + dy[i];

            if (IsValidPosition(nx, ny) && !visited[nx][ny] && map->cells[nx][ny] == target_color) {
                visited[nx][ny] = true;
                stack[top++] = { nx, ny };
            }
        }
    }
}

void ConvertPathToTerritory(Player* player, Map* map) {
    if (!player || !map) {
        printf("错误：玩家或地图指针为空\n");
        return;
    }

    if (player->path_len < 4) {
        printf("路径太短(%d)，无法形成闭合区域\n", player->path_len);
        ClearPath(player, map);
        return;
    }

    int territory_color = player->player_id;
    int path_color = player->player_id + 2;

    // 1. 将路径标记为自己的领地
    for (int i = 0; i < player->path_len; i++) {
        int x = player->path_x[i];
        int y = player->path_y[i];

        if (IsValidPosition(x, y) && map->cells[x][y] == path_color) {
            map->cells[x][y] = territory_color;
            player->score++;
        }
    }

    // 2. 找到路径的包围盒
    int min_x = MAP_SIZE, max_x = 0, min_y = MAP_SIZE, max_y = 0;
    for (int i = 0; i < player->path_len; i++) {
        int x = player->path_x[i];
        int y = player->path_y[i];
        if (x < min_x) min_x = x;
        if (x > max_x) max_x = x;
        if (y < min_y) min_y = y;
        if (y > max_y) max_y = y;
    }

    // 3. 扩展包围盒一点以确保包含边界
    min_x = (min_x > 0) ? min_x - 1 : 0;
    max_x = (max_x < MAP_SIZE - 1) ? max_x + 1 : MAP_SIZE - 1;
    min_y = (min_y > 0) ? min_y - 1 : 0;
    max_y = (max_y < MAP_SIZE - 1) ? max_y + 1 : MAP_SIZE - 1;

    // 4. 扫描包围盒内的点，填充内部区域
    for (int x = min_x; x <= max_x; x++) {
        for (int y = min_y; y <= max_y; y++) {
            if (!IsValidPosition(x, y)) continue;

            int cell = map->cells[x][y];

            // 跳过路径、障碍物和已有领地
            if (cell == path_color || cell == 5 || cell == territory_color) {
                continue;
            }

            // 检查是否在路径内
            bool isInside = CheckPointInsidePolygon(x, y,
                player->path_x, player->path_y, player->path_len);

            if (isInside) {
                // 填充这个区域
                if (player->player_id == 1) {
                    FloodFill(map, x, y, cell, territory_color, player, NULL);
                }
                else {
                    FloodFill(map, x, y, cell, territory_color, NULL, player);
                }
            }
        }
    }

    player->path_len = 0;
    player->hasLeftHome = false;
    player->isDrawing = false;
    player->last_dir_x = player->dir_x;
    player->last_dir_y = player->dir_y;
}

void AddObstacles(Map* map) {
    int minObstacles = 20;
    int maxObstacles = 45;
    int totalObstacles = minObstacles + rand() % (maxObstacles - minObstacles + 1);

    int fixedObstaclesAdded = 0;

    for (int x = 10; x <= 20; x++) {
        map->cells[x][15] = 5;
        fixedObstaclesAdded++;
    }

    for (int y = 10; y <= 20; y++) {
        map->cells[15][y] = 5;
        fixedObstaclesAdded++;
    }

    fixedObstaclesAdded--;

    int cornerPositions[][2] = {
        {2, 2}, {2, 3}, {3, 2}, {3, 3},  
        {MAP_SIZE - 3, 2}, {MAP_SIZE - 4, 2}, {MAP_SIZE - 3, 3}, {MAP_SIZE - 4, 3},
        {2, MAP_SIZE - 3}, {3, MAP_SIZE - 3}, {2, MAP_SIZE - 4}, {3, MAP_SIZE - 4},
        {MAP_SIZE - 3, MAP_SIZE - 3}, {MAP_SIZE - 4, MAP_SIZE - 3}, {MAP_SIZE - 3, MAP_SIZE - 4}, {MAP_SIZE - 4, MAP_SIZE - 4}
    };

    int cornersToPlace = 8;
    for (int i = 0; i < cornersToPlace && fixedObstaclesAdded < totalObstacles; i++) {
        int idx = rand() % (sizeof(cornerPositions) / sizeof(cornerPositions[0]));
        int x = cornerPositions[idx][0];
        int y = cornerPositions[idx][1];

        if (map->cells[x][y] == 0 && !(x >= 4 && x <= 6 && y >= 4 && y <= 6) &&
            !(x >= MAP_SIZE - 7 && x <= MAP_SIZE - 5 && y >= MAP_SIZE - 7 && y <= MAP_SIZE - 5)) {
            map->cells[x][y] = 5;
            fixedObstaclesAdded++;
        }
    }

    // 固定障碍物3：地图中间的障碍物
    int middlePositions[][2] = {
        {10, 10}, {20, 10}, {10, 20}, {20, 20},
        {8, 15}, {22, 15}, {15, 8}, {15, 22}
    };

    int middleToPlace = 4;
    for (int i = 0; i < middleToPlace && fixedObstaclesAdded < totalObstacles; i++) {
        int idx = rand() % (sizeof(middlePositions) / sizeof(middlePositions[0]));
        int x = middlePositions[idx][0];
        int y = middlePositions[idx][1];

        if (map->cells[x][y] == 0 && !(x >= 4 && x <= 6 && y >= 4 && y <= 6) &&
            !(x >= MAP_SIZE - 7 && x <= MAP_SIZE - 5 && y >= MAP_SIZE - 7 && y <= MAP_SIZE - 5)) {
            map->cells[x][y] = 5;
            fixedObstaclesAdded++;
        }
    }
    
    int randomObstaclesToAdd = totalObstacles - fixedObstaclesAdded;

    for (int i = 0; i < randomObstaclesToAdd; i++) {
        int attempts = 0;
        bool placed = false;

        while (attempts < 100 && !placed) {
            int x = rand() % MAP_SIZE;
            int y = rand() % MAP_SIZE;

            if (map->cells[x][y] == 0) {
                bool inPlayerATerritory = (x >= 4 && x <= 6 && y >= 4 && y <= 6);
                bool inPlayerBTerritory = (x >= MAP_SIZE - 7 && x <= MAP_SIZE - 5 &&
                    y >= MAP_SIZE - 7 && y <= MAP_SIZE - 5);
                bool tooCloseToA = (abs(x - 5) <= 8 && abs(y - 5) <= 8);
                bool tooCloseToB = (abs(x - (MAP_SIZE - 6)) <= 8 && abs(y - (MAP_SIZE - 6)) <= 8);
                bool onEdge = (x <= 2 || x >= MAP_SIZE - 3 || y <= 2 || y >= MAP_SIZE - 3);

                int obstacleCount = 0;
                int directions[4][2] = { {1, 0}, {-1, 0}, {0, 1}, {0, -1} };
                for (int d = 0; d < 4; d++) {
                    int nx = x + directions[d][0];
                    int ny = y + directions[d][1];
                    if (IsValidPosition(nx, ny) && map->cells[nx][ny] == 5) {
                        obstacleCount++;
                    }
                }

                if (!inPlayerATerritory && !inPlayerBTerritory && !tooCloseToA &&
                    !tooCloseToB && !onEdge && obstacleCount < 3) {
                    map->cells[x][y] = 5;
                    placed = true;
                }
            }
            attempts++;
        }
    }

    int actualObstacles = 0;
    for (int i = 0; i < MAP_SIZE; i++) {
        for (int j = 0; j < MAP_SIZE; j++) {
            if (map->cells[i][j] == 5) {
                actualObstacles++;
            }
        }
    }

    printf("障碍物生成完成，实际生成数量: %d (固定: %d, 随机: %d)\n",
        actualObstacles, fixedObstaclesAdded, actualObstacles - fixedObstaclesAdded);
}

void ClearPath(Player* player, Map* map) {
    int path_color = player->player_id + 2;

    for (int i = 0; i < player->path_len; i++) {
        int x = player->path_x[i];
        int y = player->path_y[i];

        if (IsValidPosition(x, y) && map->cells[x][y] == path_color) {
            map->cells[x][y] = 0;
        }
    }

    player->path_len = 0;
    player->hasLeftHome = false;
    player->isDrawing = false;
    player->last_dir_x = player->dir_x;
    player->last_dir_y = player->dir_y;

}

bool CheckPointInsidePolygon(int x, int y, int* polyX, int* polyY, int n) {
    if (n < 3) return false;

    bool inside = false;

    for (int i = 0, j = n - 1; i < n; j = i++) {
        int xi = polyX[i], yi = polyY[i];
        int xj = polyX[j], yj = polyY[j];

        // 检查点是否在边上的特殊情况
        if ((yi > y) != (yj > y)) {
            // 计算交点
            float intersectX = (float)(xj - xi) * (float)(y - yi) / (float)(yj - yi) + xi;

            if (x < intersectX) {
                inside = !inside;
            }
        }
    }

    return inside;
}

void ConvertPathToSolidTerritory(Player* player, Map* map) {
    if (!player || !map) {
        return;
    }

    if (player->path_len == 0) {
        return;
    }

    int territory_color = player->player_id;
    int path_color = player->player_id + 2;

    for (int i = 0; i < player->path_len; i++) {
        int x = player->path_x[i];
        int y = player->path_y[i];

        if (IsValidPosition(x, y)) {
            int old_color = map->cells[x][y];

            if (old_color == path_color) {
                map->cells[x][y] = territory_color;
                player->score++;
            }
        }
    }

    player->path_len = 0;
    player->hasLeftHome = false;
    player->isDrawing = false;
    player->last_dir_x = player->dir_x;
    player->last_dir_y = player->dir_y;
}

// 玩家相关函数实现
void InitPlayer(Player* player, int x, int y, int dir_x, int dir_y,
    COLORREF color, int player_id) {
    player->x = x;
    player->y = y;
    player->dir_x = dir_x;
    player->dir_y = dir_y;
    player->last_dir_x = dir_x;
    player->last_dir_y = dir_y;
    player->score = 0;
    player->isDrawing = false;
    player->hasLeftHome = false;
    player->path_len = 0;
    player->color = color;
    player->lastMoveTime = 0;
    player->player_id = player_id;
    player->isSpeedUp = false;
    player->speedUpStartTime = 0;
    player->baseMoveInterval = 65;
}

void ClearPlayer(Player* player) {
    player->path_len = 0;
    player->isDrawing = false;
    player->hasLeftHome = false;
    player->score = 0;
    player->isSpeedUp = false;  // 重置加速状态
}

void UpdatePlayer(Player* player, Map* map, Player* opponent, void* game) {
    Game* game_ptr = (Game*)game;

    if (player->isSpeedUp) {
        DWORD currentTime = GetTickCount();
        if (currentTime - player->speedUpStartTime >= SPEED_UP_TIME) {
            player->isSpeedUp = false;
        }
    }

    int move_interval = player->isSpeedUp ? SPEED_UP_VALUE : player->baseMoveInterval;

    DWORD currentTime = GetTickCount();

    if (currentTime - player->lastMoveTime >= move_interval) {
        player->lastMoveTime = currentTime;
        MovePlayer(player, map, opponent, game);
    }
}

void MovePlayer(Player* player, Map* map, Player* opponent, void* game) {
    Game* game_ptr = (Game*)game;

    int new_x = player->x + player->dir_x;
    int new_y = player->y + player->dir_y;
    
    CheckCollision(player, map, opponent, new_x, new_y, game);
    if (game_ptr->gameOver) return;

    player->x = new_x;
    player->y = new_y;

    int cell = GetMapCell(map, player->x, player->y);
    int territory_color = player->player_id;
    int path_color = player->player_id + 2;

    // 如果在自己的领地内
    if (cell == territory_color) {
        if (player->isDrawing && player->path_len >= 4 && player->hasLeftHome) {
            ConvertPathToTerritory(player, map);
        }
        else if (player->isDrawing) {
            ClearPath(player, map);
        }
    }
    else {
        // 不在自己的领地内
        if (!player->isDrawing && cell != territory_color) {
            player->isDrawing = true;
            player->hasLeftHome = true;
            player->path_len = 0;

            player->path_x[0] = player->x;
            player->path_y[0] = player->y;
            player->path_len = 1;

            if (IsValidPosition(player->x, player->y) && cell != 5) {
                SetMapCell(map, player->x, player->y, path_color);
            }
        }
        else if (player->isDrawing) {
            if (player->path_len >= MAX_PATH_LEN) {
                printf("玩家%s路径过长！\n", player->player_id == 1 ? "A" : "B");
                EndGame(game_ptr, player->player_id == 1 ? 2 : 1);
                return;
            }

            // 检查是否撞到自己的路径（起点除外）
            bool hitOwnPath = false;
            for (int i = 0; i < player->path_len; i++) {
                if (player->path_x[i] == player->x && player->path_y[i] == player->y) {
                    hitOwnPath = true;
                    break;
                }
            }

            if (!hitOwnPath && player->path_len < MAX_PATH_LEN) {
                player->path_x[player->path_len] = player->x;
                player->path_y[player->path_len] = player->y;
                player->path_len++;

                if (IsValidPosition(player->x, player->y) && cell != 5) {
                    SetMapCell(map, player->x, player->y, path_color);
                }
            }
        }
    }
}

void CheckCollision(Player* player, Map* map, Player* opponent,
    int new_x, int new_y, void* game) {
    Game* game_ptr = (Game*)game;

    if (!game_ptr || !player || !map) {
        return;
    }

    if (!IsValidPosition(new_x, new_y)) {
        printf("玩家%s撞墙!",
            player->player_id == 1 ? "A" : "B");
        EndGame(game_ptr, player->player_id == 1 ? 2 : 1);
        return;
    }

    int player_path = player->player_id + 2;
    int opponent_path = (player->player_id == 1) ? 4 : 3;
    int cell = GetMapCell(map, new_x, new_y);

    if (opponent && new_x == opponent->x && new_y == opponent->y) {
        printf("玩家%s撞到对方玩家！\n", player->player_id == 1 ? "A" : "B");
        EndGame(game_ptr, player->player_id == 1 ? 2 : 1);
        return;
    }

    if (cell == 5) {
        printf("玩家%s撞到障碍物！\n", player->player_id == 1 ? "A" : "B");
        EndGame(game_ptr, player->player_id == 1 ? 2 : 1);
        return;
    }

    if (cell == opponent_path) {
        printf("玩家%s撞到对方路径！\n", player->player_id == 1 ? "A" : "B");
        EndGame(game_ptr, player->player_id == 1 ? 2 : 1);
        return;
    }

    if (cell == player_path && player->isDrawing) {
        if (player->path_len >= 4 &&
            new_x == player->path_x[0] && new_y == player->path_y[0]) {
            player->x = new_x;
            player->y = new_y;
            ConvertPathToTerritory(player, map);
            return;
        }
        else if (player->path_len > 1) {
            printf("玩家%s撞到自己的路径！\n", player->player_id == 1 ? "A" : "B");
            EndGame(game_ptr, player->player_id == 1 ? 2 : 1);
            return;
        }
    }
}

void InitGame(Game* game) {
    game->gameStartTime = GetTickCount();

    srand((unsigned int)time(NULL));

    game->gameOver = false;
    game->winner = 0;
    game->remainingTime = GAME_TIME;
    game->frameCount = 0;
    game->bonusCount = 0;

    InitMap(&game->map);

    InitPlayer(&game->playerA, 5, 5, 1, 0, RED, 1);

    InitPlayer(&game->playerB, MAP_SIZE - 6, MAP_SIZE - 6, -1, 0, BLUE, 2);

    InitTerritories(&game->map, &game->playerA, &game->playerB);

    for (int i = 0; i < MAX_BONUSES; i++) {
        game->bonuses[i].active = false;
    }

    GenerateBonus(game);
    GenerateBonus(game);

    printf("游戏开始！时间：3分钟\n");
    printf("玩家A: %d分, 玩家B: %d分\n", game->playerA.score, game->playerB.score);
}

void UpdateGame(Game* game) {
    if (game->gameOver) return;

    ProcessInput(&game->playerA, &game->playerB);
    UpdateTimer(game);
    if (game->gameOver) return;

    UpdatePlayer(&game->playerA, &game->map, &game->playerB, game);
    if (game->gameOver) return;

    UpdatePlayer(&game->playerB, &game->map, &game->playerA, game);
    if (game->gameOver) return;

    CheckBonusCollision(game);
    if (game->gameOver) return;

    if (game->frameCount % 150 == 0) {
        int activeBonusCount = 0;
        for (int i = 0; i < MAX_BONUSES; i++) {
            if (game->bonuses[i].active) {
                activeBonusCount++;
            }
        }

        if (activeBonusCount < 3) {
            GenerateBonus(game);
        }
    }
    UpdateBonuses(game);
    game->frameCount++;
}

void EndGame(Game* game, int winning_player) {
    game->gameOver = true;
    game->winner = winning_player;

    printf("\n====================================\n");
    printf("            游戏结束！\n");
    if (game->winner == 1) {
        printf("           玩家A胜利！\n");
    }
    else if (game->winner == 2) {
        printf("           玩家B胜利！\n");
    }
    else if (game->winner == 0) {
        printf("            平局！\n");
    }
    printf("最终得分：玩家A: %d分，玩家B: %d分\n",
        game->playerA.score, game->playerB.score);
    printf("====================================\n");
    printf("按R重新开始游戏，按ESC退出\n");
}

void ResetGame(Game* game) {
    InitMap(&game->map);
    ClearPlayer(&game->playerA);
    ClearPlayer(&game->playerB);

    game->bonusCount = 0;
    for (int i = 0; i < MAX_BONUSES; i++) {
        game->bonuses[i].active = false;
    }

    InitGame(game);

    printf("\n重新开始游戏...\n");
}

void UpdateTimer(Game* game) {
    if (game->gameOver) return;

    // 计算经过的时间（秒）
    DWORD currentTime = GetTickCount();
    int elapsedSeconds = (currentTime - game->gameStartTime) / 1000;

    // 更新剩余时间
    game->remainingTime = GAME_TIME - elapsedSeconds;

    // 时间到
    if (game->remainingTime <= 0) {
        game->remainingTime = 0;

        if (game->playerA.score > game->playerB.score) {
            EndGame(game, 1);
        }
        else if (game->playerB.score > game->playerA.score) {
            EndGame(game, 2);
        }
        else {
            EndGame(game, 0);
        }
    }
}

void ProcessInput(Player* playerA, Player* playerB) {
    int a_new_dir_x = playerA->dir_x;
    int a_new_dir_y = playerA->dir_y;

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

    if (playerA->isDrawing && playerA->path_len > 0) {
        if (a_new_dir_x == -playerA->dir_x && a_new_dir_y == -playerA->dir_y) {
            a_new_dir_x = playerA->dir_x;
            a_new_dir_y = playerA->dir_y;
        }
    }

    playerA->dir_x = a_new_dir_x;
    playerA->dir_y = a_new_dir_y;

    // 玩家B输入处理
    int b_new_dir_x = playerB->dir_x;
    int b_new_dir_y = playerB->dir_y;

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

    if (playerB->isDrawing && playerB->path_len > 0) {
        if (b_new_dir_x == -playerB->dir_x && b_new_dir_y == -playerB->dir_y) {
            b_new_dir_x = playerB->dir_x;
            b_new_dir_y = playerB->dir_y;
        }
    }

    playerB->dir_x = b_new_dir_x;
    playerB->dir_y = b_new_dir_y;
}

void GenerateBonus(Game* game) {
    int activeBonusCount = 0;
    for (int i = 0; i < MAX_BONUSES; i++) {
        if (game->bonuses[i].active) {
            activeBonusCount++;
        }
    }

    if (activeBonusCount >= 3) {
        return;
    }

    // 找到空闲的奖励槽位
    int slot = -1;
    for (int i = 0; i < MAX_BONUSES; i++) {
        if (!game->bonuses[i].active) {
            slot = i;
            break;
        }
    }

    if (slot == -1) {
        return; // 没有空闲槽位
    }

    // 尝试生成奖励
    int attempts = 0;
    while (attempts < 100) {
        int x = rand() % MAP_SIZE;
        int y = rand() % MAP_SIZE;

        // 检查位置是否可用：必须是空地（0）
        int cell = GetMapCell(&game->map, x, y);

        // 调试信息
        if (attempts == 0) {
            printf("开始生成奖励方块...\n");
        }

        // 不能生成在障碍物、路径或领地内
        bool validPosition = false;
        if (cell == 0) { // 必须是空地
            // 检查是否已经有奖励在这个位置
            bool positionOccupied = false;
            for (int i = 0; i < MAX_BONUSES; i++) {
                if (game->bonuses[i].active &&
                    game->bonuses[i].x == x && game->bonuses[i].y == y) {
                    positionOccupied = true;
                    break;
                }
            }

            if (!positionOccupied) {
                // 检查是否在玩家初始领地内
                bool inPlayerATerritory = (x >= 4 && x <= 6 && y >= 4 && y <= 6);
                bool inPlayerBTerritory = (x >= MAP_SIZE - 7 && x <= MAP_SIZE - 5 &&
                    y >= MAP_SIZE - 7 && y <= MAP_SIZE - 5);

                if (!inPlayerATerritory && !inPlayerBTerritory) {
                    validPosition = true;
                }
            }
        }

        if (validPosition) {
            // 创建奖励
            game->bonuses[slot].x = x;
            game->bonuses[slot].y = y;
            game->bonuses[slot].type = (rand() % 2 == 0) ? 6 : 7; // 随机选择奖励类型
            game->bonuses[slot].active = true;
            game->bonuses[slot].spawnTime = GetTickCount();
            game->bonuses[slot].duration = 5000; // 5秒后消失
            if (slot >= game->bonusCount) {
                game->bonusCount = slot + 1;
            }

            // 关键修改：将奖励方块写入地图数组
            SetMapCell(&game->map, x, y, game->bonuses[slot].type);

            printf("成功生成奖励方块[%d]: 位置(%d,%d), 类型:%d(6=绿色加速,7=黄色实体化)\n",
                slot, x, y, game->bonuses[slot].type);
            return;
        }
        attempts++;
    }

    printf("警告：无法在100次尝试内生成奖励方块\n");
}

void UpdateBonuses(Game* game) {
    DWORD currentTime = GetTickCount();

    for (int i = 0; i < MAX_BONUSES; i++) {
        if (game->bonuses[i].active) {
            // 检查奖励是否过期（5秒后消失）
            if (currentTime - game->bonuses[i].spawnTime >= game->bonuses[i].duration) {
                if (GetMapCell(&game->map, game->bonuses[i].x, game->bonuses[i].y) == game->bonuses[i].type) {
                    SetMapCell(&game->map, game->bonuses[i].x, game->bonuses[i].y, 0);
                }
                game->bonuses[i].active = false;
                printf("奖励方块[%d]已过期\n", i);
            }
        }
    }
}

void CheckBonusCollision(Game* game) {
    for (int i = 0; i < MAX_BONUSES; i++) {
        if (game->bonuses[i].active) {
            if ((game->playerA.x == game->bonuses[i].x && game->playerA.y == game->bonuses[i].y) ||
                (game->playerB.x == game->bonuses[i].x && game->playerB.y == game->bonuses[i].y)) {

                Player* p = NULL;
                if (game->playerA.x == game->bonuses[i].x && game->playerA.y == game->bonuses[i].y) {
                    p = &game->playerA;
                }
                else if (game->playerB.x == game->bonuses[i].x && game->playerB.y == game->bonuses[i].y) {
                    p = &game->playerB;
                }

                if (!p) {
                    continue;
                }

                int finalColor = p->isDrawing ? (p->player_id + 2) : p->player_id;

                game->map.cells[game->bonuses[i].x][game->bonuses[i].y] = finalColor;

                ApplyBonus(game, p, game->bonuses[i].type);

                game->bonuses[i].active = false;

                printf("玩家%d 成功拾取奖励 %d\n", p->player_id, game->bonuses[i].type);
            }
        }
    }
}

void ApplyBonus(Game* game, Player* player, int bonusType) {
    switch (bonusType) {
    case 6: // 加速
        player->isSpeedUp = true;
        player->speedUpStartTime = GetTickCount();
        break;

    case 7: // 路径实体化
        if (player->isDrawing) {
            if (player->path_len < MAX_PATH_LEN) {
                player->path_x[player->path_len] = player->x;
                player->path_y[player->path_len] = player->y;
                player->path_len++;
            }
            ConvertPathToSolidTerritory(player, &game->map);
        }
        break;
    }
}

void DrawMap(Map* map) {
    for (int i = 0; i < MAP_SIZE; i++) {
        for (int j = 0; j < MAP_SIZE; j++) {
            int cell = map->cells[i][j];
            int x = i * BLOCK_SIZE;
            int y = j * BLOCK_SIZE;

            switch (cell) {
            case 0:
                setfillcolor(WHITE);
                break;
            case 1:
                setfillcolor(RGB(255, 200, 200));
                break;
            case 2:
                setfillcolor(RGB(200, 200, 255));
                break;
            case 3:
                setfillcolor(RED);
                break;
            case 4:
                setfillcolor(BLUE);
                break;
            case 5:
                setfillcolor(RGB(50, 50, 50));
                break;
            case 6:
                setfillcolor(GREEN);
                break;
            case 7:
                setfillcolor(YELLOW);
                break;
            default:
                setfillcolor(WHITE);
                break;
            }

            solidrectangle(x, y, x + BLOCK_SIZE, y + BLOCK_SIZE);

            // 为领地绘制边框
            if (cell == 1 || cell == 2) {
                setlinecolor(BLACK);
                rectangle(x, y, x + BLOCK_SIZE, y + BLOCK_SIZE);
            }

            // 为奖励方块绘制边框和文字
            if (cell == 6 || cell == 7) {
                // 绘制边框
                setlinecolor(BLACK);
                rectangle(x, y, x + BLOCK_SIZE, y + BLOCK_SIZE);

                // 添加文字标识
                settextcolor(BLACK);
                settextstyle(14, 0, _T("宋体"));
                setbkmode(TRANSPARENT);
                if (cell == 6) {
                    outtextxy(x + 5, y + 3, _T("加"));
                }
                else {
                    outtextxy(x + 5, y + 3, _T("实"));
                }

                // 添加闪烁效果
                static int pulse = 0;
                pulse = (pulse + 1) % 60;
                if (pulse < 30) {
                    // 绘制发光边框
                    setlinecolor(RGB(255, 255, 255));
                    setlinestyle(PS_SOLID, 2);
                    rectangle(x + 1, y + 1, x + BLOCK_SIZE - 1, y + BLOCK_SIZE - 1);
                    setlinestyle(PS_SOLID, 1);
                }
            }

            // 绘制网格线
            setlinecolor(LIGHTGRAY);
            rectangle(x, y, x + BLOCK_SIZE, y + BLOCK_SIZE);
        }
    }
}

void DrawGameScene(Game* game) {
    cleardevice();

    // 1. 绘制地图（包括奖励方块）
    DrawMap(&game->map);

    // 2. 绘制玩家
    DrawPlayer(&game->playerA);
    DrawPlayer(&game->playerB);

    // 3. 绘制计时器
    DrawTimer(game);

    // 4. 游戏结束时绘制结束画面
    if (game->gameOver) {
        DrawGameOver(game);
    }

    // 5. 绘制加速状态提示
    if (game->playerA.isSpeedUp) {
        settextstyle(14, 0, _T("宋体"));
        settextcolor(RED);
        setbkmode(TRANSPARENT);
        outtextxy(10, 40, _T("玩家A: 加速中"));
    }

    if (game->playerB.isSpeedUp) {
        settextstyle(14, 0, _T("宋体"));
        settextcolor(BLUE);
        setbkmode(TRANSPARENT);
        outtextxy(30 * BLOCK_SIZE - 150, 40, _T("玩家B: 加速中"));
    }

    // 6. 刷新缓冲区
    FlushBatchDraw();
}

void DrawPlayer(Player* player) {
    // 绘制玩家圆点
    setfillcolor(player->color);
    solidcircle(player->x * BLOCK_SIZE + BLOCK_SIZE / 2,
        player->y * BLOCK_SIZE + BLOCK_SIZE / 2,
        BLOCK_SIZE / 2 - 2);

    // 绘制玩家标识
    settextstyle(10, 0, _T("宋体"));
    settextcolor(BLACK);
    setbkmode(TRANSPARENT);

    if (player->player_id == 1) {
        outtextxy(player->x * BLOCK_SIZE + 6,
            player->y * BLOCK_SIZE + 5,
            _T("A"));
    }
    else {
        outtextxy(player->x * BLOCK_SIZE + 6,
            player->y * BLOCK_SIZE + 5,
            _T("B"));
    }
}

void DrawTimer(Game* game) {
    settextstyle(16, 0, _T("宋体"));
    settextcolor(BLACK);
    setbkmode(TRANSPARENT);

    // 显示剩余时间
    TCHAR time_text[50];
    int minutes = game->remainingTime / 60;
    int seconds = game->remainingTime % 60;
    _stprintf_s(time_text, 50, _T("时间: %02d:%02d"), minutes, seconds);
    outtextxy(10, 10, time_text);

    // 显示分数
    TCHAR score_text[50];
    _stprintf_s(score_text, 50, _T("A:%d  B:%d"), game->playerA.score, game->playerB.score);
    outtextxy(30 * BLOCK_SIZE - 150, 10, score_text);

    // 显示游戏时间进度条
    int timeBarWidth = 200;
    int timeBarHeight = 10;
    int timeBarX = (30 * BLOCK_SIZE - timeBarWidth) / 2;
    int timeBarY = 15;

    // 绘制时间条背景
    setfillcolor(LIGHTGRAY);
    solidrectangle(timeBarX, timeBarY, timeBarX + timeBarWidth, timeBarY + timeBarHeight);

    // 绘制时间条进度
    float timeRatio = (float)game->remainingTime / GAME_TIME;
    if (timeRatio < 0) timeRatio = 0;
    int progressWidth = (int)(timeBarWidth * timeRatio);

    if (timeRatio > 0.5) {
        setfillcolor(GREEN);
    }
    else if (timeRatio > 0.2) {
        setfillcolor(YELLOW);
    }
    else {
        setfillcolor(RED);
    }

    solidrectangle(timeBarX, timeBarY, timeBarX + progressWidth, timeBarY + timeBarHeight);

    // 绘制时间条边框
    setlinecolor(BLACK);
    rectangle(timeBarX, timeBarY, timeBarX + timeBarWidth, timeBarY + timeBarHeight);
}

void DrawGameOver(Game* game) {
    setfillcolor(RGB(128, 128, 128));
    solidrectangle(0, 0, 30 * BLOCK_SIZE, 30 * BLOCK_SIZE);

    // 绘制一个白色背景的对话框
    int dialogWidth = 400;
    int dialogHeight = 200;
    int dialogX = (30 * BLOCK_SIZE - dialogWidth) / 2;
    int dialogY = (30 * BLOCK_SIZE - dialogHeight) / 2;

    setfillcolor(WHITE);
    solidrectangle(dialogX, dialogY, dialogX + dialogWidth, dialogY + dialogHeight);

    // 绘制对话框边框
    setlinecolor(BLACK);
    rectangle(dialogX, dialogY, dialogX + dialogWidth, dialogY + dialogHeight);

    settextstyle(40, 0, _T("黑体"));
    settextcolor(BLACK);
    setbkmode(TRANSPARENT);

    const TCHAR* winText = _T("");
    if (game->winner == 1) {
        winText = _T("玩家A胜利!");
    }
    else if (game->winner == 2) {
        winText = _T("玩家B胜利!");
    }
    else if (game->winner == 0) {
        winText = _T("平局!");
    }

    int textWidth = textwidth(winText);
    int textX = dialogX + (dialogWidth - textWidth) / 2;

    outtextxy(textX, dialogY + 30, winText);

    settextstyle(20, 0, _T("宋体"));
    TCHAR finalScore[100];
    _stprintf_s(finalScore, 100, _T("最终得分: A:%d分  B:%d分"),
        game->playerA.score, game->playerB.score);

    int scoreWidth = textwidth(finalScore);
    int scoreX = dialogX + (dialogWidth - scoreWidth) / 2;
    outtextxy(scoreX, dialogY + 90, finalScore);

    settextstyle(16, 0, _T("宋体"));
    const TCHAR* hintText = _T("按R重新开始游戏，ESC退出");
    int hintWidth = textwidth(hintText);
    int hintX = dialogX + (dialogWidth - hintWidth) / 2;
    outtextxy(hintX, dialogY + 140, hintText);
}

// ==================== 主函数 ====================
int main() {
    // 初始化图形窗口
    initgraph(30 * 20, 30 * 20);
    setbkcolor(RGB(240, 240, 240));
    cleardevice();
    BeginBatchDraw();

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
    printf("------------------------------------\n");
    printf("奖励机制：\n");
    printf("绿色方块(加): 加速效果，移动间隔从65ms降至35ms，持续3秒\n");
    printf("黄色方块(实): 路径实体化，立即将当前路径变为领地\n");
    printf("奖励方块5秒后消失，随机生成\n");
    printf("====================================\n\n");

    // 初始化游戏
    Game game;
    InitGame(&game);

    // 主循环
    while (true) {
        if (GetAsyncKeyState(VK_ESCAPE) & 0x8000) {
            break;
        }

        if (game.gameOver && (GetAsyncKeyState('R') & 0x8000)) {
            ResetGame(&game);
        }

        if (!game.gameOver) {
            UpdateGame(&game);
        }

        DrawGameScene(&game);
        Sleep(120);
    }

    EndBatchDraw();
    closegraph();
    return 0;
}
