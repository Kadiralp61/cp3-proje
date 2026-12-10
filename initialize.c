#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "pokemon.h"

/*
 * Dosya açılamazsa veya okuma sırasında hata olursa
 * mesaj yazdırıp programı sonlandırır.
 */
static void fileError(const char *path)
{
    printf("Hata: %s dosyasi acilamadi veya okunamadi.\n", path);
    exit(1);
}

/* malloc/realloc NULL dönerse programı sonlandırır. */
static void allocationError(void)
{
    printf("Hata: bellek ayrilamadi.\n");
    exit(1);
}

/*
 * Dosyadaki boş olmayan satır sayısını döndürür.
 * Satır sayısı, malloc ile tam boyutta yer ayırmak için gerekli.
 */
static int countLines(const char *path)
{
    FILE *file;
    char line[LINE_SIZE];
    int count = 0;

    file = fopen(path, "r");
    if (file == NULL) {
        fileError(path);
    }

    while (fgets(line, sizeof line, file) != NULL) {
        if (line[0] != '\n' && line[0] != '\0') {
            count++;
        }
    }

    fclose(file);
    return count;
}

/* Types dizisinde ismi verilen tipin indeksini döndürür; bulamazsa -1. */
static int findTypeIndex(const Type types[TYPE_COUNT], const char *name)
{
    int i;

    for (i = 0; i < TYPE_COUNT; i++) {
        if (strcmp(types[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

void initializeTypes(Type types[TYPE_COUNT])
{
    FILE *file;
    int i;
    int j;

    file = fopen("types.txt", "r");
    if (file == NULL) {
        fileError("types.txt");
    }

    /* 18 saldiran tip; her biri 1 baslik + 18 savunan satiri */
    for (i = 0; i < TYPE_COUNT; i++) {
        char attacker[NAME_SIZE];

        if (fscanf(file, "%31s", attacker) != 1) {
            fileError("types.txt");
        }
        strcpy(types[i].name, attacker);

        /* 18 gerçek savunma tipi ve çarpanları */
        for (j = 0; j < TYPE_COUNT; j++) {
            char defender[NAME_SIZE];
            double multiplier;

            if (fscanf(file, "%31s %lf", defender, &multiplier) != 2) {
                fileError("types.txt");
            }

            strcpy(types[i].effects[j].atkName, types[i].name);
            strcpy(types[i].effects[j].defName, defender);
            types[i].effects[j].multiplier = multiplier;
        }

        /* 19. etki: savunma tipi None, çarpanı 1.0 */
        strcpy(types[i].effects[EFFECT_COUNT - 1].atkName, types[i].name);
        strcpy(types[i].effects[EFFECT_COUNT - 1].defName, "None");
        types[i].effects[EFFECT_COUNT - 1].multiplier = 1.0;
    }

    fclose(file);
}

void initializeMoves(const Type types[TYPE_COUNT], Move **moves, int *moveCount)
{
    FILE *file;
    int count;
    int i;

    /* 1) Dosyada kaç satır olduğunu say */
    count = countLines("moves.txt");
    if (count <= 0) {
        fileError("moves.txt");
    }

    /* 2) Tam satır sayısı kadar Move için yer ayır */
    *moves = malloc(count * sizeof(Move));
    if (*moves == NULL) {
        allocationError();
    }
    *moveCount = count;

    /* 3) Dosyayı baştan aç ve değerleri oku */
    file = fopen("moves.txt", "r");
    if (file == NULL) {
        fileError("moves.txt");
    }

    for (i = 0; i < count; i++) {
        char name[NAME_SIZE];
        char typeName[NAME_SIZE];
        char category[NAME_SIZE];
        double power;
        int typeIndex;

        if (fscanf(file, "%31s %31s %31s %lf",
                   name, typeName, category, &power) != 4) {
            fileError("moves.txt");
        }

        strcpy((*moves)[i].name, name);
        (*moves)[i].power = power;

        typeIndex = findTypeIndex(types, typeName);
        if (typeIndex < 0) {
            fileError("moves.txt");
        }
        (*moves)[i].type = types[typeIndex];

        /* 4) Kategoriye göre menzil: Physical 2, Special 4 */
        if (strcmp(category, "Physical") == 0) {
            (*moves)[i].category = CATEGORY_PHYSICAL;
            (*moves)[i].range = 2;
        } else if (strcmp(category, "Special") == 0) {
            (*moves)[i].category = CATEGORY_SPECIAL;
            (*moves)[i].range = 4;
        } else {
            fileError("moves.txt");
        }
    }

    fclose(file);
}
/*
 * İkinci tipi olmayan Pokemon'lar için "None" tipi üretir.
 * Tüm etki çarpanları 1.0'dır.
 */
static Type makeNoneType(void)
{
    Type none;
    int i;

    strcpy(none.name, "None");
    for (i = 0; i < EFFECT_COUNT; i++) {
        strcpy(none.effects[i].atkName, "None");
        strcpy(none.effects[i].defName, "None");
        none.effects[i].multiplier = 1.0;
    }
    return none;
}

void initializePokemons(const Type types[TYPE_COUNT], const Move *moves,
                        int moveCount, Pokemon **pokemons, int *pokemonCount)
{
    FILE *file;
    Type none;
    int count;
    int i;
    int k;

    if (moveCount <= 0) {
        fileError("pokemon.txt");
    }

    none = makeNoneType();

    /* 1) Dosyada kaç Pokemon olduğunu say */
    count = countLines("pokemon.txt");
    if (count <= 0) {
        fileError("pokemon.txt");
    }

    /* 2) Tam sayı kadar Pokemon için yer ayır */
    *pokemons = malloc(count * sizeof(Pokemon));
    if (*pokemons == NULL) {
        allocationError();
    }
    *pokemonCount = count;

    /* 3) Dosyayı aç ve değerleri oku */
    file = fopen("pokemon.txt", "r");
    if (file == NULL) {
        fileError("pokemon.txt");
    }

    for (i = 0; i < count; i++) {
        char name[NAME_SIZE];
        char type1[NAME_SIZE];
        char type2[NAME_SIZE];
        int maxHP;
        int attack;
        int defense;
        int spAtk;
        int spDef;
        int speed;
        int typeIndex;
        int chosen[MOVE_SLOTS];

        if (fscanf(file, "%31s %31s %31s %d %d %d %d %d %d",
                   name, type1, type2, &maxHP, &attack, &defense,
                   &spAtk, &spDef, &speed) != 9) {
            fileError("pokemon.txt");
        }

        strcpy((*pokemons)[i].name, name);

        /* Birinci tip her zaman var */
        typeIndex = findTypeIndex(types, type1);
        if (typeIndex < 0) {
            fileError("pokemon.txt");
        }
        (*pokemons)[i].types[0] = types[typeIndex];

        /* İkinci tip "-" ise None kullan */
        if (strcmp(type2, "-") == 0) {
            (*pokemons)[i].types[1] = none;
        } else {
            typeIndex = findTypeIndex(types, type2);
            if (typeIndex < 0) {
                fileError("pokemon.txt");
            }
            (*pokemons)[i].types[1] = types[typeIndex];
        }

        (*pokemons)[i].maxHP = maxHP;
        (*pokemons)[i].currentHP = maxHP;
        (*pokemons)[i].attack = attack;
        (*pokemons)[i].defense = defense;
        (*pokemons)[i].spAtk = spAtk;
        (*pokemons)[i].spDef = spDef;
        (*pokemons)[i].speed = speed;

        /* 4) Rastgele 4 benzersiz hareket seç */
        for (k = 0; k < MOVE_SLOTS; k++) {
            int candidate;
            int duplicate;
            int j;

            do {
                candidate = rand() % moveCount;
                duplicate = 0;
                for (j = 0; j < k; j++) {
                    if (chosen[j] == candidate) {
                        duplicate = 1;
                        break;
                    }
                }
            } while (duplicate);

            chosen[k] = candidate;
            (*pokemons)[i].moves[k] = moves[candidate];
        }
    }

    fclose(file);
}

void initialize(Type types[TYPE_COUNT], Move **moves, int *moveCount,
                Pokemon **pokemons, int *pokemonCount,
                Player *player1, Player *player2)
{
    int i;
    int k;

    /* 0) Rastgeleliği her çalıştırmada farklı yap */
    srand((unsigned int)time(NULL));

    /* 1) Üç başlatma fonksiyonunu sırayla çağır */
    initializeTypes(types);
    initializeMoves(types, moves, moveCount);
    initializePokemons(types, *moves, *moveCount, pokemons, pokemonCount);

    /* 2) Oyuncu isimleri */
    strcpy(player1->name, "Player 1");
    strcpy(player2->name, "Player 2");

    /* 3) Her oyuncuya 6 benzersiz Pokemon seç */
    for (i = 0; i < 2; i++) {
        Player *player = (i == 0) ? player1 : player2;
        int chosen[TEAM_SIZE];

        for (k = 0; k < TEAM_SIZE; k++) {
            int index;
            int duplicate;
            int j;

            do {
                index = rand() % *pokemonCount;
                duplicate = 0;
                for (j = 0; j < k; j++) {
                    if (chosen[j] == index) {
                        duplicate = 1;
                        break;
                    }
                }
            } while (duplicate);

            chosen[k] = index;
            player->pokemons[k] = (*pokemons)[index];
        }

        player->currentIndex = 1;
    }

    /* 4) Oyuncuları tahtanın zıt kenarlarına yerleştir */
    player1->position.x = 0;
    player1->position.y = 4;
    player2->position.x = BOARD_SIZE - 1;
    player2->position.y = 4;
}