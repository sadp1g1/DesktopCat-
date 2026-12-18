#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <ctime>
#include <vector>

namespace config {
constexpr double walkSpeed = 45;
constexpr double runSpeed = 190;
constexpr double gravity = 1800;
constexpr double taskbarSnapDistance = 40;
constexpr double shakeDistance = 22;
constexpr size_t shakeTurns = 3;
constexpr double shakeWindow = 1;
constexpr double pounceTime = 0.38;
constexpr int spriteW = 44;
constexpr int spriteH = 32;
constexpr int padX = 12;
constexpr int padTop = 30;
constexpr int canvasW = spriteW + padX * 2;
constexpr int canvasH = spriteH + padTop;
}

struct Color { char symbol; uint32_t rgb; };
struct Palette { const Color* colors; int count; };
struct Layer { int x, y, w, h; const char* pixels; };
enum class Eyes { open, closed, happy, wide };
struct Frame { const Layer* body; const Layer* scarf; int scarfX, scarfY, headX, headY; Eyes eyes; };
struct Animation { const Frame* frames; int count; };
struct Coat { const wchar_t* name; Palette palette; };
struct Hat { const wchar_t* name; const Layer* front; const Layer* back; Palette palette; bool showsScarf; };

static const Layer headOpenEars = {-11, -12, 23, 21,
    ".....k...........k....."
    "....kgk.........kqk...."
    "...kgggk.......kqqqk..."
    "..kggpggk.....kqqpqqk.."
    "..kggpggkkkkkkkqqpqqk.."
    ".kggpppgggdgdqqqpppqqk."
    ".kggpgggggdgdqqqqqpqqk."
    ".kggggggggdgdqqqqqqqqk."
    "..kggggggggggqqqqqqqk.."
    ".kgggggggggggqqqqqqqqk."
    ".kgggiuiggggggqiuiqqqk."
    "kgggihhuigggggihhuiqqqk"
    "kgggihhuigggggihhuigggk"
    "kgggiuuuigggggiuuuigggk"
    ".kgggiuhgwwpwwgiuhgggk."
    ".kppggggwwwbwwwggggppk."
    "..kggggwwwbwbwwwggggk.."
    "...kggggwwwwwwwggggk..."
    "....kggggwwwwwggggk...."
    ".....kkgggggggggkk....."
    ".......kkkkkkkkk......."};

static const Layer headOpen = {-11, -8, 23, 17,
    ".......kkkkkkkkk......."
    ".....kkgggdgdqqqkk....."
    "....kgggggdgdqqqqqk...."
    "...kggggggdgdqqqqqqk..."
    "..kggggggggggqqqqqqqk.."
    ".kgggggggggggqqqqqqqqk."
    ".kgggiuiggggggqiuiqqqk."
    "kgggihhuigggggihhuiqqqk"
    "kgggihhuigggggihhuigggk"
    "kgggiuuuigggggiuuuigggk"
    ".kgggiuhgwwpwwgiuhgggk."
    ".kppggggwwwbwwwggggppk."
    "..kggggwwwbwbwwwggggk.."
    "...kggggwwwwwwwggggk..."
    "....kggggwwwwwggggk...."
    ".....kkgggggggggkk....."
    ".......kkkkkkkkk......."};

static const Layer headClosedEars = {-11, -12, 23, 21,
    ".....k...........k....."
    "....kgk.........kqk...."
    "...kgggk.......kqqqk..."
    "..kggpggk.....kqqpqqk.."
    "..kggpggkkkkkkkqqpqqk.."
    ".kggpppgggdgdqqqpppqqk."
    ".kggpgggggdgdqqqqqpqqk."
    ".kggggggggdgdqqqqqqqqk."
    "..kggggggggggqqqqqqqk.."
    ".kgggggggggggqqqqqqqqk."
    ".kggggggggggggqqqqqqqk."
    "kgggbgggbgggggbqqqbqqqk"
    "kggggbbbgggggggbbbqgggk"
    "kgggggggggggggggggggggk"
    ".kgggggggwwpwwgggggggk."
    ".kppggggwwwbwwwggggppk."
    "..kggggwwwbwbwwwggggk.."
    "...kggggwwwwwwwggggk..."
    "....kggggwwwwwggggk...."
    ".....kkgggggggggkk....."
    ".......kkkkkkkkk......."};

static const Layer headClosed = {-11, -8, 23, 17,
    ".......kkkkkkkkk......."
    ".....kkgggdgdqqqkk....."
    "....kgggggdgdqqqqqk...."
    "...kggggggdgdqqqqqqk..."
    "..kggggggggggqqqqqqqk.."
    ".kgggggggggggqqqqqqqqk."
    ".kggggggggggggqqqqqqqk."
    "kgggbgggbgggggbqqqbqqqk"
    "kggggbbbgggggggbbbqgggk"
    "kgggggggggggggggggggggk"
    ".kgggggggwwpwwgggggggk."
    ".kppggggwwwbwwwggggppk."
    "..kggggwwwbwbwwwggggk.."
    "...kggggwwwwwwwggggk..."
    "....kggggwwwwwggggk...."
    ".....kkgggggggggkk....."
    ".......kkkkkkkkk......."};

static const Layer headHappyEars = {-11, -12, 23, 21,
    ".....k...........k....."
    "....kgk.........kqk...."
    "...kgggk.......kqqqk..."
    "..kggpggk.....kqqpqqk.."
    "..kggpggkkkkkkkqqpqqk.."
    ".kggpppgggdgdqqqpppqqk."
    ".kggpgggggdgdqqqqqpqqk."
    ".kggggggggdgdqqqqqqqqk."
    "..kggggggggggqqqqqqqk.."
    ".kgggggggggggqqqqqqqqk."
    ".kggggggggggggqqqqqqqk."
    "kggggggggggggggqqqqqqqk"
    "kggggbbbgggggggbbbqgggk"
    "kgggbgggbgggggbgggbgggk"
    ".kgggggggwwpwwgggggggk."
    ".kppggggwwwbwwwggggppk."
    "..kggggwwwbwbwwwggggk.."
    "...kggggwwwwwwwggggk..."
    "....kggggwwwwwggggk...."
    ".....kkgggggggggkk....."
    ".......kkkkkkkkk......."};

static const Layer headHappy = {-11, -8, 23, 17,
    ".......kkkkkkkkk......."
    ".....kkgggdgdqqqkk....."
    "....kgggggdgdqqqqqk...."
    "...kggggggdgdqqqqqqk..."
    "..kggggggggggqqqqqqqk.."
    ".kgggggggggggqqqqqqqqk."
    ".kggggggggggggqqqqqqqk."
    "kggggggggggggggqqqqqqqk"
    "kggggbbbgggggggbbbqgggk"
    "kgggbgggbgggggbgggbgggk"
    ".kgggggggwwpwwgggggggk."
    ".kppggggwwwbwwwggggppk."
    "..kggggwwwbwbwwwggggk.."
    "...kggggwwwwwwwggggk..."
    "....kggggwwwwwggggk...."
    ".....kkgggggggggkk....."
    ".......kkkkkkkkk......."};

static const Layer headWideEars = {-11, -12, 23, 21,
    ".....k...........k....."
    "....kgk.........kqk...."
    "...kgggk.......kqqqk..."
    "..kggpggk.....kqqpqqk.."
    "..kggpggkkkkkkkqqpqqk.."
    ".kggpppgggdgdqqqpppqqk."
    ".kggpgggggdgdqqqqqpqqk."
    ".kggggggggdgdqqqqqqqqk."
    "..kggggggggggqqqqqqqk.."
    ".kgggiiigggggqqiiiqqqk."
    ".kggihhuigggggihhuiqqk."
    "kgggihhuigggggihhuiqqqk"
    "kgggiuuuigggggiuuuigggk"
    "kgggiuuhigggggiuuhigggk"
    ".kgggiiigwwpwwgiiigggk."
    ".kppggggwwwbwwwggggppk."
    "..kggggwwwbwbwwwggggk.."
    "...kggggwwwwwwwggggk..."
    "....kggggwwwwwggggk...."
    ".....kkgggggggggkk....."
    ".......kkkkkkkkk......."};

static const Layer headWide = {-11, -8, 23, 17,
    ".......kkkkkkkkk......."
    ".....kkgggdgdqqqkk....."
    "....kgggggdgdqqqqqk...."
    "...kggggggdgdqqqqqqk..."
    "..kggggggggggqqqqqqqk.."
    ".kgggiiigggggqqiiiqqqk."
    ".kggihhuigggggihhuiqqk."
    "kgggihhuigggggihhuiqqqk"
    "kgggiuuuigggggiuuuigggk"
    "kgggiuuhigggggiuuhigggk"
    ".kgggiiigwwpwwgiiigggk."
    ".kppggggwwwbwwwggggppk."
    "..kggggwwwbwbwwwggggk.."
    "...kggggwwwwwwwggggk..."
    "....kggggwwwwwggggk...."
    ".....kkgggggggggkk....."
    ".......kkkkkkkkk......."};

