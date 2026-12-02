#include "codegen.h"
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#define MAX_UNITS_PER_KIND 50
#define MAX_TREASURE_PER_KIND 20
#define MAX_KINDS 16
#define MAX_ANIMALS_PER_KIND 10
#define MAX_BUILDINGS_PER_KIND 10

typedef struct {
  const char *word;
  const char *game;
} Word;

/* Nombres sacados de dbobjects.dat del juego, sin espacios. Los que empiezan
   con "h" son heroes: solo puede haber uno de cada uno. */
static const Word units[] = {
    {"ciudadano", "Citizen"},              {"ciudadana", "FemaleCitizen"},
    {"sacerdote", "Priest"},               {"profeta", "Prophet"},
    {"garrotero", "Inf01-Clubman"},        {"lanzapiedras", "Inf01-RockThrower"},
    {"lancero", "Inf02-Spearman"},         {"macero", "Inf03-Maceman"},
    {"falange", "Inf04-Phalanx"},          {"vikingo", "Inf05-Viking"},
    {"barbaro", "Inf05-Barbarian"},        {"piquero", "Inf06-Pikeman"},
    {"espadachin", "Inf06-LongSword"},     {"alabardero", "Inf08-Halberdier"},
    {"mosquetero", "Inf08-Musketeer"},     {"granadero", "Inf09-Grenadier"},
    {"ametrallador", "Inf10-MachineGun"},  {"francotirador", "Inf10-Sniper"},
    {"bazuca", "Inf11-BazookaInfantry"},   {"lanzallamas", "Inf11-FlameThrower"},
    {"marine", "Inf11-Marine"},            {"centinela", "Inf13-Sentinel"},
    {"guardian", "Inf14-Guardian"},        {"hondero", "Arch02-Slinger"},
    {"arquero", "Arch03-SimpleBowman"},    {"ballestero", "Arch05-CrossBow"},
    {"arquero_largo", "Arch06-LongBow"},   {"arquero_montado", "Arch06-CavalryArcher"},
    {"jinete", "Cav03-Horseman"},          {"elefante", "Cav04-WarElephant"},
    {"catafracto", "Cav05-Cataphract"},    {"caballero", "Cav06-Knight"},
    {"ariete", "Siege04-Ram"},             {"torre_asedio", "Siege04-Tower"},
    {"panzer", "Tank11Panzer"},            {"sherman", "Tank11Sherman"},
    {"tanque", "Tank12M1A1"},              {"leopard", "Tank12Leopard"},
    {"gladiador", "Tank13Gladiator"},      {"centurion", "Tank14Centurion"},
    {"zeus", "MechZeus"},                  {"apolo", "MechApollo"},
    {"ares", "MechAres"},                  {"hades", "MechHades"},
    {"minotauro", "MechMinotaur"},         {"poseidon", "MechPoseidon"},
    {"gilgamesh", "h2-3Gilgamesh(Morale)"},
    {"sargon", "h1-3SargonofAkkad(heal)"},
    {"alejandro", "h1-4AlexandertheGreat(heal)"},
    {"anibal", "h2-4Hannibal(Morale)"},
    {"cesar", "h2-5JuliusCaesar(Morale)"},
    {"carlomagno", "h1-5Charlemagne(heal)"},
    {"ricardo", "h2-6RichardtheLionheart(Morale)"},
    {"enrique", "h2-7HenryV(Morale)"},
    {"isabel", "h1-7Isabella(heal)"},
    {"isabel_i", "h1-8ElizabethI(heal)"},
    {"cromwell", "h2-8OliverCromwell(Morale)"},
    {"napoleon", "h2-9Napoleon(Morale)"},
    {"bismarck", "h1-9OttoVonBismarck(heal)"},
    {"rommel", "h1-11Rommel(heal)"},
    {"molotov", "h2-13SergeiMolotov(Morale)"},
    {NULL, NULL},
};

static const Word resources[] = {
    {"oro", "Gold"}, {"hierro", "Iron"}, {"piedra", "Stone"}, {"bayas", "Berry"}, {NULL, NULL},
};

static const Word maps[] = {
    {"pradera", "Plains"},
    {"montanas", "Highlands"},
    {"continente", "Continental"},
    {"islas", "Large Islands"},
    {"islitas", "Small Islands"},
    {"mediterraneo", "Mediterranean"},
    {"torneo", "Tournament Islands"},
    {NULL, NULL},
};

static const Word climates[] = {
    {"pasto", "kGrassMap"}, {"nieve", "kWinterMap"}, {"desierto", "kDesertMap"}, {NULL, NULL},
};

typedef struct {
  const char *word;
  const char *game;
  int wild;
} Animal;

static const Animal animals[] = {
    {"venado", "Res-Deer", 0},    {"cabra", "Res-Goat", 0},        {"caballo", "Res-Horse", 0},
    {"jirafa", "Res-Giraffe", 0}, {"avestruz", "Res-Ostrich", 0},  {"elefante", "Res-Elephant", 0},
    {"morsa", "Res-Walrus", 0},   {"hipopotamo", "Res-Hippopotamus", 0},
    {"lobo", "Res-Wolf", 1},      {"tigre", "Res-Tiger", 1},
    {NULL, NULL, 0},
};

