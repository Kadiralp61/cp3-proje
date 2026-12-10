#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pokemon.h"

/*
 * İki konum arasındaki Manhattan mesafesini döndürür.
 * Mesafe = |x1-x2| + |y1-y2|
 */
int calculateDistance(Position a, Position b)
{
    int dx = a.x - b.x;
    int dy = a.y - b.y;

    if (dx < 0) {
        dx = -dx;
    }
    if (dy < 0) {
        dy = -dy;
    }

    return dx + dy;
}

/*
 * 10x10 tahtayı, oyuncuların aktif Pokemon bilgilerini
 * ve aralarındaki mesafeyi yazdırır.
 */
void printBoard(const Player *player1, const Player *player2)
{
    char board[BOARD_SIZE][BOARD_SIZE];
    const Pokemon *first;
    const Pokemon *second;
    int x;
    int y;

    /* 1) Tahtayı boş hücrelerle doldur */
    for (y = 0; y < BOARD_SIZE; y++) {
        for (x = 0; x < BOARD_SIZE; x++) {
            board[y][x] = '.';
        }
    }

    /* 2) Oyuncuların bulunduğu hücreleri yerleştir */
    board[player1->position.y][player1->position.x] = '1';
    board[player2->position.y][player2->position.x] = '2';

    /* 3) Sütun numaralarını yazdır */
    printf("\n  ");
    for (x = 0; x < BOARD_SIZE; x++) {
        printf(" %d", x);
    }
    printf("\n");

    /* 4) Satır satır tahtayı yazdır */
    for (y = 0; y < BOARD_SIZE; y++) {
        printf("%d ", y);
        for (x = 0; x < BOARD_SIZE; x++) {
            printf(" %c", board[y][x]);
        }
        printf("\n");
    }

    /* 5) Oyuncu bilgilerini ve mesafeyi yazdır */
    first = &player1->pokemons[player1->currentIndex - 1];
    second = &player2->pokemons[player2->currentIndex - 1];

    printf("\n1: %s %d/%d HP (%d,%d)\n",
           first->name, first->currentHP, first->maxHP,
           player1->position.x, player1->position.y);
    printf("2: %s %d/%d HP (%d,%d)\n",
           second->name, second->currentHP, second->maxHP,
           player2->position.x, player2->position.y);
    printf("Mesafe: %d\n",
           calculateDistance(player1->position, player2->position));
}
/* Tur özetine güvenli şekilde metin ekler (200 karakteri aşmaz). */
static void appendSummary(char *summary, const char *text)
{
    int used = (int)strlen(summary);
    int remaining = SUMMARY_SIZE - used;

    if (remaining <= 1) {
        return;
    }
    snprintf(summary + used, (size_t)remaining, "%s", text);
}

/*
 * Saldırı tipinin, savunan tip adına karşı çarpanını bulur.
 * Bulunamazsa 1.0 döndürür.
 */
static double findEffect(const Type *attackType, const char *defenderTypeName)
{
    int i;

    for (i = 0; i < EFFECT_COUNT; i++) {
        if (strcmp(attackType->effects[i].defName, defenderTypeName) == 0) {
            return attackType->effects[i].multiplier;
        }
    }
    return 1.0;
}

/*
 * Hasarı hesaplar, savunanın HP'sini günceller.
 * Menzil dışındaysa saldırı ıskalar.
 */