static const Layer walkBody0 = {2, 8, 31, 24,
    "..kkk.........................."
    ".kwwwk........................."
    ".kwwwk........................."
    "kwwwwk........................."
    "kwwwwk........................."
    "kwwwwk........................."
    "kwwwk.........................."
    "kgggk.........................."
    "kgggdk.......kkkkkkkkkkk......."
    "kgggdk.....kkqqqqqggggggkk....."
    ".kdddgkk.kkqqqqqqqqgggggggkk..."
    ".kdddggdkqqqqqqqqqggggggggggk.."
    "..kggggkgqqqqqqqqqgggggggggggk."
    "...kgggkggqqqqqqqggggggggggggk."
    "....kkkggggggqggggggggggggggggk"
    "......kkgggggggggggggggggggggk."
    ".......kggkkkkgggggggggkkkkggk."
    "........kkggggkwwwwwwwkggggkk.."
    "........kkggggkwwwwwwwkggggk..."
    "........kkggggkwwwwwwwkggggk..."
    "........kkggggkkkkkkkkkggggk..."
    "........kkggggk.......kggggk..."
    "........kkwwwwk.......kwwwwk..."
    ".........kkkkk.........kkkk...."};

static const Layer scarf11 = {-1, -1, 13, 7,
    ".kkkkkkkkkkk."
    "ksssssssssssk"
    "ksssssssssssk"
    ".kktttkkkkkk."
    "..ktttk......"
    "..ktttk......"
    "...kkk......."};

static const Layer walkBody1 = {3, 9, 30, 23,
    "..kkk........................."
    ".kwwwk........................"
    "kwwwwk........................"
    "kwwwwk........................"
    "kwwwwk........................"
    "kwwwk........................."
    "kwwwk.......kkkkkkkkkkk......."
    "kgggk.....kkqqqqqggggggkk....."
    "kggggkk.kkqqqqqqqqgggggggkk..."
    "kgggggdkqqqqqqqqqggggggggggk.."
    "kdddggkgqqqqqqqqqgggggggggggk."
    ".kggggkggqqqqqqqggggggggggggk."
    "..kkdkggggggqggggggggggggggggk"
    "....kkkgggggggggggggggggggggk."
    "......kgggggggggggggggggggggk."
    ".......kkkkggwwwwwwwkkkkgggkk."
    "......kggggkwwwwwwwkggggkkkdk."
    "......kggggkwwwwwwwkggggkdddk."
    "......kggggkkkkkkkkkggggkdddk."
    "......kggggkddk....kggggkdddk."
    "......kwwwwkddk....kwwwwkdddk."
    ".......kkkkwwwk.....kkkkwwwwk."
    "..........kkkk..........kkkk.."};

static const Layer walkBody2 = {2, 8, 32, 24,
    "..kkk..........................."
    ".kwwwk.........................."
    ".kwwwk.........................."
    "kwwwwk.........................."
    "kwwwwk.........................."
    "kwwwwk.........................."
    "kwwwk..........................."
    "kgggk..........................."
    "kgggdk.......kkkkkkkkkkk........"
    "kgggdk.....kkqqqqqggggggkk......"
    ".kdddgkk.kkqqqqqqqqgggggggkk...."
    ".kdddggdkqqqqqqqqqggggggggggk..."
    "..kggggkgqqqqqqqqqgggggggggggk.."
    "...kgggkggqqqqqqqggggggggggggk.."
    "....kkkggggggqggggggggggggggggk."
    "......kkgggggggggggggggggggggkk."
    "......kkkkgggggggggkkkkggggggkdk"
    ".....kggggkgggwwwwkggggkwgggkddk"
    ".....kggggkgwwwwwwkggggkwwkkdddk"
    ".....kggggkkkwwwwwkggggkkkkddddk"
    ".....kggggk.kkkkkkkggggk..kddddk"
    ".....kggggk.kddddkkggggk..kddddk"
    ".....kwwwwk.kwwwwkkwwwwk..kwwwwk"
    "......kkkk...kkkk..kkkk....kkkk."};

static const Layer sitBody0 = {3, 14, 28, 18,
    "....................k......."
    ".................kkkgkkk...."
    "................kgggggggk..."
    "...............kgggggggggk.."
    "...............kgggggggggk.."
    "..............kgggggggggggk."
    ".............kgggggggwggggk."
    "............kqqqggggwwwgggk."
    "...........kqqqqqggwwwwwgggk"
    "..........kqqqqqqggwwwwwggk."
    "..........kqqqqqqqwwwwwwwgk."
    ".........kqqqqqqqgwwwwwwwggk"
    ".kkkk.....kqqqqqkkkkwwkkkkk."
    "kwwwwkkkkkkqqqqkggggkkggggk."
    "kwwwwggdggdkgqgkggggkkggggk."
    "kwwwwggdggdgkggkggggkkggggk."
    ".kwwwggdggdgkkgkwwwwkkwwwwk."
    "..kkkkkkkkkk..kkkkkkkkkkkk.."};

static const Layer scarf12 = {-1, -1, 14, 7,
    ".kkkkkkkkkkkk."
    "kssssssssssssk"
    "kssssssssssssk"
    ".kktttkkkkkkk."
    "..ktttk......."
    "..ktttk......."
    "...kkk........"};

static const Layer sitBody1 = {3, 14, 28, 18,
    "....................k......."
    ".................kkkgkkk...."
    "................kgggggggk..."
    "...............kgggggggggk.."
    "...............kgggggggggk.."
    "..............kgggggggggggk."
    ".............kgggggggwggggk."
    ".kkk........kqqqggggwwwgggk."
    "kwwwk......kqqqqqggwwwwwgggk"
    "kwwwwk....kqqqqqqggwwwwwggk."
    "kwwwwk....kqqqqqqqwwwwwwwgk."
    "kwwwwgk..kqqqqqqqgwwwwwwwggk"
    ".kwwwgdkk.kqqqqqkkkkwwkkkkk."
    ".kggggdggkkqqqqkggggkkggggk."
    "..kgggdgggdkgqgkggggkkggggk."
    "...kdddgggdgkggkggggkkggggk."
    "....kkggggdgkkgkwwwwkkwwwwk."
    "......kkkkkk..kkkkkkkkkkkk.."};

static const Layer sleepBody0 = {4, 19, 29, 13,
    ".........kkkkkkkkkkk........."
    ".....kkkkqqqqgggggggkkkk....."
    "....kqqqqqqqqgggggggggggk...."
    "..kkqqqqqqqqqqgggggggggggkk.."
    ".kggqqqqqqqqqggggggggggggggk."
    ".kggqqqqqqqqqggggggggggggggk."
    "kggggqqqqqqqggggggggggggggggk"
    ".kkkkkggqggggggggggggggggggk."
    "kggdddkkkkkkkkkkkkkggggggggk."
    "kggdgggddggggwwwwwwkgggggkk.."
    "kggdgggddggggwwwwwwkggggk...."
    ".kkdgggddggggwwwwwwkkkkk....."
    "...kkkkkkkkkkkkkkkkk........."};

static const Layer sleepBody1 = {4, 18, 28, 14,
    ".........kkkkkkkkkkk........"
    "......kkkqqqggggggggkkk....."
    "....kkqqqqqqqggggggggggkk..."
    "...kqqqqqqqqqggggggggggggk.."
    "..kqqqqqqqqqqqggggggggggggk."
    ".kggqqqqqqqqqggggggggggggggk"
    ".kggqqqqqqqqqggggggggggggggk"
    ".kgggqqqqqqqgggggggggggggggk"
    ".kkkkkggqggggggggggggggggggk"
    "kggdddkkkkkkkkkkkkkgggggggk."
    "kggdgggddggggwwwwwwkgggggk.."
    "kggdgggddggggwwwwwwkgggkk..."
    ".kkdgggddggggwwwwwwkkkk....."
    "...kkkkkkkkkkkkkkkkk........"};

static const Layer heldBody0 = {8, 14, 25, 18,
    ".............kkkkk......."
    "............kgggggk......"
    "...........kgggggggk....."
    "..........kgggggggggk...."
    "..........kggggwwgggk...."
    ".......kkkkgggwwwwggkkkk."
    "......kggggkgwwwwwwkggggk"
    "......kggggkgwwwwwwkggggk"
    ".kkk..kggggkgwwwwwwkggggk"
    "kwwwk.kggggkgwwwwwwkggggk"
    "kwwwwkkwwwwkgwwwwwwkwwwwk"
    "kwwwwk.kkkkggwwwwwwgkkkk."
    "kwwwwgkk..kkkkwwwkkkk...."
    ".kwwwggdkkggggkwkggggk..."
    "..kggggddkggggkwkggggk..."
    "...kgggddkggggkgkggggk..."
    "....kddddkwwwwkkkwwwwk..."
    ".....kkkkkkkkk...kkkk...."};

static const Layer stalkBody0 = {5, 4, 36, 28,
    ".......kkk.........................."
    "......kwwwk........................."
    ".....kwwwwk........................."
    "....kwwwwwk........................."
    "...kwwwwwk.........................."
    "..kgwwwwk..........................."
    ".kggwwwk............................"
    ".kggggk............................."
    "kdggggk............................."
    "kdgggk.............................."
    "kdgggk..k..........................."
    "kdddkkkkgkkk........................"
    "kggkkgqqqgggkk......................"
    "kgkgqqqqqqqgggk....................."
    ".kggqqqqqqqggggk...................."
    ".kgqqqqqqqqqgggk...................."
    "kgggqqqqqqqgggggkkkkkk.............."
    "kgggqqqqqqqgggggggggggkk............"
    "kgggggqqqgggggggggggggggk..........."
    "kggggggggggggggggggggggggk.........."
    "kggggggggggggggggggggggggk.........."
    ".kggggggggggggggggggggkkkkkkkkk....."
    ".kgggkkkkggggggggggggkgggggggggkkkk."
    "..kgkggggkgggggggggggkgggggggwwwwwwk"
    "...kkggggkgggggggggggkgggggggwwwwwwk"
    "....kggggkgggggggggggkgggggggwwwwwwk"
    "....kwwwwkkkkkkgkkkkkkkkkkkggwwwwwwk"
    ".....kkkk......k......kkkk.kkkkkkkk."};