static const Word buildings[] = {
    {"casa", "bHouse"},
    {"granero", "bGranary"},
    {"granja", "bFarm"},
    {"cuartel", "bBarracks"},
    {"arqueria", "bArcheryRange"},
    {"establo", "bStable"},
    {"asedio", "bSiegeFactory"},
    {"templo", "bTemple"},
    {"hospital", "bHospital"},
    {"universidad", "bUniversity"},
    {"torre", "bGuardTower-Middle"},
    {"fortaleza", "bFortress"},
    {"aldea", "bSettlement"},
    {"fabrica_tanques", "bTankFactory"},
    {"antiaerea", "bAA13MissileTower"},
    {"fabrica_cyber", "bCyberFactory"},
    {NULL, NULL},
};

/* Murallas: piezas "b  Wall - X" y puertas "b  Gate - X" del juego. */
static const Word walls[] = {
    {"cobre", "Copper"},     {"bronce", "Bronze"}, {"medieval", "Middle"},
    {"imperial", "Imperial"}, {"atomica", "WW1"},  {"digital", "Digital"},
    {NULL, NULL},
};
#define WALL_RADIUS 20

/* Ciudad en defensa (casillas desde el capitolio; la muralla esta a 20 y sus
   puertas en (0, 20) y (0, -20)). Los edificios rodean el capitolio por todos
   lados, sin tapar las filas del ejercito que van frente a las puertas. */
static const double building_spots[][2] = {
    {7, 0},   {-7, 0},  {5, 5},    {-5, 5},   {5, -5},   {-5, -5},  {0, 7},    {0, -7},
    {11, 0},  {-11, 0}, {10, 5},   {-10, 5},  {10, -5},  {-10, -5}, {15, 0},   {-15, 0},
    {15, 5},  {-15, 5}, {15, -5},  {-15, -5}, {15, 10},  {-15, 10}, {15, -10}, {-15, -10},
};
/* Torres y antiaereas: a los lados de cada puerta y en las esquinas. */
static const double defense_spots[][2] = {
    {4, 18},   {-4, 18},   {4, -18},  {-4, -18}, {17, 17},
    {-17, 17}, {17, -17}, {-17, -17}, {18, 0},   {-18, 0},
};
/* Barrios: las 4 esquinas de la ciudad, por dentro de la muralla. El juego no
   deja poner nada del jugador a mas de ~20 casillas del capitolio (probado: a
   24 ya no pone nada), asi que fuera de la muralla solo van minas y animales
   (las afueras). Lugares para la esquina noreste; las otras usan los signos. */
typedef struct {
  const char *word;
  double x, y;
} Direction;

static const Direction directions[] = {
    {"noreste", 1, 1}, {"noroeste", -1, 1}, {"sureste", 1, -1}, {"suroeste", -1, -1},
    {NULL, 0, 0},
};
#define MAX_OUTPOSTS 4
static const double outpost_spots[][2] = {{14.5, 13}, {17.5, 13}};
static const double outpost_units[][2] = {
    {13.5, 15.5}, {14.5, 15.5}, {15.5, 15.5}, {16.5, 15.5}, {17.5, 15.5}, {18.5, 15.5},
    {13.5, 16.5}, {14.5, 16.5}, {15.5, 16.5}, {13.5, 17.5}, {14.5, 17.5}, {15.5, 17.5},
    {13.5, 18.5}, {14.5, 18.5}, {15.5, 18.5},
};
#define OUTPOST_SPOTS ((int)(sizeof outpost_spots / sizeof outpost_spots[0]))
#define OUTPOST_UNITS ((int)(sizeof outpost_units / sizeof outpost_units[0]))

#define BUILDING_SPOTS ((int)(sizeof building_spots / sizeof building_spots[0]))
#define DEFENSE_SPOTS ((int)(sizeof defense_spots / sizeof defense_spots[0]))
#define FRONT_ROW 16.0
#define LAST_ROW 9.5
#define ROW_GAP 1.5
#define CIVIL_SPOTS 24

/* relieve y bosques reemplazan lineas del mapa base (valores probados en el juego) */
typedef struct {
  const char *word;
  const char *key[3];
  const char *value[3];
} Setting;

static const Setting reliefs[] = {
    {"normal", {NULL}, {NULL}},
    {"plano", {"MaxIntElevation", "HeightMapChaos", NULL}, {"4", "6", NULL}},
    {"montanoso", {"MaxIntElevation", "ElevationScale", "HeightMapChaos"}, {"15", "1", "50"}},
    {NULL, {NULL}, {NULL}},
};

static const Setting forests[] = {
    {"pocos", {"MaxClumpsPerForest", NULL}, {"1", NULL}},
    {"normal", {NULL}, {NULL}},
    {"muchos", {"ForestsPerPlayer", "MaxClumpsPerForest", NULL}, {"4", "4", NULL}},
    {NULL, {NULL}, {NULL}},
};

static const Setting *find_setting(const Setting *list, const char *word) {
  for (; list->word != NULL; list++) {
    if (strcmp(list->word, word) == 0) return list;
  }
  return NULL;
}

static const char *join_settings(const Setting *list, char *buffer, size_t size) {
  size_t used = 0;
  buffer[0] = '\0';
  for (; list->word != NULL && used < size; list++) {
    used += snprintf(buffer + used, size - used, "%s%s", used ? ", " : "", list->word);
  }
  return buffer;
}

static const Word sizes[] = {
    {"diminuto", "Diminuto (Tiny)"}, {"pequeno", "Pequeno (Small)"},
    {"mediano", "Mediano (Medium)"}, {"grande", "Grande (Large)"},
    {"enorme", "Enorme (Huge)"},     {"gigante", "Gigante (Gigantic)"},
    {NULL, NULL},
};

