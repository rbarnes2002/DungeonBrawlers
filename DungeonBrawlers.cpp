//Dungeon Brawlers
//Code by Ryan Barnes

#include <iostream>
#include <vector>
#include <string>
#include <conio.h>
#include <windows.h>
#include <fstream>
#include <map>
#include <cstdlib>
#include <ctime>
#include <algorithm>
using namespace std;

//Sets the console text color using Windows API
void SetColor(int color) {
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), color);
}

//Procedurally generates a dungeon level with rooms and hallways,
//then populates it with gold, XP, enemies, and shops
vector<string> GenerateLevel(int width, int height, int numRooms) {
    vector<string> map(height, string(width, ' '));
    srand(time(0));

    struct Room { int x, y, w, h; };
    vector<Room> rooms;

    for (int i = 0; i < numRooms; ++i) {
        int w = 4 + rand() % 6;
        int h = 3 + rand() % 4;
        int x = rand() % (width - w - 1);
        int y = rand() % (height - h - 1);
        Room newRoom = {x, y, w, h};

        bool overlaps = false;
        for (auto& r : rooms) {
            if (x < r.x + r.w && x + w > r.x && y < r.y + r.h && y + h > r.y) {
                overlaps = true;
                break;
            }
        }
        if (overlaps) continue;

        for (int i = y; i < y + h; ++i)
            for (int j = x; j < x + w; ++j)
                map[i][j] = '.';

        if (!rooms.empty()) {
            Room& prev = rooms.back();
            int cx1 = x + w / 2, cy1 = y + h / 2;
            int cx2 = prev.x + prev.w / 2, cy2 = prev.y + prev.h / 2;
            if (rand() % 2) {
                for (int x1 = min(cx1, cx2); x1 <= max(cx1, cx2); ++x1) map[cy1][x1] = '.';
                for (int y1 = min(cy1, cy2); y1 <= max(cy1, cy2); ++y1) map[y1][cx2] = '.';
            } else {
                for (int y1 = min(cy1, cy2); y1 <= max(cy1, cy2); ++y1) map[y1][cx1] = '.';
                for (int x1 = min(cx1, cx2); x1 <= max(cx1, cx2); ++x1) map[cy2][x1] = '.';
            }
        }
        rooms.push_back(newRoom);
    }

    if (!rooms.empty()) {
        Room& start = rooms[0];
        map[start.y + 1][start.x + 1] = '@';
        Room& end = rooms.back();
        map[end.y + 1][end.x + 1] = '%';
    }

    for (int i = 0; i < 15; ++i) {
        int x = rand() % width, y = rand() % height;
        if (map[y][x] == '.') map[y][x] = "$*"[rand() % 2];
    }
    for (int i = 0; i < 10; ++i) {
        int x = rand() % width, y = rand() % height;
        if (map[y][x] == '.') map[y][x] = 'A' + rand() % 3;
    }
    for (int i = 0; i < 3; ++i) {
        int x = rand() % width, y = rand() % height;
        if (map[y][x] == '.') map[y][x] = '#';
    }

    return map;
}

//Player Struct
struct Player {
    int x = 0, y = 0, hp = 20, maxHP = 20;
    int xp = 0, xpNext = 15, gold = 85, level = 1, attack = 1, floor = 0;
    string ability = "brawler";
    vector<string> inventory;
};

Player player;
vector<vector<string>> dungeonFloors;

void ClearScreen() { system("cls"); }

//Draws HUD for player stats
void DrawHUD() {
    cout << "+-------------------------------------------------------------+\n";
    cout << "| HP: " << player.hp << "/" << player.maxHP << " | XP: " << player.xp << "/" << player.xpNext << " *"
         << " | Gold: " << player.gold << " $ | Level: " << player.level << "              |\n";
    cout << "| Ability: " << player.ability << " | Save: [&] | Inventory: [I] | Help: [?]     |\n";
    cout << "| Legend: @=You $=Gold *=XP A-Z=Enemies #=Shop %=Next         |\n";
    cout << "+-------------------------------------------------------------+\n";
}

//Draws the actual map
void DrawMap() {
    auto& map = dungeonFloors[player.floor];
    for (size_t i = 0; i < map.size(); i++) {
        for (size_t j = 0; j < map[i].length(); j++) {
            char ch = map[i][j];
            if (i == player.y && j == player.x) { SetColor(7); cout << '@'; }
            else {
                if (ch >= 'A' && ch <= 'Z') SetColor(12);
                else {
                    switch (ch) {
                        case '$': SetColor(14); break;
                        case '*': SetColor(10); break;
                        case '%': SetColor(11); break;
                        case '#': SetColor(13); break;
                        default: SetColor(7); break;
                    }
                }
                cout << ch;
            }
        }
        cout << endl;
    }
    SetColor(7);
}

//Help
void ShowHelp() {
    ClearScreen();
    cout << "=== HOW TO BRAWL ===\n@=You $=Gold *=XP A-Z=Enemies #=Shop %=Next Floor\nWASD to move, I=Inventory, ?=Help, &=Save, ESC=Pause\nPress any key...\n";
    _getch();
}

//Save Game
void SaveGame() {
    ofstream f("save.dat");
    f << player.x << ' ' << player.y << ' ' << player.hp << ' ' << player.maxHP << ' ' << player.xp << ' ' << player.xpNext << ' ' << player.gold << ' ' << player.level << ' ' << player.attack << ' ' << player.floor << '\n';
    f << player.ability << '\n';
    for (auto& item : player.inventory) f << item << '\n';
    f.close();
    cout << "Saved!\n"; system("pause");
}