static const Layer stalkBody1 = {1, 4, 40, 28,
    ".kkk...................................."
    "kwwwk..................................."
    "kwwwk..................................."
    "kwwwk..................................."
    "kwwwk..................................."
    "kwwwk..................................."
    "kwwwgk.................................."
    "kggggk.................................."
    "kggggk.................................."
    ".kgggdk................................."
    ".kgggdk...k............................."
    ".kddddgkkkgkkk.........................."
    "..kggkkgqqqgggkk........................"
    "..kgkgqqqqqqqgggk......................."
    "...kggqqqqqqqggggk......................"
    "...kgqqqqqqqqqgggk.k...................."
    "..kgggqqqqqqqgggggkgkkkkkk.............."
    "..kgggqqqqqqqgggggggggggggkk............"
    "..kgggggqqqgggggggggggggggggk..........."
    "..kggggggggggggggggggggggggggk.........."
    "..kggggggggggggggggggggggggggk.........."
    "...kggggggggggggggggggggggkkkkkkkkk....."
    "...kgggkkkkggggggggggggggkgggggggggkkkk."
    "....kgkggggkgggggggggggggkgggggggwwwwwwk"
    ".....kkggggkgggggggggggggkgggggggwwwwwwk"
    "......kggggkkggggggggggggkgggggggwwwwwwk"
    "......kwwwwk.kkkkkkgkkkkkkkkkkkggwwwwwwk"
    ".......kkkk........k......kkkk.kkkkkkkk."};

static const Layer pounceBody0 = {0, 10, 40, 22,
    ".kkk...................................."
    "kwwwk..................................."
    "kwwwk..................................."
    "kwwwwk.................................."
    "kwwwwk.........kkkkkkkkk................"
    "kwwwwk........kgggggggggk..............."
    ".kwwwgk...kkkkgggggggggggk.............."
    ".kggggk.kkqqqqggggggggggggk............."
    ".kggggdkqqqqqqqggggggggggggk............"
    "..kgggdkqqqqqqqqggggggggggkkkkk........."
    "..kdddkgqqqqqqqgggggggggkkkkgggkkk......"
    "...kggkggqqqqqggggwwwwwkggggkkkgggkk...."
    "....kkgggggqggggwwwwwwwkgggggggkwwwwkk.."
    ".....kkggggggggwwwwwwwwkggggggggkkwwwwk."
    "......kggggggkkkkkwwwwwwkgggwwwwwwkwwwwk"
    "......kkggggkgggggkwwwwgkkkgwwwwwwwkwwwk"
    ".....kwkggkkggggggkkkkkk...kwwwwwwwwkkk."
    "....kwwwkkwwwwwgggk.........kkkwwwwwk..."
    "....kwwwkwwwwwwggk.............kkkkk...."
    "....kwwwkwwwwwwkk......................."
    ".....kkkkwwwwwk........................."
    ".........kkkkk.........................."};

static const Layer pounceBody1 = {0, 12, 40, 20,
    ".kkk...................................."
    "kwwwk..................................."
    "kwwwk..........kkkkkkkkk................"
    "kwwwwk........kgggggggggk..............."
    "kwwwwk....kkkkgggggggggggk.............."
    ".kwwwgk.kkqqqqggggggggggggk............."
    ".kdddgdkqqqqqqqggggggggggggk............"
    ".kggggdkqqqqqqqqggggggggggkkkkk........."
    "..kgggkgqqqqqqqgggggggggkkkkgggkkk......"
    "...kddkggqqqqqggggwwwwwkggggkkkgggkk...."
    "....kkgggggqggggwwwwwwwkgggggggkwwwwkk.."
    ".....kkggggggggwwwwwwwwkggggggggkkwwwwk."
    "......kggggggkkkkkwwwwwwkgggwwwwwwkwwwwk"
    ".......kggggkgggggkwwwwgkkkgwwwwwwwkwwwk"
    "......kkggkkggggggkkkkkk...kwwwwwwwwkkk."
    ".....kwwkkwwwwwgggk.........kkkwwwwwk..."
    "....kwwwkwwwwwwggk.............kkkkk...."
    "....kwwwkwwwwwwkk......................."
    "....kwwwkwwwwwk........................."
    ".....kkkkkkkkk.........................."};

static const Layer pinBody0 = {3, 2, 41, 30,
    "........kkk.............................."
    ".......kwwwk............................."
    "......kwwwwk............................."
    ".....kwwwwwk............................."
    "....kwwwwwk.............................."
    "...kgwwwwk..............................."
    "..kggwwwk................................"
    "..kggggk................................."
    "..kggggk................................."
    ".kdgggk.................................."
    ".kddddk.k................................"
    ".kdddkkkgkkk............................."
    ".kggkgggggggk............................"
    ".kgkggqqqggggk..........................."
    ".kkgqqqqqqqgggk.........................."
    ".kggqqqqqqqggggk........................."
    ".kgqqqqqqqqqgggkkkkkkk..................."
    ".kggqqqqqqqgggggggggggkk................."
    "kgggqqqqqqqgggggggggggggkk..............."
    "kgggggqqqgggggggggggggggggk.............."
    "kggggggggggggggggggggggggggk............."
    ".kgggggggggggggggggggggggggk............."
    ".kggggggggggggggggggggggggggk............"
    ".kggggkkkkggggggggggggggkkkkkkk.........."
    "..kggkggggkggggggggggggkgggggggkkkkk....."
    "...kgkggggkggggggggggggkgggggggwwwwwkkk.."
    "....kkggggkggggggggggggkgggggggwwwwwwwwk."
    ".....kggggkkkgggggggggkkkkkggggwwwwwwwwwk"
    ".....kwwwwk..kkkkkkkkk.....kkkkkwwwwwwwwk"
    "......kkkk......................kkkkkkkk."};

static const Layer pinBody1 = {0, 2, 44, 30,
    ".kkk........................................"
    "kwwwk......................................."
    "kwwwk......................................."
    "kwwwk......................................."
    "kwwwdk......................................"
    "kwwwdk......................................"
    "kwwwdk......................................"
    ".kggggk....................................."
    ".kggggk....................................."
    ".kggggk....................................."
    "..kdddgk...k................................"
    "..kdddggkkkgkkk............................."
    "...kgggkgggggggk............................"
    "...kggkggqqqggggk..........................."
    "....kkgqqqqqqqgggk.........................."
    "....kggqqqqqqqggggk........................."
    "....kgqqqqqqqqqgggkkkkkkk..................."
    "....kggqqqqqqqgggggggggggkk................."
    "...kgggqqqqqqqgggggggggggggkk..............."
    "...kgggggqqqgggggggggggggggggk.............."
    "...kggggggggggggggggggggggggggk............."
    "....kgggggggggggggggggggggggggk............."
    "....kggggggggggggggggggggggggggk............"
    "....kggggkkkkggggggggggggggkkkkkkk.........."
    ".....kggkggggkggggggggggggkgggggggkkkkk....."
    "......kgkggggkggggggggggggkgggggggwwwwwkkk.."
    ".......kkggggkggggggggggggkgggggggwwwwwwwwk."
    "........kggggkkkgggggggggkkkkkggggwwwwwwwwwk"
    "........kwwwwk..kkkkkkkkk.....kkkkkwwwwwwwwk"
    ".........kkkk......................kkkkkkkk."};

static const Layer princessFront = {-9, -25, 19, 42,
    ".....AA............"
    "....ABCA..........."
    "....ABDCA.........."
    "....ABDCA.........."
    "...ADDBCCA........."
    "...ADDBECA........."
    "...ADDBCCCA........"
    "...ADDBCECCA......."
    "...ADDBCCCCA......."
    "..ADDDCBCECCA......"
    "..ADDDCBCCCCA......"
    "..ADDDCBCCECCA....."
    "..ADDDDBCCCCCA....."
    "..ADDDDBCCCECCA...."
    ".ADDDDCBCCCCCFGA..."
    ".ADDDDCCBCCCEGGA..."
    ".AHHBHHHBHHHBHHHA.."
    "AEEEEEEEEEEEEEEEEA."
    "AEEEEEEEEEEEEEEEEA."
    "AEEAEEAEEAEEAEEAEEA"
    ".AA.AA.AA.AA.AA.AA."
    "..................."
    "..................."
    "..................."
    "..................."
    "..................."
    "..................."
    "..................."
    "..................."
    "..................."
    ".....II.....II....."
    "....IJJIIIIIJJI...."
    "....IJJJKKKJJJI...."
    "....IJJKKKKKJJI...."
    "....IJJJKKKJJJI...."
    "....IJJJIIIJJJI...."
    ".....IJJI.IJJI....."
    "....IJJI...IJJI...."
    "....IJJI...IJJI...."
    "...IJJI.....IJJI..."
    "...IJJI.....IJJI..."
    "....II.......II...."};