static const char *epochs[15] = {
    NULL,         "Paleo",      "Stone",      "Copper",   "Bronze",
    "Dark",       "Middle",     "Renaissance", "Imperial", "Industrial",
    "WW1",        "WW2",        "Modern",     "Information", "Nano",
};

/* Como salen en el menu del juego en espanol (sacado de Language.dll). */
static const char *epoch_names[15] = {
    NULL,
    "Edad Prehistorica",
    "Edad de Piedra",
    "Edad de Cobre",
    "Edad de Bronce",
    "Edad Oscura",
    "Edad Media",
    "Renacimiento",
    "Edad Imperial",
    "Edad Industrial",
    "Edad Atomica - IGM",
    "Edad Atomica - IIGM",
    "Edad Atomica - Moderna",
    "Edad Digital",
    "Nano Edad",
};

static const char *find(const Word *list, const char *word) {
  for (; list->word != NULL; list++) {
    if (strcmp(list->word, word) == 0) return list->game;
  }
  return NULL;
}

const char *game_unit_name(const char *word) { return find(units, word); }
const char *game_resource_name(const char *word) { return find(resources, word); }
const char *game_map_name(const char *word) { return find(maps, word); }
const char *game_size_name(const char *word) { return find(sizes, word); }
const char *game_climate_name(const char *word) { return find(climates, word); }
const char *game_relief_name(const char *word) {
  const Setting *s = find_setting(reliefs, word);
  return s ? s->word : NULL;
}
const char *game_forest_name(const char *word) {
  const Setting *s = find_setting(forests, word);
  return s ? s->word : NULL;
}

static int is_hero(const char *word) { return game_unit_name(word)[0] == 'h'; }

static const Animal *find_animal(const char *word) {
  for (const Animal *a = animals; a->word != NULL; a++) {
    if (strcmp(a->word, word) == 0) return a;
  }
  return NULL;
}

const char *game_animal_name(const char *word) {
  const Animal *a = find_animal(word);
  return a ? a->game : NULL;
}

const char *game_building_name(const char *word) { return find(buildings, word); }
const char *game_wall_name(const char *word) { return find(walls, word); }

static const Direction *find_direction(const char *word) {
  for (const Direction *d = directions; d->word != NULL; d++) {
    if (strcmp(d->word, word) == 0) return d;
  }
  return NULL;
}

const char *game_outpost_name(const char *word) {
  const Direction *d = find_direction(word);
  return d ? d->word : NULL;
}

static const char *join(const Word *list, char *buffer, size_t size) {
  size_t used = 0;
  buffer[0] = '\0';
  for (; list->word != NULL && used < size; list++) {
    used += snprintf(buffer + used, size - used, "%s%s", used ? ", " : "", list->word);
  }
  return buffer;
}

const char *valid_words(const char *setting) {
  static char buffer[1024];
  if (strcmp(setting, "fieras") == 0) {
    size_t used = 0;
    buffer[0] = '\0';
    for (const Animal *a = animals; a->word != NULL; a++) {
      used += snprintf(buffer + used, sizeof buffer - used, "%s%s", used ? ", " : "", a->word);
    }
    return buffer;
  }
  if (strcmp(setting, "construir") == 0) return join(buildings, buffer, sizeof buffer);
  if (strcmp(setting, "muralla") == 0) return join(walls, buffer, sizeof buffer);
  if (strcmp(setting, "barrio") == 0) {
    size_t used = 0;
    buffer[0] = '\0';
    for (const Direction *d = directions; d->word != NULL; d++) {
      used += snprintf(buffer + used, sizeof buffer - used, "%s%s", used ? ", " : "", d->word);
    }
    return buffer;
  }
  if (strcmp(setting, "clima") == 0) return join(climates, buffer, sizeof buffer);
  if (strcmp(setting, "relieve") == 0) return join_settings(reliefs, buffer, sizeof buffer);
  if (strcmp(setting, "bosques") == 0) return join_settings(forests, buffer, sizeof buffer);
  if (strcmp(setting, "poblar") == 0) return join(units, buffer, sizeof buffer);
  if (strcmp(setting, "tesoro") == 0) return join(resources, buffer, sizeof buffer);
  if (strcmp(setting, "terreno") == 0) return join(maps, buffer, sizeof buffer);
  return join(sizes, buffer, sizeof buffer);
}

int program_has_world(const ASTNode *program) {
  for (; program != NULL; program = program->next) {
    if (program->type == WORLD_DECL) return 1;
  }
  return 0;
}

typedef struct {
  const char *word;
  long amount;
  int line;
} Kind;

typedef struct {
  Kind units[MAX_KINDS];
  int unitCount;
  Kind treasures[MAX_KINDS];
  int treasureCount;
  Kind animals[MAX_KINDS];
  int animalCount;
  Kind buildings[MAX_KINDS];
  int buildingCount;
  const char *wall;
  int wallLine;
  int used;
  int line;
} Group;

typedef struct {
  const Direction *direction;
  int line;
  Group group;
} Outpost;

typedef struct {
  const char *name;
  const char *size;
  const char *terrain;
  const char *climate;
  const char *relief;
  const char *forests;
  long water;
  int hasWater;
  Group common;
  Group epoch[15];
  Outpost outposts[MAX_OUTPOSTS];
  int outpostCount;
  Group outskirts;
  int merged;
} Plan;

static int defeat(int line, const char *message) {
  fprintf(stderr, "DERROTA en la linea %d: %s\n", line, message);
  return 0;
}