void applyDamage(Pokemon *attacker, Pokemon *defender, const Move *move,
                 int distance, RoundLog *log)
{
    char message[SUMMARY_SIZE];
    double attackStat;
    double defenseStat;
    double effect1;
    double effect2;
    double stab;
    double rawDamage;
    int damage;

    /* 1) Menzil kontrolü */
    if (distance > move->range) {
        snprintf(message, sizeof message,
                 "%s menzil disi! (mesafe %d, menzil %d) ",
                 move->name, distance, move->range);
        printf("%s\n", message);
        appendSummary(log->summary, message);
        return;
    }

    /* 2) Fiziksel / özel saldırıya göre stat seç */
    if (move->category == CATEGORY_PHYSICAL) {
        attackStat = (double)attacker->attack;
        defenseStat = (double)defender->defense;
    } else {
        attackStat = (double)attacker->spAtk;
        defenseStat = (double)defender->spDef;
    }

    /* 0'a bölmeyi önle */
    if (defenseStat <= 0) {
        defenseStat = 1;
    }

    /* 3) Tip etkinliği çarpanları (savunanın iki tipine karşı) */
    effect1 = findEffect(&move->type, defender->types[0].name);
    effect2 = findEffect(&move->type, defender->types[1].name);

    /* 4) STAB: saldırı tipi, saldıranın tiplerinden biriyle aynıysa 1.5 */
    if (strcmp(move->type.name, attacker->types[0].name) == 0 ||
        strcmp(move->type.name, attacker->types[1].name) == 0) {
        stab = 1.5;
    } else {
        stab = 1.0;
    }

    /* 5) Hasar hesabı ve HP güncelleme */
    rawDamage = move->power * (attackStat / defenseStat) * effect1 * effect2 * stab;
    damage = (int)rawDamage;
    if (damage < 0) {
        damage = 0;
    }

    defender->currentHP -= damage;
    if (defender->currentHP < 0) {
        defender->currentHP = 0;
    }

    snprintf(message, sizeof message,
             "%s, %s kullandi (%d hasar) -> %s %d/%d HP. ",
             attacker->name, move->name, damage,
             defender->name, defender->currentHP, defender->maxHP);
    printf("%s\n", message);
    appendSummary(log->summary, message);
}
typedef struct {
    int action;       /* 1 = Saldiri, 2 = Degisim, 3 = Hareket */
    int moveIndex;    /* secilen hareket (0-3) */
    int switchIndex;  /* secilen Pokemon (1-6) */
    Position target;  /* hareket hedefi */
} Decision;

/* Girdi tamponunu satir sonuna kadar temizler. */
static void clearInput(void)
{
    int c;

    while ((c = getchar()) != '\n' && c != EOF) {
        /* kalan karakterleri at */
    }
}

/* Kullaniciya mesaj gosterir, min-max araliginda tam sayi okur. */
static int readInt(const char *prompt, int min, int max)
{
    int value;
    int result;

    printf("%s", prompt);
    for (;;) {
        result = scanf("%d", &value);
        if (result == EOF) {
            printf("\nGirdi bitti, program kapatiliyor.\n");
            exit(0);
        }
        if (result == 1 && value >= min && value <= max) {
            clearInput();
            return value;
        }
        clearInput();
        printf("Gecersiz giris. Tekrar dene: ");
    }
}

/* Oyuncunun hayatta (HP > 0) en az bir Pokemon'u var mi? */
static int hasAlivePokemon(const Player *player)
{
    int i;

    for (i = 0; i < TEAM_SIZE; i++) {
        if (player->pokemons[i].currentHP > 0) {
            return 1;
        }
    }
    return 0;
}

/* Takimdaki Pokemon'lari listeler. */
static void listPokemons(const Player *player)
{
    int i;

    for (i = 0; i < TEAM_SIZE; i++) {
        printf("%d - %s (%d/%d HP)%s\n",
               i + 1,
               player->pokemons[i].name,
               player->pokemons[i].currentHP,
               player->pokemons[i].maxHP,
               player->pokemons[i].currentHP <= 0 ? " [baygin]" : "");
    }
}

/*
 * Hareket hedefini okur.
 * Gecerli olmasi icin: tahtada olmali, rakip hucresi olmamali,
 * mevcut konuma Manhattan mesafesi 1 ile 3 arasinda olmali.
 */
static Position readTarget(const Player *self, const Player *opponent)
{
    Position target;
    int distance;
    int valid;

    do {
        printf("Hedef x y girin: ");
        for (;;) {
            int result = scanf("%d %d", &target.x, &target.y);

            if (result == EOF) {
                printf("\nGirdi bitti, program kapatiliyor.\n");
                exit(0);
            }
            if (result == 2) {
                break;
            }
            clearInput();
            printf("Gecersiz giris. Tekrar dene: ");
        }
        clearInput();

        distance = calculateDistance(self->position, target);
        valid = target.x >= 0 && target.x < BOARD_SIZE &&
                target.y >= 0 && target.y < BOARD_SIZE &&
                !(target.x == opponent->position.x &&
                  target.y == opponent->position.y) &&
                distance >= 1 && distance <= 3;

        if (!valid) {
            printf("Gecersiz hedef. Tahta icinde, rakip hucresi degil ve mesafe 1-3 olmali.\n");
        }
    } while (!valid);

    return target;
}