static const Layer princessBack = {-22, -25, 23, 39,
    "..................LL..."
    ".................LMNL.."
    ".................LMNL.."
    "................LMNNL.."
    "................LMNNL.."
    "................LMNNL.."
    "...............LMNNOL.."
    "...............LMNNOL.."
    "...............LMNNOL.."
    "..............LMNNONL.."
    "..............LMNNONNL."
    "..............LMNNONNL."
    ".............LMNNONNNL."
    ".............LMNNONNNL."
    ".............LMNNONNNL."
    "............LMNNONNNNL."
    "............LMNNONNNNL."
    "...........LMNNONNNNOL."
    "...........LMNNONNNNOL."
    "..........LMNNONNNNONL."
    "..........LMNNONNNNONL."
    ".........LMNNONNNNONNL."
    ".........LMNNONNNNONNL."
    "........LMNNONNNNONNNL."
    "........LMNNONNNNONNNL."
    ".......LMNNONNNNONNNNL."
    "......LMNNONNNNONNNNOL."
    "......LMNNONNNNONNNNOL."
    ".....LMNNONNNNONNNNONNL"
    ".....LMNNONNNNONNNNONNL"
    "....LMNNONNNNONNNNONNNL"
    "...LMNNONNNNONNNNONNNNL"
    "...LMNNONNNNONNNNONNNNL"
    "..LMNNONNNNONNNNONNNNOL"
    ".LMNNONNNNONNNNONNNNONL"
    ".LMNNONNNNONNNNONNNNONL"
    "LMNMOMNMNMNMNMOMNMNMNML"
    ".LMLMLMLMLMLMLMLMLMLML."
    "..L.L.L.L.L.L.L.L.L.L.."};

static const Layer knittedFront = {-12, -15, 25, 13,
    "...........AAA..........."
    ".......AAAABBBAAAA......."
    "......ABBBCBBBCBBBA......"
    "....AABBCCBCBCBCCBBAA...."
    "...ABBBCBBCBCBCBBCBBBA..."
    "..ABBBBBCBBCCCBBCBBBBBA.."
    "..ABBBCBBCCBCBCCBBCBBBA.."
    ".ABBBBBBCBBCCCBBCBBBBBBA."
    ".ACCCCCCCCCCCCCCCCCCCCCA."
    "ABBBCBBBCBBBCBBBCBBBCBBBA"
    "ABCBBBCBBBCBBBCBBBCBBBCBA"
    "ACDCDCDCDCDCDCDCDCDCDCDCA"
    ".AAAAAAAAAAAAAAAAAAAAAAA."};

static const Layer bonnetFront = {-13, -15, 27, 32,
    ".....A...............A....."
    "....ABA.............ABA...."
    "...ABBBA...........ABBBA..."
    "..ABBBBBA.........ABBBBBA.."
    "..ABBCBBA.........ABBCBBA.."
    ".ABBBCBBBAAAAAAAAABBBCBBBA."
    ".ABBCCCBBBBBBBBBBBBBCCCBBA."
    "ABBBCCCBBBBBBBBBBBBBCCCBBBA"
    "ABBBBBBBBBBBBBBBBBBBBBBBBBA"
    ".AAABBBBBBDDBBBDDBBBBBBAAA."
    "..ABBBBBDD.DBBBD.DDBBBBBA.."
    ".ABBBBDD....DBD....DDBBBBA."
    ".ABBBD.......D.......DBBBA."
    ".ABBD.................DBBA."
    ".ABBD.................DBBA."
    ".ABD...................DBA."
    ".ABD...................DBA."
    ".ABD...................DBA."
    ".ABD...................DBA."
    "..ABD.................DBA.."
    "...AB....AA.....AA....BA..."
    "....AB..ABBAAAAABBA..BA...."
    ".....ABBABBBCCCBBBABBA....."
    "......AAABBCCCCCBBAAA......"
    "........ABBBCCCBBBA........"
    "........ABBBAAABBBA........"
    ".........ABBA.ABBA........."
    "........ABBA...ABBA........"
    "........ABBA...ABBA........"
    ".......ABBA.....ABBA......."
    ".......ABBA.....ABBA......."
    "........AA.......AA........"};

static const Layer frogFront = {-12, -16, 25, 26,
    "....AAA...........AAA...."
    "...ABBBA.........ABBBA..."
    "..ABBCBBA.......ABBCBBA.."
    ".ABCDDDCBA.....ABCDDDCBA."
    "ABBDCCDDBBA...ABBDCCDDBBA"
    "ABCDCDDDCBA...ABCDCDDDCBA"
    "ABBDDDDDBBAAAAABBDDDDDBBA"
    ".ABCDDDCBAEBBBEABCDDDCBA."
    "..ABBCBBABBBEBBBABBCBBA.."
    "...ABBBABBEBBBEBBABBBA..."
    "..ABAAABEFFFFFFFEBAAABA.."
    ".AEBBBEFF.......FFEBBBEA."
    "ABBBEFF...........FFEBBBA"
    "ABEBF...............FBEBA"
    "ABBF.................FBBA"
    "ABEF.................FEBA"
    "ABF...................FBA"
    "ABF...................FBA"
    "ABF...................FBA"
    "ABF...................FBA"
    ".ABF.................FBA."
    "..AF.................FA.."
    "...AF...............FA..."
    "....AFF...........FFA...."
    ".....AAAF.......FAAA....."
    "........A.......A........"};

static const Layer candyPinkFront = {-19, -16, 39, 17,
    ".A...................................A."
    "ABA.................................ABA"
    "ABBA...............................ABBA"
    "ABCCA..........AAAAAAAAA..........ABBBA"
    "ACCCBA.......AABBBCCCBBBAA.......ABBBCA"
    "ACCBBBA....AACBBBCCCBBBCCCAA....ABBBCCA"
    "ACBBBCA...ACCBBBCCCBBBCCCBBBA...ABBCCCA"
    "ABBBCCCA.ACCBBBCCCBBBCCCBBBCCA.ABBCCCBA"
    "ABBCCCBBAACBBBCCCBBBCCCBBBCCCAABBCCCBBA"
    "ABCCCBABCABBBCCCBBBCCCBBBCCCBABBACCBBBA"
    "ACCCBBBCCABBCCCBBBCACBBBCCCBBABCCCBBBCA"
    "ACCBBBAACABCCCAAAAA.AAAAACBBBACAABBBCCA"
    "ACBBBCCCBACCCA...........ABBCACCBBBCCCA"
    "ABBBCCCBBACC...............CCACBBBCCCBA"
    "ABBCCCBAAAA.................AAAABCCCBBA"
    "ABCAAAA.........................AAAABBA"
    ".AA.................................AA."};

static const Layer candyBlueFront = {-19, -16, 39, 17,
    ".A...................................A."
    "ABA.................................ABA"
    "ABBA...............................ABBA"
    "ABCCA..........AAAAAAAAA..........ABBBA"
    "ACCCBA.......AABBBCCCBBBAA.......ABBBCA"
    "ACCBBBA....AACBBBCCCBBBCCCAA....ABBBCCA"
    "ACBBBCA...ACCBBBCCCBBBCCCBBBA...ABBCCCA"
    "ABBBCCCA.ACCBBBCCCBBBCCCBBBCCA.ABBCCCBA"
    "ABBCCCBBAACBBBCCCBBBCCCBBBCCCAABBCCCBBA"
    "ABCCCBABCABBBCCCBBBCCCBBBCCCBABBACCBBBA"
    "ACCCBBBCCABBCCCBBBCACBBBCCCBBABCCCBBBCA"
    "ACCBBBAACABCCCAAAAA.AAAAACBBBACAABBBCCA"
    "ACBBBCCCBACCCA...........ABBCACCBBBCCCA"
    "ABBBCCCBBACC...............CCACBBBCCCBA"
    "ABBCCCBAAAA.................AAAABCCCBBA"
    "ABCAAAA.........................AAAABBA"
    ".AA.................................AA."};

static const Layer candyYellowFront = {-19, -16, 39, 17,
    ".A...................................A."
    "ABA.................................ABA"
    "ABCA...............................ACBA"
    "ABCBA..........AAAAAAAAA..........ABCBA"
    "ABCBCA.......AABBBBBBBBBAA.......ACBCBA"
    "ABCBCBA....AABBBBBBBBBBBBBAA....ABCBCBA"
    "ABCBCBA...ABBBBBBBBBBBBBBBBBA...ABCBCBA"
    "ABCBCBBA.ABBBBBBBBBBBBBBBBBBBA.ABBCBCBA"
    "ABCBCBBBAABBBBBBBBBBBBBBBBBBBAABBBCBCBA"
    "ABCBCBABBABBBBBBBBBBBBBBBBBBBABBABCBCBA"
    "ABCBCBBBBABBBBBBBBBABBBBBBBBBABBBBCBCBA"
    "ABCBCBAABABBBBAAAAA.AAAAABBBBABAABCBCBA"
    "ABCBCBBBBABBBA...........ABBBABBBBCBCBA"
    "ABCBCBBBBABB...............BBABBBBCBCBA"
    "ABCBCBBAAAA.................AAAABBCBCBA"
    "ABCAAAA.........................AAAACBA"
    ".AA.................................AA."};