static const Symbol *value_of(const SymbolTable *table, const ASTNode *item) {
  for (const Symbol *symbol = table->head; symbol != NULL; symbol = symbol->next) {
    if (symbol->item == item && symbol->hasValue) return symbol;
  }
  return NULL;
}

static int add_kind(Plan *plan, Kind *list, int *count, const ASTNode *item, long amount) {
  for (int i = 0; i < *count; i++) {
    if (strcmp(list[i].word, item->data.worldItem.word) == 0) {
      list[i].amount += amount;
      plan->merged++;
      return 1;
    }
  }
  if (*count == MAX_KINDS) return defeat(item->line, "hay demasiadas cosas distintas en el imperio");
  list[*count].word = item->data.worldItem.word;
  list[*count].amount = amount;
  list[*count].line = item->line;
  (*count)++;
  return 1;
}

static int add_items(Plan *plan, Group *group, const ASTNode *item, const SymbolTable *table);

static int add_item(Plan *plan, Group *group, const ASTNode *item, const SymbolTable *table) {
  const Symbol *symbol = value_of(table, item);
  if (symbol == NULL) return defeat(item->line, "no se pudo calcular este valor");
  switch (item->type) {
  case SIZE_STMT: plan->size = symbol->value.strValue; break;
  case TERRAIN_STMT: plan->terrain = symbol->value.strValue; break;
  case WATER_STMT:
    if (symbol->value.intValue > 10) {
      return defeat(item->line, "el agua va de 0 (nada) a 10 (casi todo agua)");
    }
    plan->water = symbol->value.intValue;
    plan->hasWater = 1;
    break;
  case POPULATE_STMT:
    group->used = 1;
    return add_kind(plan, group->units, &group->unitCount, item, symbol->value.intValue);
  case TREASURE_STMT:
    group->used = 1;
    return add_kind(plan, group->treasures, &group->treasureCount, item, symbol->value.intValue);
  case CLIMATE_STMT: plan->climate = symbol->value.strValue; break;
  case RELIEF_STMT: plan->relief = symbol->value.strValue; break;
  case FOREST_STMT: plan->forests = symbol->value.strValue; break;
  case ANIMAL_STMT:
    group->used = 1;
    return add_kind(plan, group->animals, &group->animalCount, item, symbol->value.intValue);
  case BUILD_STMT:
    group->used = 1;
    return add_kind(plan, group->buildings, &group->buildingCount, item, symbol->value.intValue);
  case WALL_STMT:
    if (group->wall != NULL) {
      return defeat(item->line, "ya hay una muralla aqui, solo se puede poner una");
    }
    group->used = 1;
    group->wall = symbol->value.strValue;
    group->wallLine = item->line;
    return 1;
  case OUTPOST_BLOCK: {
    const Direction *direction = find_direction(symbol->value.strValue);
    for (int i = 0; i < plan->outpostCount; i++) {
      if (plan->outposts[i].direction == direction) {
        return defeat(item->line, "ya hay un barrio en esa esquina");
      }
    }
    Outpost *outpost = &plan->outposts[plan->outpostCount++];
    outpost->direction = direction;
    outpost->line = item->line;
    outpost->group.line = item->line;
    return add_items(plan, &outpost->group, item->data.block.body, table);
  }
  case OUTSKIRTS_BLOCK:
    plan->outskirts.used = 1;
    if (plan->outskirts.line == 0) plan->outskirts.line = item->line;
    return add_items(plan, &plan->outskirts, item->data.block.body, table);
  case EPOCH_BLOCK: {
    Group *epoch = &plan->epoch[symbol->value.intValue];
    if (epoch->used) plan->merged++;
    epoch->used = 1;
    if (epoch->line == 0) epoch->line = item->line;
    return add_items(plan, epoch, item->data.epochBlock.body, table);
  }
  default: break;
  }
  return 1;
}

static int add_items(Plan *plan, Group *group, const ASTNode *item, const SymbolTable *table) {
  for (; item != NULL; item = item->next) {
    if (!add_item(plan, group, item, table)) return 0;
  }
  return 1;
}

enum { ROLE_CIVIL, ROLE_HERO, ROLE_INFANTRY, ROLE_RANGED, ROLE_CAVALRY, ROLE_HEAVY };

static int unit_role(const char *game) {
  if (strstr(game, "Citizen") || strcmp(game, "Priest") == 0 || strcmp(game, "Prophet") == 0) {
    return ROLE_CIVIL;
  }
  if (game[0] == 'h') return ROLE_HERO;
  if (strncmp(game, "Cav", 3) == 0 || strstr(game, "Cavalry") != NULL) return ROLE_CAVALRY;
  if (strncmp(game, "Arch", 4) == 0) return ROLE_RANGED;
  if (strncmp(game, "Inf", 3) == 0) return ROLE_INFANTRY;
  return ROLE_HEAVY;
}

/* Por donde va llenando la ciudad. Hay dos puertas (0 = norte, 1 = sur) y el
   ejercito se reparte entre las dos, una unidad a cada una. */
typedef struct {
  int civil;
  int heroes;
  int next;
  int cavalry[2];
  double rowY[2];
  double rowX[2];
  int lastRole[2];
  int building;
  int defense;
} Cursor;

static Cursor new_cursor(void) {
  Cursor at = {0, 0, 0, {0, 0}, {FRONT_ROW, FRONT_ROW}, {-6, -6}, {-1, -1}, 0, 0};
  return at;
}