/* Secilen aksiyona gore detay bilgisini alir. */
static void askDetail(const Player *player, const Player *opponent,
                      Decision *decision)
{
    const Pokemon *current = &player->pokemons[player->currentIndex - 1];

    if (decision->action == 1) {
        int i;

        printf("%s icin hareketler:\n", current->name);
        for (i = 0; i < MOVE_SLOTS; i++) {
            printf("%d - %s (menzil %d)\n",
                   i + 1,
                   current->moves[i].name,
                   current->moves[i].range);
        }
        decision->moveIndex = readInt("Hareket secin (1-4): ", 1, MOVE_SLOTS) - 1;
    } else if (decision->action == 2) {
        int choice;

        printf("%s takimi:\n", player->name);
        listPokemons(player);

        do {
            choice = readInt("Degistirmek istediginiz Pokemon (1-6): ", 1, TEAM_SIZE);
            if (choice == player->currentIndex) {
                printf("Bu Pokemon zaten aktif. Baska secin.\n");
            } else if (player->pokemons[choice - 1].currentHP <= 0) {
                printf("Baygin Pokemon secilemez. Baska secin.\n");
            }
        } while (choice == player->currentIndex ||
                 player->pokemons[choice - 1].currentHP <= 0);

        decision->switchIndex = choice;
    } else {
        decision->target = readTarget(player, opponent);
    }
}

/* Saldiri sirasi/hareket sirasi icin once kim? 1 = player1, 2 = player2 */
static int firstPlayerBySpeed(const Player *player1, const Player *player2)
{
    const Pokemon *p1 = &player1->pokemons[player1->currentIndex - 1];
    const Pokemon *p2 = &player2->pokemons[player2->currentIndex - 1];

    if (p1->speed >= p2->speed) {
        return 1;
    }
    return 2;
}

/*
 * Bir turu oynatir.
 * Girdi alma -> degisim -> hareket -> saldiri sirasi uygulanir.
 */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wbuiltin-declaration-mismatch"