static const Layer candyMintFront = {-19, -16, 39, 17,
    ".A...................................A."
    "ABA.................................ABA"
    "ABCA...............................ACBA"
    "ABCBA..........AAAAAAAAA..........ABCBA"
    "ABCBCA.......AABBBBBBBBBAA.......ACBCBA"
    "ABCBCBA....AABBBBBBBBBBBBBAA....ABCBCBA"
    "ABCBCBA...ABBBBBBBBBBBBBBBBBA...ABCBCBA"
    "ABCBCBBA.ABBBBBBBBBBBBBBBBBBBA.ABBCBCBA"
    "ABCBCBBBAABBBBBBBBBBBBBBBBBBBAABBBCBCBA"
    "ABCBCBABBABBBBBBBBBBBBBBBBBBBABBABCBCBA"
    "ABCBCBBBBABBBBBBBBBABBBBBBBBBABBBBCBCBA"
    "ABCBCBAABABBBBAAAAA.AAAAABBBBABAABCBCBA"
    "ABCBCBBBBABBBA...........ABBBABBBBCBCBA"
    "ABCBCBBBBABB...............BBABBBBCBCBA"
    "ABCBCBBAAAA.................AAAABBCBCBA"
    "ABCAAAA.........................AAAACBA"
    ".AA.................................AA."};

static const Layer candyLemonFront = {-19, -16, 39, 17,
    ".A...................................A."
    "ABA.................................ACA"
    "ABCA...............................ADCA"
    "ACCCA..........AAAAAAAAA..........ACCCA"
    "ACCCCA.......AABBCCCDDCCAA.......ACCCCA"
    "ADCCCBA....AACCBBCCCDDCCCBAA....ACCBBCA"
    "ADCCCBA...ACCCCCCCCCCCCCCCCCA...ACCBBCA"
    "ACCCCCCA.ACCCCCCCCCCCCCCCCCCCA.ACCCCCCA"
    "ACCCCCCCAABBCCCDDCCCBBCCCDDCCAACCCCCCCA"
    "ABCCCDACCABBCCCDDCCCBBCCCDDCCABBACCDDCA"
    "ABCCCDDCCACCCCCCCCCACCCCCCCCCABBCCCDDCA"
    "ACCCCCAACACCCCAAAAA.AAAAACCCCACAACCCCCA"
    "ACCCCCCCCADDCA...........ABCCACCCCCCCCA"
    "ADCCCBBCCADD...............CCADDCCCBBCA"
    "ADCCCBBAAAA.................AAAACCCBBCA"
    "ACCAAAA.........................AAAACCA"
    ".AA.................................AA."};

static const Layer candyDotsFront = {-19, -16, 39, 17,
    ".A...................................A."
    "ABA.................................ACA"
    "ABCA...............................ADCA"
    "ACCCA..........AAAAAAAAA..........ACCCA"
    "ACCCCA.......AABBCCCDDCCAA.......ACCCCA"
    "ADCCCBA....AACCBBCCCDDCCCBAA....ACCBBCA"
    "ADCCCBA...ACCCCCCCCCCCCCCCCCA...ACCBBCA"
    "ACCCCCCA.ACCCCCCCCCCCCCCCCCCCA.ACCCCCCA"
    "ACCCCCCCAABBCCCDDCCCBBCCCDDCCAACCCCCCCA"
    "ABCCCDACCABBCCCDDCCCBBCCCDDCCABBACCDDCA"
    "ABCCCDDCCACCCCCCCCCACCCCCCCCCABBCCCDDCA"
    "ACCCCCAACACCCCAAAAA.AAAAACCCCACAACCCCCA"
    "ACCCCCCCCADDCA...........ABCCACCCCCCCCA"
    "ADCCCBBCCADD...............CCADDCCCBBCA"
    "ADCCCBBAAAA.................AAAACCCBBCA"
    "ACCAAAA.........................AAAACCA"
    ".AA.................................AA."};

static const Frame walkFrames[] = {
    {&walkBody0, &scarf11, 26, 22, 32, 14, Eyes::open},
    {&walkBody1, &scarf11, 26, 21, 32, 13, Eyes::open},
    {&walkBody2, &scarf11, 26, 22, 32, 14, Eyes::open},
    {&walkBody1, &scarf11, 26, 21, 32, 13, Eyes::open},
};
static const Animation walkAnimation = {walkFrames, 4};

static const Frame sitFrames[] = {
    {&sitBody0, &scarf12, 18, 21, 24, 13, Eyes::open},
    {&sitBody1, &scarf12, 18, 21, 24, 13, Eyes::open},
};
static const Animation sitAnimation = {sitFrames, 2};

static const Frame blinkFrames[] = {
    {&sitBody0, &scarf12, 18, 21, 24, 13, Eyes::closed},
};
static const Animation blinkAnimation = {blinkFrames, 1};

static const Frame happyFrames[] = {
    {&sitBody0, &scarf12, 18, 21, 24, 13, Eyes::happy},
    {&sitBody1, &scarf12, 18, 21, 24, 13, Eyes::happy},
};
static const Animation happyAnimation = {happyFrames, 2};

static const Frame sleepFrames[] = {
    {&sleepBody0, nullptr, 0, 0, 31, 22, Eyes::closed},
    {&sleepBody1, nullptr, 0, 0, 31, 22, Eyes::closed},
};
static const Animation sleepAnimation = {sleepFrames, 2};

static const Frame heldFrames[] = {
    {&heldBody0, &scarf11, 18, 20, 23, 12, Eyes::open},
};
static const Animation heldAnimation = {heldFrames, 1};

static const Frame noticeFrames[] = {
    {&sitBody0, &scarf12, 18, 21, 24, 13, Eyes::wide},
};
static const Animation noticeAnimation = {noticeFrames, 1};

static const Frame stalkFrames[] = {
    {&stalkBody0, &scarf11, 26, 26, 31, 20, Eyes::wide},
    {&stalkBody1, &scarf11, 26, 26, 31, 20, Eyes::wide},
};
static const Animation stalkAnimation = {stalkFrames, 2};

static const Frame pounceFrames[] = {
    {&pounceBody0, &scarf11, 21, 20, 27, 13, Eyes::wide},
    {&pounceBody1, &scarf11, 21, 20, 27, 13, Eyes::wide},
};
static const Animation pounceAnimation = {pounceFrames, 2};

static const Frame pinFrames[] = {
    {&pinBody0, &scarf11, 25, 25, 30, 19, Eyes::wide},
    {&pinBody1, &scarf11, 25, 25, 30, 20, Eyes::wide},
};
static const Animation pinAnimation = {pinFrames, 2};

static const Color creamColors[] = {{'k', 0x7E5C58}, {'g', 0xFFF2DE}, {'q', 0xFAD4A8}, {'d', 0xFAD4A8}, {'w', 0xFFFFFF}, {'p', 0xFFACB6}, {'b', 0x46323A}, {'i', 0x46323A}, {'u', 0x46323A}, {'h', 0xFFFFFF}, {'s', 0x96CEEE}, {'t', 0x6CAAD6}};
static const Color orangeColors[] = {{'s', 0x96CEEE}, {'t', 0x6CAAD6}, {'h', 0xFFFFFF}, {'k', 0x8A4828}, {'g', 0xF6A65C}, {'q', 0xF6A65C}, {'d', 0xE2863E}, {'w', 0xFCBE7E}, {'p', 0xFA847C}, {'b', 0x462A26}, {'i', 0x462A26}, {'u', 0x462A26}};
static const Color whiteColors[] = {{'s', 0x96CEEE}, {'t', 0x6CAAD6}, {'h', 0xFFFFFF}, {'k', 0x8C808C}, {'g', 0xFFFFFF}, {'q', 0xFFFFFF}, {'d', 0xE8E4EC}, {'w', 0xFFFFFF}, {'p', 0xFFB2BE}, {'b', 0x423846}, {'i', 0x423846}, {'u', 0x423846}};
static const Color grayColors[] = {{'s', 0x96CEEE}, {'t', 0x6CAAD6}, {'h', 0xFFFFFF}, {'k', 0x545668}, {'g', 0xB8BECC}, {'q', 0xB8BECC}, {'d', 0x9CA2B4}, {'w', 0xCED3DE}, {'p', 0xFAA4B2}, {'b', 0x343240}, {'i', 0x343240}, {'u', 0x343240}};
static const Color blackColors[] = {{'s', 0x96CEEE}, {'t', 0x6CAAD6}, {'h', 0xFFFFFF}, {'k', 0x1A1720}, {'g', 0x464252}, {'q', 0x464252}, {'d', 0x363242}, {'w', 0x585466}, {'p', 0xE28698}, {'b', 0xD6CEDC}, {'i', 0xF8D460}, {'u', 0x1A1720}};
static const Coat coats[] = {
    {L"Cream", {creamColors, 12}},
    {L"Orange", {orangeColors, 12}},
    {L"White", {whiteColors, 12}},
    {L"Gray", {grayColors, 12}},
    {L"Black", {blackColors, 12}},
};
constexpr int coatCount = 5;