static void put(FILE *map, const char *game, double x, double y) {
  if (map != NULL) {
    fprintf(map, "PlaceUnit\t\t\t\t(%s,\t\t%.1f,\t%.1f,\t\t180)\r\n", game, x, y);
  }
}

/* Aldeanos trabajando alrededor del capitolio: un anillo pegado y luego
   huecos entre los edificios. */
static void civil_spot(int k, double *x, double *y) {
  const double pi = 3.14159265358979;
  double radius, angle;
  if (k < 12) {
    radius = 3.5;
    angle = k * 30.0;
  } else if (k < 20) {
    radius = 8.5;
    angle = 22.5 + (k - 12) * 45.0;
  } else {
    static const double far[] = {22.5, 157.5, 202.5, 337.5};
    radius = 13.0;
    angle = far[k - 20];
  }
  *x = radius * cos(angle * pi / 180.0);
  *y = radius * sin(angle * pi / 180.0);
}

/* Pone una unidad en su puesto segun lo que es. Devuelve 0 si ya no cabe. */
static int place_unit(FILE *map, Cursor *at, const char *game) {
  int role = unit_role(game);
  double x, y;
  int gate;
  if (role == ROLE_CIVIL) {
    if (at->civil >= CIVIL_SPOTS) return 0;
    civil_spot(at->civil++, &x, &y);
    put(map, game, x, y);
    return 1;
  }
  if (role == ROLE_HERO) {
    /* entre la infanteria y la caballeria, uno en cada puerta */
    int k = at->heroes++;
    gate = k % 2;
    y = FRONT_ROW - (k / 4) * ROW_GAP;
    if (y < LAST_ROW) return 0;
    x = ((k / 2) % 2) ? 7.5 : -7.5;
  } else if (role == ROLE_CAVALRY) {
    /* en los flancos, a los dos lados de la infanteria */
    gate = at->next++ % 2;
    int n = at->cavalry[gate]++;
    int m = n / 2;
    y = FRONT_ROW - (m / 4) * ROW_GAP;
    if (y < LAST_ROW) return 0;
    x = (n % 2 ? 1 : -1) * (9 + m % 4);
  } else {
    /* infanteria al frente, despues arqueros y atras tanques y asedio; cada
       tipo empieza su propia fila */
    gate = at->next++ % 2;
    double step = role == ROLE_HEAVY ? 1.5 : 1.0;
    if ((at->lastRole[gate] != -1 && at->lastRole[gate] != role && at->rowX[gate] > -6) ||
        at->rowX[gate] > 6.01) {
      at->rowY[gate] -= ROW_GAP;
      at->rowX[gate] = -6;
    }
    if (at->rowY[gate] < LAST_ROW) return 0;
    x = at->rowX[gate];
    y = at->rowY[gate];
    at->rowX[gate] += step;
    at->lastRole[gate] = role;
  }
  put(map, game, x, gate == 0 ? y : -y);
  return 1;
}

static int place_building(FILE *map, Cursor *at, const char *word) {
  const double *spot;
  int defensive = strcmp(word, "torre") == 0 || strcmp(word, "antiaerea") == 0;
  if (defensive && at->defense < DEFENSE_SPOTS) {
    spot = defense_spots[at->defense++];
  } else if (at->building < BUILDING_SPOTS) {
    spot = building_spots[at->building++];
  } else {
    return 0;
  }
  put(map, game_building_name(word), spot[0], spot[1]);
  return 1;
}

/* Acomoda las unidades y edificios de un grupo. Con map == NULL solo revisa
   que todo quepa, sin escribir nada. */
static int layout_group(FILE *map, const Group *group, Cursor *at) {
  /* primero los aldeanos y heroes, despues el frente: infanteria, arqueros,
     caballeria y al final tanques y asedio, sin importar el orden del programa */
  for (int role = ROLE_CIVIL; role <= ROLE_HEAVY; role++)
  for (int i = 0; i < group->unitCount; i++) {
    const char *game = game_unit_name(group->units[i].word);
    if (unit_role(game) != role) continue;
    for (long k = 0; k < group->units[i].amount; k++) {
      if (!place_unit(map, at, game)) {
        fprintf(stderr, "DERROTA en la linea %d: ya no caben mas %s en la ciudad, hay demasiadas "
                        "unidades de ese tipo de puesto\n", group->units[i].line, group->units[i].word);
        return 0;
      }
    }
  }
  for (int i = 0; i < group->buildingCount; i++) {
    for (long k = 0; k < group->buildings[i].amount; k++) {
      if (!place_building(map, at, group->buildings[i].word)) {
        fprintf(stderr, "DERROTA en la linea %d: ya no caben mas edificios en la ciudad (hay %d lugares "
                        "y %d para torres)\n", group->buildings[i].line, BUILDING_SPOTS, DEFENSE_SPOTS);
        return 0;
      }
    }
  }
  return 1;
}

/* Acomoda un barrio en su esquina: edificios al fondo y la gente delante.
   Con map == NULL solo revisa que quepa. */
