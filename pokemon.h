#ifndef POKEMON_H
#define POKEMON_H

#define BOARD_SIZE 10
#define TYPE_COUNT 18
#define EFFECT_COUNT 19
#define TEAM_SIZE 6
#define MOVE_SLOTS 4
#define NAME_SIZE 32
#define LINE_SIZE 256
#define SUMMARY_SIZE 200

typedef enum {
    CATEGORY_PHYSICAL,
    CATEGORY_SPECIAL
} MoveCategory;

typedef struct {
    char atkName[NAME_SIZE];
    char defName[NAME_SIZE];
    double multiplier;
} TypeEffect;

typedef struct {
    char name[NAME_SIZE];
    TypeEffect effects[EFFECT_COUNT];
} Type;

typedef struct {
    char name[NAME_SIZE];
    Type type;
    MoveCategory category;
    double power;
    int range;
} Move;

typedef struct {
    int x;
    int y;
} Position;

typedef struct {
    char name[NAME_SIZE];
    Type types[2];
    int maxHP;
    int currentHP;
    int attack;
    int defense;
    int spAtk;
    int spDef;
    int speed;
    Move moves[MOVE_SLOTS];
} Pokemon;

typedef struct {
    char name[NAME_SIZE];
    Pokemon pokemons[TEAM_SIZE];
    int currentIndex;
    Position position;
} Player;

typedef struct {
    int roundNumber;
    char summary[SUMMARY_SIZE];
} RoundLog;

void initialize(Type types[TYPE_COUNT], Move **moves, int *moveCount,
                Pokemon **pokemons, int *pokemonCount,
                Player *player1, Player *player2);
void initializeTypes(Type types[TYPE_COUNT]);
void initializeMoves(const Type types[TYPE_COUNT], Move **moves, int *moveCount);
void initializePokemons(const Type types[TYPE_COUNT], const Move *moves,
                        int moveCount, Pokemon **pokemons, int *pokemonCount);
void game(Player *player1, Player *player2);

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wbuiltin-declaration-mismatch"
void round(Player *player1, Player *player2, RoundLog *log);
#pragma GCC diagnostic pop

void printBoard(const Player *player1, const Player *player2);
int calculateDistance(Position a, Position b);
void applyDamage(Pokemon *attacker, Pokemon *defender, const Move *move,
                 int distance, RoundLog *log);
void freeMemory(Move *moves, Pokemon *pokemons);

#endif