static const Color princessColors[] = {{'A', 0x8E5560}, {'B', 0xFFF0CF}, {'C', 0xDE8E98}, {'D', 0xC87482}, {'E', 0xFFFFFF}, {'F', 0xE3CBFA}, {'G', 0xA777D6}, {'H', 0xF7B6C2}, {'I', 0x74539A}, {'J', 0xC9A2E6}, {'K', 0xA97DCF}, {'L', 0xBFA3AE}, {'M', 0xF2DDB8}, {'N', 0xFBF3EE}, {'O', 0xEBDDE2}};
static const Color knittedColors[] = {{'A', 0x66102A}, {'B', 0xA81E3E}, {'C', 0xFFF3E2}, {'D', 0xE9CFC0}};
static const Color bonnetColors[] = {{'A', 0x7A0E18}, {'B', 0xE0242E}, {'C', 0xB5141F}, {'D', 0xFFF4E4}};
static const Color frogColors[] = {{'A', 0x23652F}, {'B', 0x4FB85A}, {'C', 0xFFFFFF}, {'D', 0x2B2730}, {'E', 0x3E9F4B}, {'F', 0x7ED486}};
static const Color candyPinkColors[] = {{'A', 0xB04E62}, {'B', 0xFFFFFF}, {'C', 0xF58A9B}};
static const Color candyBlueColors[] = {{'A', 0x3A86A0}, {'B', 0xFFFFFF}, {'C', 0x6FCBE6}};
static const Color candyYellowColors[] = {{'A', 0xB07A14}, {'B', 0xFBC23C}, {'C', 0x8ADBE6}};
static const Color candyMintColors[] = {{'A', 0x4F9468}, {'B', 0xA4DDB4}, {'C', 0xFFFFFF}};
static const Color candyLemonColors[] = {{'A', 0xB98A3A}, {'B', 0xF59A3C}, {'C', 0xFFFFFF}, {'D', 0xFBC93A}};
static const Color candyDotsColors[] = {{'A', 0xA8566A}, {'B', 0x74CFD2}, {'C', 0xFFFFFF}, {'D', 0xEE6F86}};
static const Hat hats[] = {
    {L"None", nullptr, nullptr, {nullptr, 0}, true},
    {L"Princess", &princessFront, &princessBack, {princessColors, 15}, false},
    {L"Knitted", &knittedFront, nullptr, {knittedColors, 4}, true},
    {L"Bonnet", &bonnetFront, nullptr, {bonnetColors, 4}, false},
    {L"Frog", &frogFront, nullptr, {frogColors, 6}, true},
    {L"Candy: Pink", &candyPinkFront, nullptr, {candyPinkColors, 3}, true},
    {L"Candy: Blue", &candyBlueFront, nullptr, {candyBlueColors, 3}, true},
    {L"Candy: Yellow", &candyYellowFront, nullptr, {candyYellowColors, 3}, true},
    {L"Candy: Mint", &candyMintFront, nullptr, {candyMintColors, 3}, true},
    {L"Candy: Lemon", &candyLemonFront, nullptr, {candyLemonColors, 4}, true},
    {L"Candy: Dots", &candyDotsFront, nullptr, {candyDotsColors, 4}, true},
};
constexpr int hatCount = 11;

static const Layer heartLayer = {-3, -6, 7, 6,
    ".HH.HH."
    "HWHHHHH"
    "HHHHHHH"
    ".HHHHH."
    "..HHH.."
    "...H..."};
static const Layer sleepLayer = {-2, -6, 5, 5,
    "ZZZZZ"
    "...Z."
    "..Z.."
    ".Z..."
    "ZZZZZ"};
static const Color symbolColors[] = {{'H', 0xFF5C84}, {'W', 0xFFD3DE}, {'Z', 0x8FB4E8}};

enum class State { sit, happy, sleep, walk, run, held, fall, stalk, pounce, pin };
enum class Symbol { none, heart, z };

enum Command {
    cmdReturn = 1, cmdCall, cmdSleep, cmdPlay, cmdQuit,
    cmdSize = 100, cmdCoat = 200, cmdHat = 300
};

constexpr UINT trayMessage = WM_APP + 1;
constexpr UINT_PTR timerId = 1;

static double seconds() {
    static LARGE_INTEGER frequency = [] { LARGE_INTEGER f; QueryPerformanceFrequency(&f); return f; }();
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    return double(now.QuadPart) / double(frequency.QuadPart);
}

static double randomBetween(double low, double high) {
    return low + (high - low) * rand() / RAND_MAX;
}

static DWORD loadSetting(const wchar_t* name, DWORD fallback) {
    DWORD value = fallback, size = sizeof(value);
    RegGetValueW(HKEY_CURRENT_USER, L"Software\\DesktopCat", name, RRF_RT_REG_DWORD, nullptr, &value, &size);
    return value;
}

static void saveSetting(const wchar_t* name, DWORD value) {
    RegSetKeyValueW(HKEY_CURRENT_USER, L"Software\\DesktopCat", name, REG_DWORD, &value, sizeof(value));
}

struct Canvas {
    std::vector<uint32_t> pixels = std::vector<uint32_t>(config::canvasW * config::canvasH, 0);

    void draw(const Layer& layer, const Palette& palette, int x, int y, double alpha = 1) {
        for (int j = 0; j < layer.h; j++) {
            for (int i = 0; i < layer.w; i++) {
                int px = x + layer.x + i + config::padX;
                int py = y + layer.y + j + config::padTop;
                if (px < 0 || py < 0 || px >= config::canvasW || py >= config::canvasH) continue;
                char symbol = layer.pixels[j * layer.w + i];
                if (symbol == '.') continue;
                for (int c = 0; c < palette.count; c++) {
                    if (palette.colors[c].symbol != symbol) continue;
                    blend(pixels[py * config::canvasW + px], palette.colors[c].rgb, alpha);
                    break;
                }
            }
        }
    }

    static void blend(uint32_t& target, uint32_t rgb, double alpha) {
        uint32_t result = 0;
        uint32_t source = 0xFF000000 | rgb;
        for (int shift = 0; shift < 32; shift += 8) {
            double s = (source >> shift) & 0xFF;
            double t = (target >> shift) & 0xFF;
            result |= uint32_t(s * alpha + t * (1 - alpha) + 0.5) << shift;
        }
        target = result;
    }
};

struct ShakeAxis {
    bool started = false;
    double extreme = 0;
    double direction = 0;

    bool turned(double value, double threshold) {
        if (!started) {
            started = true;
            extreme = value;
            return false;
        }
        if (direction == 0) {
            if (std::abs(value - extreme) >= threshold) {
                direction = value > extreme ? 1 : -1;
                extreme = value;
            }
            return false;
        }
        if ((value - extreme) * direction > 0) {
            extreme = value;
            return false;
        }
        if ((extreme - value) * direction >= threshold) {
            direction = -direction;
            extreme = value;
            return true;
        }
        return false;
    }
};

struct ShakeDetector {
    ShakeAxis horizontal, vertical;
    std::vector<double> turns;

    bool add(POINT point, double time, double threshold) {
        bool turnedX = horizontal.turned(point.x, threshold);
        bool turnedY = vertical.turned(point.y, threshold);
        if (turnedX || turnedY) turns.push_back(time);
        turns.erase(std::remove_if(turns.begin(), turns.end(),
                                   [time](double t) { return time - t > config::shakeWindow; }),
                    turns.end());
        return turns.size() >= config::shakeTurns;
    }
};