static int layout_outpost(FILE *map, const Outpost *outpost) {
  double sx = outpost->direction->x, sy = outpost->direction->y;
  const Group *group = &outpost->group;
  int spot = 0, unit = 0;
  for (int i = 0; i < group->buildingCount; i++) {
    for (long k = 0; k < group->buildings[i].amount; k++) {
      if (spot >= OUTPOST_SPOTS) {
        fprintf(stderr, "DERROTA en la linea %d: en un barrio caben %d edificios\n",
                group->buildings[i].line, OUTPOST_SPOTS);
        return 0;
      }
      put(map, game_building_name(group->buildings[i].word), sx * outpost_spots[spot][0],
          sy * outpost_spots[spot][1]);
      spot++;
    }
  }
  for (int role = ROLE_CIVIL; role <= ROLE_HEAVY; role++)
  for (int i = 0; i < group->unitCount; i++) {
    const char *game = game_unit_name(group->units[i].word);
    if (unit_role(game) != role) continue;
    for (long k = 0; k < group->units[i].amount; k++) {
      if (unit >= OUTPOST_UNITS) {
        fprintf(stderr, "DERROTA en la linea %d: en un barrio caben %d unidades\n",
                group->units[i].line, OUTPOST_UNITS);
        return 0;
      }
      put(map, game, sx * outpost_units[unit][0], sy * outpost_units[unit][1]);
      unit++;
    }
  }
  return 1;
}

static int check_limits(const Group *group) {
  for (int i = 0; i < group->animalCount; i++) {
    if (group->animals[i].amount > MAX_ANIMALS_PER_KIND) {
      fprintf(stderr, "DERROTA en la linea %d: no caben mas de %d animales de tipo %s por jugador (pediste %ld)\n",
              group->animals[i].line, MAX_ANIMALS_PER_KIND, group->animals[i].word,
              group->animals[i].amount);
      return 0;
    }
  }
  for (int i = 0; i < group->buildingCount; i++) {
    if (group->buildings[i].amount > MAX_BUILDINGS_PER_KIND) {
      fprintf(stderr, "DERROTA en la linea %d: no caben mas de %d edificios de tipo %s por jugador (pediste %ld)\n",
              group->buildings[i].line, MAX_BUILDINGS_PER_KIND, group->buildings[i].word,
              group->buildings[i].amount);
      return 0;
    }
  }
  for (int i = 0; i < group->unitCount; i++) {
    if (is_hero(group->units[i].word) && group->units[i].amount > 1) {
      fprintf(stderr, "DERROTA en la linea %d: %s es un heroe y solo hay uno (pediste %ld)\n",
              group->units[i].line, group->units[i].word, group->units[i].amount);
      return 0;
    }
    if (group->units[i].amount > MAX_UNITS_PER_KIND) {
      fprintf(stderr, "DERROTA en la linea %d: no caben mas de %d %s por jugador (pediste %ld)\n",
              group->units[i].line, MAX_UNITS_PER_KIND, group->units[i].word,
              group->units[i].amount);
      return 0;
    }
  }
  for (int i = 0; i < group->treasureCount; i++) {
    if (group->treasures[i].amount > MAX_TREASURE_PER_KIND) {
      fprintf(stderr, "DERROTA en la linea %d: no caben mas de %d minas de %s por jugador (pediste %ld)\n",
              group->treasures[i].line, MAX_TREASURE_PER_KIND, group->treasures[i].word,
              group->treasures[i].amount);
      return 0;
    }
  }
  return 1;
}

static int build_plan(const ASTNode *program, const SymbolTable *table, Plan *plan) {
  memset(plan, 0, sizeof *plan);
  plan->size = "mediano";
  plan->terrain = "pradera";
  for (const ASTNode *node = program; node != NULL; node = node->next) {
    if (node->type != WORLD_DECL && node->type != EMPIRE_DECL) continue;
    if (node->type == WORLD_DECL) plan->name = node->data.block.identifier;
    if (!add_items(plan, &plan->common, node->data.block.body, table)) return 0;
  }
  if (!check_limits(&plan->common)) return 0;
  Cursor city = new_cursor();
  if (!layout_group(NULL, &plan->common, &city)) return 0;
  if (!check_limits(&plan->outskirts)) return 0;
  for (int i = 0; i < plan->outpostCount; i++) {
    const Group *group = &plan->outposts[i].group;
    if (!check_limits(group) || !layout_outpost(NULL, &plan->outposts[i])) return 0;
    for (int u = 0; u < group->unitCount; u++) {
      if (!is_hero(group->units[u].word)) continue;
      for (int j = 0; j < plan->common.unitCount; j++) {
        if (strcmp(plan->common.units[j].word, group->units[u].word) == 0) {
          fprintf(stderr, "DERROTA en la linea %d: %s ya esta en el imperio (linea %d) y es un heroe, "
                          "no puede estar tambien en el barrio\n",
                  group->units[u].line, group->units[u].word, plan->common.units[j].line);
          return 0;
        }
      }
    }
  }
  for (int e = 1; e <= 14; e++) {
    if (!check_limits(&plan->epoch[e])) return 0;
    Cursor epochCity = city;
    if (!layout_group(NULL, &plan->epoch[e], &epochCity)) return 0;
    for (int i = 0; i < plan->epoch[e].unitCount; i++) {
      const Kind *unit = &plan->epoch[e].units[i];
      if (!is_hero(unit->word)) continue;
      for (int j = 0; j < plan->common.unitCount; j++) {
        if (strcmp(plan->common.units[j].word, unit->word) == 0) {
          fprintf(stderr, "DERROTA en la linea %d: %s ya esta en el imperio (linea %d) y es un heroe, "
                          "no puede salir otra vez en la epoca %d\n",
                  unit->line, unit->word, plan->common.units[j].line, e);
          return 0;
        }
      }
    }
    if (plan->epoch[e].wall != NULL && plan->common.wall != NULL) {
      fprintf(stderr, "DERROTA en la linea %d: el imperio ya tiene muralla (linea %d), no se puede poner "
                      "otra en la epoca %d\n", plan->epoch[e].wallLine, plan->common.wallLine, e);
      return 0;
    }
  }
  return 1;
}