//Load Game
void LoadGame() {
    ifstream f("save.dat");
    if (!f) { cout << "No save file.\n"; system("pause"); return; }
    f >> player.x >> player.y >> player.hp >> player.maxHP >> player.xp >> player.xpNext >> player.gold >> player.level >> player.attack >> player.floor;
    f.ignore(); getline(f, player.ability);
    string line; player.inventory.clear();
    while (getline(f, line)) player.inventory.push_back(line);
    dungeonFloors.clear(); for (int i = 0; i <= player.floor; ++i) dungeonFloors.push_back(GenerateLevel(40, 20, 6));
    cout << "Loaded!\n"; system("pause");
}

//Pause Menu
bool PauseMenu() {
    ClearScreen();
    cout << "1) Save\n2) Load\n3) Resume\n4) Exit\n> ";
    int ch; cin >> ch;
    if (ch == 1) SaveGame();
    if (ch == 2) LoadGame();
    return ch != 4;
}

//Inventory Screen
void InventoryScreen() {
    ClearScreen();
    cout << "=== INVENTORY ===\n";
    if (player.inventory.empty()) cout << "(empty)\n";
    else for (auto& item : player.inventory) cout << "- " << item << '\n';
    system("pause");
}

//Level Up
void LevelUpScreen() {
    ClearScreen();
    player.level++; player.xp = 0; player.xpNext += 5;
    cout << "LEVEL UP!\n1) +5 HP\n2) +1 ATK\n3) Learn Ability\n> ";
    int c; cin >> c;
    if (c == 1) { player.maxHP += 5; player.hp = player.maxHP; }
    else if (c == 2) player.attack++;
    else if (c == 3) player.ability = "Fireball";
}

//Shop
void ShopScreen() {
    ClearScreen();
    cout << "=== SHOP ===\n1) Potion (10g)\n2) Sword (+1 atk, 30g)\n3) Exit\n> ";
    int c; cin >> c;
    if (c == 1 && player.gold >= 10) { player.gold -= 10; player.hp = min(player.hp + 10, player.maxHP); }
    else if (c == 2 && player.gold >= 30) { player.gold -= 30; player.attack++; player.inventory.push_back("Sword"); }
    else cout << "Can't buy.\n";
    system("pause");
}

//Battle screen
void Battle(char enemy) {
    int enemyHP = 5 + (enemy - 'A') * 2;
    while (enemyHP > 0 && player.hp > 0) {
        ClearScreen();
        cout << "Enemy " << enemy << " HP: " << enemyHP << "\n";
        cout << "Your HP: " << player.hp << "\nAttack (A) or Ability (B)? ";
        char c = _getch();
        if (c == 'a' || c == 'A') enemyHP -= player.attack;
        else if (c == 'b' || c == 'B') enemyHP -= 3;
        if (enemyHP > 0) player.hp -= 1 + (enemy - 'A');
    }
    if (player.hp > 0) {
        cout << "Defeated " << enemy << "!\n";
        player.xp += 5;
        if (player.xp >= player.xpNext) LevelUpScreen();
    } else {
        cout << "You died.\n"; system("pause"); exit(0);
    }
    system("pause");
}

//The game
void GameLoop() {
    if (dungeonFloors.empty()) dungeonFloors.push_back(GenerateLevel(40, 20, 6));
    auto& map = dungeonFloors[player.floor];
    for (size_t y = 0; y < map.size(); y++)
        for (size_t x = 0; x < map[y].size(); x++)
            if (map[y][x] == '@') { player.x = x; player.y = y; }

    while (true) {
        ClearScreen(); DrawHUD(); DrawMap();
        char ch = _getch();
        int nx = player.x, ny = player.y;
        if (ch == 'w') ny--; else if (ch == 's') ny++;
        else if (ch == 'a') nx--; else if (ch == 'd') nx++;
        else if (ch == 27) { if (!PauseMenu()) return; continue; }
        else if (ch == '?') { ShowHelp(); continue; }
        else if (ch == '&') { SaveGame(); continue; }
        else if (ch == 'i' || ch == 'I') { InventoryScreen(); continue; }

        if (ny >= 0 && ny < map.size() && nx >= 0 && nx < map[0].size()) {
            char tile = map[ny][nx];
            if (tile == '%') { player.floor++; if (player.floor >= dungeonFloors.size()) dungeonFloors.push_back(GenerateLevel(40, 20, 6)); GameLoop(); return; }
            else if (tile >= 'A' && tile <= 'Z') { Battle(tile); map[ny][nx] = '.'; }
            else if (tile == '#') ShopScreen();
            else if (tile == '$') { player.gold += 5; map[ny][nx] = '.'; }
            else if (tile == '*') { player.xp += 3; map[ny][nx] = '.'; if (player.xp >= player.xpNext) LevelUpScreen(); }
            player.x = nx; player.y = ny;
        }
    }
}

void MainMenu() {
    while (true) {
        ClearScreen();
        cout << "=== DUNGEON BRAWLERS ===\n1) New\n2) Load\n3) Help\n4) Exit\n> ";
        int c; cin >> c;
        if (c == 1) { player = Player(); dungeonFloors.clear(); GameLoop(); }
        else if (c == 2) { LoadGame(); GameLoop(); }
        else if (c == 3) ShowHelp();
        else return;
    }
}

//the start
int main() {
    MainMenu();
    return 0;
}