void round(Player *player1, Player *player2, RoundLog *log)
{
    Decision d1;
    Decision d2;
    int order[2];
    int i;
    int startIndex1;
    int startIndex2;
    char message[SUMMARY_SIZE];

    printBoard(player1, player2);
    log->summary[0] = '\0';

    /* 1) Aksiyon turlerini al */
    d1.action = readInt("Oyuncu 1: 1-Saldiri / 2-Degisim / 3-Hareket: ", 1, 3);
    d2.action = readInt("Oyuncu 2: 1-Saldiri / 2-Degisim / 3-Hareket: ", 1, 3);

    /* 2) Aksiyon detaylarini al */
    printf("\n--- Oyuncu 1 detayi ---\n");
    askDetail(player1, player2, &d1);
    printf("\n--- Oyuncu 2 detayi ---\n");
    askDetail(player2, player1, &d2);

    /* 3) Degisimler once uygulanir */
    if (d1.action == 2) {
        player1->currentIndex = d1.switchIndex;
        snprintf(message, sizeof message, "%s, %s secti. ",
                 player1->name,
                 player1->pokemons[player1->currentIndex - 1].name);
        printf("%s\n", message);
        appendSummary(log->summary, message);
    }
    if (d2.action == 2) {
        player2->currentIndex = d2.switchIndex;
        snprintf(message, sizeof message, "%s, %s secti. ",
                 player2->name,
                 player2->pokemons[player2->currentIndex - 1].name);
        printf("%s\n", message);
        appendSummary(log->summary, message);
    }

    /* 4) Hareketler: hizli Pokemon once */
    if (firstPlayerBySpeed(player1, player2) == 1) {
        order[0] = 1;
        order[1] = 2;
    } else {
        order[0] = 2;
        order[1] = 1;
    }

    for (i = 0; i < 2; i++) {
        Player *mover;
        Player *other;
        Decision *d;

        if (order[i] == 1) {
            mover = player1;
            other = player2;
            d = &d1;
        } else {
            mover = player2;
            other = player1;
            d = &d2;
        }

        if (d->action != 3) {
            continue;
        }

        /* Yavas oyuncunun hedefi bu arada dolduysa hareket iptal */
        if (d->target.x == other->position.x &&
            d->target.y == other->position.y) {
            snprintf(message, sizeof message,
                     "%s hareketi iptal (hucre dolu). ", mover->name);
            printf("%s\n", message);
        } else {
            mover->position = d->target;
            snprintf(message, sizeof message,
                     "%s (%d,%d) konumuna gitti. ",
                     mover->name, mover->position.x, mover->position.y);
            printf("%s\n", message);
        }
        appendSummary(log->summary, message);
    }

    /* Saldiri asamasina girerken aktif Pokemon'lari sakla */
    startIndex1 = player1->currentIndex;
    startIndex2 = player2->currentIndex;

    /* 5) Saldirilar: hizli Pokemon once, guncel konumlarla */
    for (i = 0; i < 2; i++) {
        Player *attackerPlayer;
        Player *defenderPlayer;
        Decision *d;
        Pokemon *attacker;
        Pokemon *defender;
        int distance;

        if (order[i] == 1) {
            attackerPlayer = player1;
            defenderPlayer = player2;
            d = &d1;
        } else {
            attackerPlayer = player2;
            defenderPlayer = player1;
            d = &d2;
        }

        /* Sadece saldiri secebilenler vurur (degisim/hareket yapan vuramaz) */
        if (d->action != 1) {
            continue;
        }

        /* Bu turda Pokemon bayilip yerine yenisi geldiyse saldiramaz */
        if (order[i] == 1 && player1->currentIndex != startIndex1) {
            continue;
        }
        if (order[i] == 2 && player2->currentIndex != startIndex2) {
            continue;
        }

        attacker = &attackerPlayer->pokemons[attackerPlayer->currentIndex - 1];
        defender = &defenderPlayer->pokemons[defenderPlayer->currentIndex - 1];

        /* Saldiran bayginsa (onceki saldirida bayilmissa) saldiramaz */
        if (attacker->currentHP <= 0) {
            continue;
        }
        /* Savunan zaten bayginsa hasar uygulanmaz */
        if (defender->currentHP <= 0) {
            continue;
        }

        distance = calculateDistance(attackerPlayer->position,
                                     defenderPlayer->position);
        applyDamage(attacker, defender,
                    &attacker->moves[d->moveIndex], distance, log);

        /* Savunan bayildiysa bir sonraki canli Pokemon'a gec */
        if (defender->currentHP <= 0) {
            int j;
            int found = 0;

            for (j = 0; j < TEAM_SIZE; j++) {
                if (defenderPlayer->pokemons[j].currentHP > 0) {
                    defenderPlayer->currentIndex = j + 1;
                    found = 1;
                    break;
                }
            }

            if (found) {
                snprintf(message, sizeof message, "%s, %s gonderdi. ",
                         defenderPlayer->name,
                         defenderPlayer->pokemons[defenderPlayer->currentIndex - 1].name);
                printf("%s\n", message);
                appendSummary(log->summary, message);
            }
        }
    }

    if (log->summary[0] == '\0') {
        strcpy(log->summary, "Turda kayda deger bir olay olmadi.");
    }
}
#pragma GCC diagnostic pop
void game(Player *player1, Player *player2)
{
    RoundLog *history = NULL;
    int roundCount = 0;
    int i;

    while (hasAlivePokemon(player1) && hasAlivePokemon(player2)) {
        RoundLog *temp;

        /* Her tur için geçmiş dizisini 1 eleman büyüt */
        temp = realloc(history, (roundCount + 1) * sizeof(RoundLog));
        if (temp == NULL) {
            printf("Hata: bellek ayrilamadi.\n");
            free(history);
            exit(1);
        }
        history = temp;

        history[roundCount].roundNumber = roundCount + 1;
        round(player1, player2, &history[roundCount]);
        roundCount++;
    }

    printf("\n=== Oyun Bitti ===\n");
    if (hasAlivePokemon(player1)) {
        printf("Kazanan: %s\n", player1->name);
    } else {
        printf("Kazanan: %s\n", player2->name);
    }

    printf("\n=== Savas Gecmisi ===\n");
    for (i = 0; i < roundCount; i++) {
        printf("Tur %d: %s\n", history[i].roundNumber, history[i].summary);
    }

    free(history);
}