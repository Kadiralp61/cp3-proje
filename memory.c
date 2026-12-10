#include <stdlib.h>
#include "pokemon.h"

/* initializeMoves ve initializePokemons icinde ayrilan dizileri serbest birakir. */
void freeMemory(Move *moves, Pokemon *pokemons)
{
    free(moves);
    free(pokemons);
}