class Cat {
public:
    void start(HWND handle) {
        window = handle;
        coat = std::min<DWORD>(loadSetting(L"Coat", 0), coatCount - 1);
        hat = std::min<DWORD>(loadSetting(L"Hat", 0), hatCount - 1);
        size = loadSetting(L"Size", 3);
        if (size != 2 && size != 3 && size != 5) size = 3;

        playEnabled = loadSetting(L"Play", 1) != 0;

        POINT origin = {0, 0};
        dpi = GetDpiForMonitorOrSystem(MonitorFromPoint(origin, MONITOR_DEFAULTTOPRIMARY));
        updateScale();
        RECT area;
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &area, 0);
        x = (area.left + area.right) / 2.0 - width() / 2;
        bottom = area.bottom - 250.0 * dpi / 96;
        change(State::fall);
        present();
    }

    void tick() {
        double now = seconds();
        double dt = std::min(now - lastTick, 0.2);
        lastTick = now;
        stateTime += dt;
        RECT area = currentArea();

        switch (state) {
        case State::walk:
        case State::run: {
            double speed = (state == State::run ? config::runSpeed : config::walkSpeed) * dpi / 96;
            double distance = targetX - x;
            double step = speed * dt;
            facingRight = distance >= 0;
            bottom = area.bottom;
            if (std::abs(distance) <= step) {
                x = targetX;
                change(State::sit, randomBetween(3, 8));
            } else {
                x += distance > 0 ? step : -step;
            }
            break;
        }
        case State::fall:
            fallSpeed += config::gravity * dpi / 96 * dt;
            bottom += fallSpeed * dt;
            if (bottom >= area.bottom) {
                bottom = area.bottom;
                x = clampX(x, area);
                change(State::sit, 2);
                if (runAfterLanding) {
                    runAfterLanding = false;
                    runToMouse();
                }
            }
            break;
        case State::sit:
            settle(area);
            lookAtMouse();
            break;
        case State::sleep:
            settle(area);
            symbol = Symbol::z;
            symbolProgress = std::fmod(stateTime, 2.5) / 2.5;
            break;
        case State::happy:
            settle(area);
            symbolProgress = std::min(stateTime / stateLimit, 1.0);
            break;
        case State::stalk:
            settle(area);
            lookAtMouse();
            break;
        case State::pounce: {
            settle(area);
            double t = std::min(stateTime / config::pounceTime, 1.0);
            x = pounceFrom + (pounceTo - pounceFrom) * t;
            hop = 40 * scale * t * (1 - t);
            if (t >= 1) {
                if (returning) finishPlay(); else change(State::pin, 1);
            }
            break;
        }
        case State::pin:
            settle(area);
            checkCatch();
            break;
        case State::held:
            break;
        }

        trackPlay(now);
        if (stateLimit > 0 && stateTime > stateLimit) chooseNextAction(area);
        present();
    }

    void mouseDown() {
        POINT mouse;
        GetCursorPos(&mouse);
        grabStart = mouse;
        grabX = mouse.x - x;
        grabBottom = mouse.y - bottom;
        pressed = true;
        dragged = false;
        SetCapture(window);
    }

    void mouseMove() {
        if (!pressed) return;
        POINT mouse;
        GetCursorPos(&mouse);
        if (!dragged && std::hypot(mouse.x - grabStart.x, mouse.y - grabStart.y) < 4) return;
        if (!dragged) {
            dragged = true;
            runAfterLanding = false;
            returning = false;
            change(State::held);
        }
        x = mouse.x - grabX;
        bottom = mouse.y - grabBottom;
        present();
    }

    void mouseUp() {
        if (!pressed) return;
        pressed = false;
        ReleaseCapture();
        if (dragged) drop(); else pet();
    }

    void cancelDrag() {
        if (!pressed) return;
        pressed = false;
        if (dragged) drop();
    }

    void showMenu() {
        HMENU menu = CreatePopupMenu();
        HMENU coats = CreatePopupMenu();
        HMENU hats = CreatePopupMenu();
        HMENU sizes = CreatePopupMenu();
        for (int i = 0; i < coatCount; i++)
            AppendMenuW(coats, MF_STRING | (i == coat ? MF_CHECKED : 0), cmdCoat + i, ::coats[i].name);
        for (int i = 0; i < hatCount; i++)
            AppendMenuW(hats, MF_STRING | (i == hat ? MF_CHECKED : 0), cmdHat + i, ::hats[i].name);
        AppendMenuW(sizes, MF_STRING | (size == 2 ? MF_CHECKED : 0), cmdSize + 2, L"Small");
        AppendMenuW(sizes, MF_STRING | (size == 3 ? MF_CHECKED : 0), cmdSize + 3, L"Medium");
        AppendMenuW(sizes, MF_STRING | (size == 5 ? MF_CHECKED : 0), cmdSize + 5, L"Large");

        AppendMenuW(menu, MF_STRING, cmdReturn, L"Return to taskbar");
        AppendMenuW(menu, MF_STRING, cmdCall, L"Call to cursor");
        AppendMenuW(menu, MF_STRING, cmdSleep, L"Sleep / wake up");
        AppendMenuW(menu, MF_STRING | (playEnabled ? MF_CHECKED : 0), cmdPlay, L"Play with cursor");
        AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(menu, MF_POPUP, UINT_PTR(coats), L"Cat");
        AppendMenuW(menu, MF_POPUP, UINT_PTR(hats), L"Hat");
        AppendMenuW(menu, MF_POPUP, UINT_PTR(sizes), L"Size");
        AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(menu, MF_STRING, cmdQuit, L"Quit");

        POINT mouse;
        GetCursorPos(&mouse);
        SetForegroundWindow(window);
        int command = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTBUTTON,
                                     mouse.x, mouse.y, 0, window, nullptr);
        PostMessageW(window, WM_NULL, 0, 0);
        DestroyMenu(menu);
        if (command) PostMessageW(window, WM_COMMAND, command, 0);
    }

    void handleCommand(int command) {
        if (command == cmdQuit) {
            DestroyWindow(window);
        } else if (command == cmdReturn) {
            returnToTaskbar();
        } else if (command == cmdCall) {
            runToMouse();
        } else if (command == cmdSleep) {
            if (state == State::fall) return;
            if (state == State::sleep) change(State::sit, 4); else change(State::sleep, 600);
        } else if (command == cmdPlay) {
            playEnabled = !playEnabled;
            saveSetting(L"Play", playEnabled);
            shake = ShakeDetector();
        } else if (command >= cmdHat && command < cmdHat + hatCount) {
            hat = command - cmdHat;
            saveSetting(L"Hat", hat);
            appearanceChanged();
        } else if (command >= cmdCoat && command < cmdCoat + coatCount) {
            coat = command - cmdCoat;
            saveSetting(L"Coat", coat);
            appearanceChanged();
        } else if (command > cmdSize && command < cmdCoat) {
            size = command - cmdSize;
            saveSetting(L"Size", size);
            appearanceChanged();
        }
    }