static const char *maps_folder(void) {
  static char path[1024];
  const char *custom = getenv("EE_MAPAS");
  if (custom != NULL && custom[0] != '\0') return custom;
  const char *home = getenv("HOME");
  snprintf(path, sizeof path,
           "%s/.wine/drive_c/Program Files (x86)/Empire Earth/Empire Earth/Data/Random Map Scripts",
           home ? home : ".");
  return path;
}

static int valid_file_name(const char *name) {
  if (name[0] == '\0' || name[0] == ' ') return 0;
  for (const char *c = name; *c; c++) {
    if (!isalnum((unsigned char)*c) && *c != ' ' && *c != '-' && *c != '_') return 0;
  }
  for (const Word *map = maps; map->word != NULL; map++) {
    if (strcasecmp(map->game, name) == 0) return 0;
  }
  return 1;
}

/* Muralla cuadrada alrededor del capitolio. El juego ignora el giro de las
   piezas, asi que van cada media casilla para que se vean unidas (probado en el
   juego). Arriba y abajo hay una puerta en el centro. */
static void write_wall(FILE *map, const char *word) {
  const char *kind = game_wall_name(word);
  const int r = WALL_RADIUS;
  for (int side = -1; side <= 1; side += 2) {
    fprintf(map, "PlaceUnit\t\t\t\t(bGate-%s,\t\t0.0,\t%.1f,\t\t180)\r\n", kind, (double)side * r);
  }
  for (int half = -2 * r; half <= 2 * r; half++) {
    for (int side = -1; side <= 1; side += 2) {
      if (half < -3 || half > 3) {
        fprintf(map, "PlaceUnit\t\t\t\t(bWall-%s,\t\t%.1f,\t%.1f,\t\t180)\r\n", kind, half / 2.0,
                (double)side * r);
      }
      if (half > -2 * r && half < 2 * r) {
        fprintf(map, "PlaceUnit\t\t\t\t(bWall-%s,\t\t%.1f,\t%.1f,\t\t180)\r\n", kind,
                (double)side * r, half / 2.0);
      }
    }
  }
}

static void write_group(FILE *map, const Group *group, Cursor at) {
  layout_group(map, group, &at);
  for (int i = 0; i < group->treasureCount; i++) {
    const char *game = game_resource_name(group->treasures[i].word);
    for (long k = 0; k < group->treasures[i].amount; k++) {
      fprintf(map, "PlaceResourceInRing (%s, 6, 8)\r\n", game);
    }
  }
  if (group->wall != NULL) write_wall(map, group->wall);
  for (int i = 0; i < group->animalCount; i++) {
    const Animal *a = find_animal(group->animals[i].word);
    for (long k = 0; k < group->animals[i].amount; k++) {
      fprintf(map, "PlaceWorldUnitInRing (%s, %s)\r\n", a->game, a->wild ? "14, 18" : "9, 12");
    }
  }
}

/* Si la linea del mapa base empieza con una de las palabras del ajuste,
   devuelve el valor nuevo que va en esa linea. */
static const char *setting_value(const Setting *setting, const char *line) {
  size_t keyLength = strcspn(line, " \t");
  for (int i = 0; i < 3 && setting->key[i] != NULL; i++) {
    if (strlen(setting->key[i]) == keyLength && strncmp(line, setting->key[i], keyLength) == 0) {
      return setting->value[i];
    }
  }
  return NULL;
}