private:
    HWND window = nullptr;
    int coat = 0, hat = 0, size = 3, dpi = 96, scale = 3;
    State state = State::sit;
    double stateTime = 0, stateLimit = 0, lastTick = seconds();
    double x = 0, bottom = 0, targetX = 0, fallSpeed = 0;
    bool facingRight = true, perched = false, runAfterLanding = false;
    bool pressed = false, dragged = false;
    POINT grabStart = {};
    double grabX = 0, grabBottom = 0;
    Symbol symbol = Symbol::none;
    double symbolProgress = 0;
    UINT timerInterval = 0;

    bool playEnabled = true, caught = false, returning = false;
    ShakeDetector shake;
    double lastShake = -10, homeX = 0, pounceFrom = 0, pounceTo = 0, hop = 0;
    int pounces = 0;

    double width() const { return config::spriteW * scale; }
    double height() const { return config::spriteH * scale; }

    static int GetDpiForMonitorOrSystem(HMONITOR monitor) {
        using Function = HRESULT(WINAPI*)(HMONITOR, int, UINT*, UINT*);
        static Function function = [] {
            HMODULE library = LoadLibraryW(L"shcore.dll");
            return library ? reinterpret_cast<Function>(
                reinterpret_cast<void*>(GetProcAddress(library, "GetDpiForMonitor"))) : nullptr;
        }();
        UINT dpiX = 96, dpiY = 96;
        if (function && SUCCEEDED(function(monitor, 0, &dpiX, &dpiY)) && dpiX) return int(dpiX);
        return 96;
    }

    void updateScale() { scale = std::max(1, int(std::lround(size * dpi / 96.0))); }

    RECT currentArea() {
        POINT center = {LONG(x + width() / 2), LONG(bottom - 10)};
        HMONITOR monitor = MonitorFromPoint(center, MONITOR_DEFAULTTONEAREST);
        int newDpi = GetDpiForMonitorOrSystem(monitor);
        if (newDpi != dpi) {
            dpi = newDpi;
            updateScale();
        }
        MONITORINFO info = {};
        info.cbSize = sizeof(info);
        GetMonitorInfoW(monitor, &info);
        return info.rcWork;
    }

    const Frame& currentFrame() const {
        switch (state) {
        case State::walk: return pick(walkAnimation, 7);
        case State::run: return pick(walkAnimation, 16);
        case State::sleep: return pick(sleepAnimation, 0.8);
        case State::happy: return pick(happyAnimation, 4);
        case State::held:
        case State::fall: return pick(heldAnimation, 1);
        case State::stalk:
            if (pounces == 0 && stateTime < 0.3) return pick(noticeAnimation, 1);
            return pick(stalkAnimation, 8);
        case State::pounce: return pick(pounceAnimation, 6);
        case State::pin: return pick(pinAnimation, 4);
        default: break;
        }
        if (std::fmod(stateTime, 3.5) > 3.3) return pick(blinkAnimation, 1);
        return pick(sitAnimation, 1.2);
    }

    const Frame& pick(const Animation& animation, double fps) const {
        return animation.frames[int(stateTime * fps) % animation.count];
    }

    void change(State newState, double limit = 0) {
        state = newState;
        stateTime = 0;
        stateLimit = limit;
        hop = 0;
        if (newState == State::fall) fallSpeed = 0;
        if (newState != State::happy) symbol = Symbol::none;

        UINT interval = 100;
        if (newState == State::walk || newState == State::run || newState == State::fall ||
            newState == State::pounce) interval = 15;
        if (newState == State::happy || newState == State::stalk || newState == State::pin) interval = 33;
        lastTick = seconds();
        startTimer(interval);
    }

    void startTimer(UINT interval) {
        timerInterval = interval;
        SetTimer(window, timerId, interval, nullptr);
    }

    void settle(const RECT& area) {
        x = clampX(x, area);
        if (perched) {
            bottom = std::min(std::max(bottom, area.top + height()), double(area.bottom));
        } else {
            bottom = area.bottom;
        }
    }

    double clampX(double value, const RECT& area) const {
        double inset = hats[hat].front ? 8 * scale : 0;
        double low = area.left + inset;
        return std::min(std::max(value, low), std::max(low, area.right - width() - inset));
    }

    void lookAtMouse() {
        POINT mouse;
        if (!GetCursorPos(&mouse)) return;
        double dx = mouse.x - (x + width() / 2);
        if (std::abs(dx) > width() / 2) facingRight = dx > 0;
    }

    bool cursorInReach() const {
        POINT mouse;
        if (!GetCursorPos(&mouse)) return false;
        return std::abs(bottom - mouse.y) <= height() * 0.9 &&
               std::abs(mouse.x - (x + width() / 2)) <= width() * 3;
    }

    void trackPlay(double now) {
        bool buttons = (GetAsyncKeyState(VK_LBUTTON) | GetAsyncKeyState(VK_RBUTTON)) & 0x8000;
        bool reachable = playEnabled && !buttons && cursorInReach();
        if (state == State::sit || state == State::sleep) {
            UINT interval = reachable ? 33 : 100;
            if (interval != timerInterval) startTimer(interval);
        }
        if (!reachable) {
            shake = ShakeDetector();
            return;
        }
        POINT mouse;
        GetCursorPos(&mouse);
        if (!shake.add(mouse, now, config::shakeDistance * dpi / 96)) return;
        lastShake = now;
        bool inFront = std::abs(mouse.x - (x + width() / 2)) > width() * 0.35;
        bool free = state == State::sit || state == State::sleep || state == State::walk ||
                    state == State::run || state == State::happy;
        if (!inFront || !free) return;
        homeX = x;
        pounces = 0;
        caught = false;
        change(State::stalk, 0.9);
    }

    void pounce() {
        POINT mouse;
        GetCursorPos(&mouse);
        facingRight = mouse.x >= x + width() / 2;
        double direction = facingRight ? 1 : -1;
        double distance = (mouse.x - width() / 2 - direction * 15 * scale - x) * direction;
        distance = std::min(std::max(distance, 0.0), width() * 2.2);
        jump(clampX(x + direction * distance, currentArea()));
        pounces++;
    }

    void jump(double target) {
        pounceFrom = x;
        pounceTo = target;
        change(State::pounce);
    }

    void checkCatch() {
        POINT mouse;
        if (!GetCursorPos(&mouse)) return;
        double pawX = x + width() / 2 + (facingRight ? 15 : -15) * scale;
        double pawY = bottom - 6 * scale;
        if (std::hypot(mouse.x - pawX, mouse.y - pawY) < 14 * scale) caught = true;
    }

    void finishPlay() {
        if (returning) {
            returning = false;
        } else if (perched && std::abs(x - homeX) > 2 * scale) {
            returning = true;
            facingRight = homeX > x;
            jump(homeX);
            return;
        }
        if (caught) celebrate(); else change(State::sit, 3);
    }

    void chooseNextAction(const RECT& area) {
        if (state == State::stalk || state == State::pin) {
            if (playEnabled && cursorInReach() && seconds() - lastShake < 1.3) {
                if (state == State::stalk) pounce(); else change(State::stalk, 0.45);
            } else {
                finishPlay();
            }
            return;
        }
        int roll = rand() % 100;
        if (perched) {
            if (roll < 25) change(State::sleep, randomBetween(15, 40));
            else change(State::sit, randomBetween(5, 12));
        } else if (roll < 50) {
            go(randomBetween(area.left, area.right), State::walk);
        } else if (roll < 65) {
            runToMouse();
        } else if (roll < 80) {
            change(State::sleep, randomBetween(15, 40));
        } else {
            change(State::sit, randomBetween(3, 8));
        }
    }

    void go(double target, State newState) {
        targetX = clampX(target, currentArea());
        change(newState);
    }

    void pet() {
        if (state == State::fall) return;
        returning = false;
        celebrate();
    }

    void celebrate() {
        change(State::happy, 1.6);
        symbol = Symbol::heart;
        symbolProgress = 0;
    }

    void drop() {
        RECT area = currentArea();
        if (bottom >= area.bottom - config::taskbarSnapDistance * dpi / 96) {
            perched = false;
            change(State::fall);
        } else {
            perched = true;
            change(State::sit, 6);
        }
    }

    void returnToTaskbar() {
        if (!perched) return;
        perched = false;
        change(State::fall);
    }

    void runToMouse() {
        if (state == State::fall || perched) {
            runAfterLanding = true;
            returnToTaskbar();
            return;
        }
        POINT mouse;
        GetCursorPos(&mouse);
        go(mouse.x - width() / 2, State::run);
    }

    void appearanceChanged() {
        double center = x + width() / 2;
        updateScale();
        RECT area = currentArea();
        x = clampX(center - width() / 2, area);
        targetX = clampX(targetX, area);
        present();
    }

    void present() {
        const Frame& frame = currentFrame();
        const Hat& currentHat = hats[hat];
        const Palette& fur = coats[coat].palette;
        Canvas canvas;

        if (currentHat.back) canvas.draw(*currentHat.back, currentHat.palette, frame.headX, frame.headY);
        canvas.draw(*frame.body, fur, 0, 0);
        if (currentHat.showsScarf && frame.scarf) canvas.draw(*frame.scarf, fur, frame.scarfX, frame.scarfY);
        bool ears = !currentHat.front;
        const Layer* head = ears ? &headOpenEars : &headOpen;
        if (frame.eyes == Eyes::closed) head = ears ? &headClosedEars : &headClosed;
        if (frame.eyes == Eyes::happy) head = ears ? &headHappyEars : &headHappy;
        if (frame.eyes == Eyes::wide) head = ears ? &headWideEars : &headWide;
        canvas.draw(*head, fur, frame.headX, frame.headY);
        if (currentHat.front) canvas.draw(*currentHat.front, currentHat.palette, frame.headX, frame.headY);

        if (!facingRight) {
            for (int row = 0; row < config::canvasH; row++) {
                auto begin = canvas.pixels.begin() + row * config::canvasW;
                std::reverse(begin, begin + config::canvasW);
            }
        }
        if (symbol != Symbol::none) {
            int top = frame.headY + (currentHat.front ? currentHat.front->y : headOpenEars.y);
            int centerX = facingRight ? frame.headX : config::spriteW - 1 - frame.headX;
            Palette palette = {symbolColors, 3};
            canvas.draw(symbol == Symbol::heart ? heartLayer : sleepLayer, palette, centerX,
                        top - 1 - int(symbolProgress * 8), 1 - symbolProgress);
        }
        push(canvas);
    }

    void push(const Canvas& canvas) {
        int w = config::canvasW * scale, h = config::canvasH * scale;
        BITMAPINFO info = {};
        info.bmiHeader.biSize = sizeof(info.bmiHeader);
        info.bmiHeader.biWidth = w;
        info.bmiHeader.biHeight = -h;
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = 32;
        info.bmiHeader.biCompression = BI_RGB;

        HDC screen = GetDC(nullptr);
        HDC memory = CreateCompatibleDC(screen);
        void* bits = nullptr;
        HBITMAP bitmap = CreateDIBSection(screen, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
        if (bitmap) {
            auto* out = static_cast<uint32_t*>(bits);
            for (int row = 0; row < h; row++)
                for (int column = 0; column < w; column++)
                    out[row * w + column] =
                        canvas.pixels[(row / scale) * config::canvasW + column / scale];
            HGDIOBJ previous = SelectObject(memory, bitmap);
            POINT destination = {LONG(std::lround(x)) - config::padX * scale, LONG(std::lround(bottom - hop)) - h};
            POINT source = {0, 0};
            SIZE extent = {w, h};
            BLENDFUNCTION blend = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
            UpdateLayeredWindow(window, screen, &destination, &extent, memory, &source, 0, &blend, ULW_ALPHA);
            SelectObject(memory, previous);
            DeleteObject(bitmap);
        }
        DeleteDC(memory);
        ReleaseDC(nullptr, screen);
    }
};

static Cat cat;
static UINT taskbarCreated;

static void trayIcon(HWND window, DWORD action) {
    NOTIFYICONDATAW data = {};
    data.cbSize = sizeof(data);
    data.hWnd = window;
    data.uID = 1;
    data.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    data.uCallbackMessage = trayMessage;
    data.hIcon = static_cast<HICON>(LoadImageW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(1), IMAGE_ICON,
                                               GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON),
                                               LR_SHARED));
    lstrcpyW(data.szTip, L"DesktopCat");
    Shell_NotifyIconW(action, &data);
}

static LRESULT CALLBACK windowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == taskbarCreated && taskbarCreated) {
        trayIcon(window, NIM_ADD);
        return 0;
    }
    switch (message) {
    case WM_TIMER: cat.tick(); return 0;
    case WM_LBUTTONDOWN: cat.mouseDown(); return 0;
    case WM_MOUSEMOVE: cat.mouseMove(); return 0;
    case WM_LBUTTONUP: cat.mouseUp(); return 0;
    case WM_CAPTURECHANGED: cat.cancelDrag(); return 0;
    case WM_RBUTTONUP: cat.showMenu(); return 0;
    case WM_COMMAND: cat.handleCommand(LOWORD(wParam)); return 0;
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
    case trayMessage:
        if (LOWORD(lParam) == WM_RBUTTONUP || LOWORD(lParam) == WM_LBUTTONUP) cat.showMenu();
        return 0;
    case WM_DESTROY:
        trayIcon(window, NIM_DELETE);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
    CreateMutexW(nullptr, TRUE, L"DesktopCatSingleInstance");
    if (GetLastError() == ERROR_ALREADY_EXISTS) return 0;
    srand(unsigned(time(nullptr)));

    WNDCLASSW windowClass = {};
    windowClass.lpfnWndProc = windowProc;
    windowClass.hInstance = instance;
    windowClass.lpszClassName = L"DesktopCat";
    windowClass.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32649));
    RegisterClassW(&windowClass);
    taskbarCreated = RegisterWindowMessageW(L"TaskbarCreated");

    HWND window = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
                                  L"DesktopCat", L"DesktopCat", WS_POPUP, 0, 0, 1, 1,
                                  nullptr, nullptr, instance, nullptr);
    if (!window) return 1;
    cat.start(window);
    ShowWindow(window, SW_SHOWNOACTIVATE);
    trayIcon(window, NIM_ADD);

    MSG message;
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    return 0;
}