static int write_map(const Plan *plan, const char *source_path, const char *folder, char *out,
                     size_t out_size) {
  char base_path[1200];
  snprintf(base_path, sizeof base_path, "%s/%s.rmv", folder, game_map_name(plan->terrain));
  FILE *base = fopen(base_path, "r");
  if (base == NULL) {
    fprintf(stderr, "DERROTA: no encontre el mapa base '%s'\n", base_path);
    fprintf(stderr, "         revisa que el juego este instalado o pon la carpeta en EE_MAPAS\n");
    return 0;
  }
  snprintf(out, out_size, "%s/%s.rmv", folder, plan->name);
  FILE *map = fopen(out, "w");
  if (map == NULL) {
    fclose(base);
    fprintf(stderr, "DERROTA: no se pudo crear '%s'\n", out);
    return 0;
  }

  char line[1024];
  while (fgets(line, sizeof line, base) != NULL) {
    if (strncmp(line, "StringTableID", 13) == 0) continue;
    const char *changed = NULL;
    if (plan->relief != NULL) changed = setting_value(find_setting(reliefs, plan->relief), line);
    if (changed == NULL && plan->forests != NULL) {
      changed = setting_value(find_setting(forests, plan->forests), line);
    }
    if (changed != NULL) {
      size_t keyLength = strcspn(line, " \t");
      fprintf(map, "%.*s\t\t\t\t%s\r\n", (int)keyLength, line, changed);
      continue;
    }
    if (plan->climate != NULL && strncmp(line, "#include \"Common\\Map Climate\"", 29) == 0) {
      fprintf(map, "#define\t\t(MAP_CLIMATE_RMV,1)\r\n");
      fprintf(map, "#define\t\t(%s,\t1)\r\n", game_climate_name(plan->climate));
    }
    if (plan->hasWater && strncmp(line, "PercentLand", 11) == 0) {
      fprintf(map, "PercentLand\t\t\t\t\t\t%.2f\r\n", 1.0 - plan->water / 10.0);
      continue;
    }
    fputs(line, map);
  }
  fclose(base);

  const char *file = strrchr(source_path, '/');
  fprintf(map, "\r\n// Generado por el compilador Empire Earth desde %s\r\n",
          file ? file + 1 : source_path);
  fprintf(map, "// Mundo \"%s\": terreno %s, tamano %s\r\n\r\n", plan->name, plan->terrain,
          plan->size);
  Cursor after = new_cursor();
  layout_group(NULL, &plan->common, &after);
  write_group(map, &plan->common, new_cursor());
  for (int i = 0; i < plan->outpostCount; i++) {
    fprintf(map, "\r\n// Barrio %s\r\n", plan->outposts[i].direction->word);
    layout_outpost(map, &plan->outposts[i]);
  }
  if (plan->outskirts.used) {
    /* lejos, como hacen los mapas del juego con el oro (35-40) y los tigres (33-35) */
    fprintf(map, "\r\n// Afueras\r\n");
    for (int i = 0; i < plan->outskirts.treasureCount; i++) {
      for (long k = 0; k < plan->outskirts.treasures[i].amount; k++) {
        fprintf(map, "PlaceResourceInRing (%s, 25, 40)\r\n",
                game_resource_name(plan->outskirts.treasures[i].word));
      }
    }
    for (int i = 0; i < plan->outskirts.animalCount; i++) {
      for (long k = 0; k < plan->outskirts.animals[i].amount; k++) {
        fprintf(map, "PlaceWorldUnitInRing (%s, 25, 40)\r\n",
                game_animal_name(plan->outskirts.animals[i].word));
      }
    }
  }
  int first = 1;
  for (int e = 14; e >= 1; e--) {
    if (!plan->epoch[e].used) continue;
    fprintf(map, "\r\n%s\tIs%sEpoch\r\n", first ? "#if" : "#elif", epochs[e]);
    write_group(map, &plan->epoch[e], after);
    first = 0;
  }
  if (!first) fprintf(map, "#endif\r\n");
  fclose(map);
  return 1;
}

static void print_group(const Group *group, const char *where) {
  if (group->unitCount == 0 && group->treasureCount == 0 && group->animalCount == 0 &&
      group->buildingCount == 0 && group->wall == NULL) {
    printf("    (nada extra)\n");
  }
  for (int i = 0; i < group->unitCount; i++) {
    printf("    %ld %s\n", group->units[i].amount, group->units[i].word);
  }
  for (int i = 0; i < group->treasureCount; i++) {
    printf("    %ld mina(s) de %s\n", group->treasures[i].amount, group->treasures[i].word);
  }
  for (int i = 0; i < group->buildingCount; i++) {
    printf("    %ld edificio %s\n", group->buildings[i].amount, group->buildings[i].word);
  }
  if (group->wall != NULL) {
    printf("    muralla %s alrededor de la ciudad, con 2 puertas\n", group->wall);
  }
  for (int i = 0; i < group->animalCount; i++) {
    const Animal *a = find_animal(group->animals[i].word);
    printf("    %ld %s %s (%s)\n", group->animals[i].amount, a->word, where,
           a->wild ? "salvaje, ataca" : "para cazar");
  }
}

int generate_map(const ASTNode *program, const SymbolTable *table, const char *source_path) {
  Plan plan;
  if (!build_plan(program, table, &plan)) return 0;
  if (!valid_file_name(plan.name)) {
    fprintf(stderr, "DERROTA: el mundo \"%s\" necesita otro nombre (solo letras, numeros, espacios, "
                    "- y _, y que no sea el de un mapa del juego)\n", plan.name);
    return 0;
  }
  char out[1300];
  if (!write_map(&plan, source_path, maps_folder(), out, sizeof out)) return 0;

  printf("VICTORIA: el mundo \"%s\" se compilo sin errores.\n", plan.name);
  printf("  Mapa base:  %s (terreno %s)", game_map_name(plan.terrain), plan.terrain);
  if (plan.hasWater) printf(", agua %ld de 10", plan.water);
  if (plan.climate) printf(", clima %s", plan.climate);
  if (plan.relief) printf(", relieve %s", plan.relief);
  if (plan.forests) printf(", bosques %s", plan.forests);
  printf("\n  Tamano:     escoger %s en el menu de la partida\n", game_size_name(plan.size));
  printf("  Cada jugador empieza con lo normal del mapa, y ademas:\n");
  print_group(&plan.common, "cerca");
  for (int i = 0; i < plan.outpostCount; i++) {
    printf("  Barrio %s (esquina de la ciudad, dentro de la muralla):\n",
           plan.outposts[i].direction->word);
    print_group(&plan.outposts[i].group, "cerca");
  }
  if (plan.outskirts.used) {
    printf("  Afueras (entre 25 y 40 casillas, fuera de la ciudad):\n");
    print_group(&plan.outskirts, "lejos");
  }
  for (int e = 1; e <= 14; e++) {
    if (!plan.epoch[e].used) continue;
    printf("  Si la partida empieza en la epoca %d (%s), tambien:\n", e, epoch_names[e]);
    print_group(&plan.epoch[e], "cerca");
  }
  if (plan.merged > 0) {
    printf("  Optimizacion: se juntaron %d instruccion(es) repetida(s)\n", plan.merged);
  }
  printf("  Archivo creado: %s\n", out);
  printf("  Para jugarlo: Empire Earth > Un jugador > Mapa aleatorio > tipo de mapa \"%s\"\n",
         plan.name);
  return 1;
}
