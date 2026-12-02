#include "codegen.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#define MAX_UNITS_PER_KIND 50
#define MAX_TREASURE_PER_KIND 20
#define MAX_KINDS 16
#define MAX_ANIMALS_PER_KIND 10
#define MAX_BUILDINGS_PER_KIND 5

typedef struct {
  const char *word;
  const char *game;
} Word;

static const Word units[] = {
    {"ciudadano", "Citizen"},          {"ciudadana", "FemaleCitizen"},
    {"garrotero", "Inf01-Clubman"},    {"mosquetero", "Inf08-Musketeer"},
    {"elefante", "Cav04-WarElephant"}, {"panzer", "Tank11Panzer"},
    {"tanque", "Tank12M1A1"},          {"zeus", "MechZeus"},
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

/* Lugares para los edificios, en casillas desde el capitolio. Las unidades
   van del lado de x negativa, asi que los edificios van del otro lado. */
static const double building_spots[][2] = {
    {6, -4}, {6, 1},   {6, 6},   {1, 6},   {-4, 6},  {11, -4}, {11, 1}, {11, 6},
    {6, 11}, {1, 11},  {-4, 11}, {11, 11}, {-9, 6},  {-9, 11}, {16, -4}, {16, 1},
};
#define BUILDING_SPOTS ((int)(sizeof building_spots / sizeof building_spots[0]))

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

static const char *epoch_names[15] = {
    NULL,          "Prehistoria", "Edad de Piedra", "Edad del Cobre", "Edad del Bronce",
    "Edad Oscura", "Edad Media",  "Renacimiento",   "Imperial",       "Industrial",
    "Primera Guerra Mundial", "Segunda Guerra Mundial", "Moderna", "Digital", "Nano",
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

static const char *join(const Word *list, char *buffer, size_t size) {
  size_t used = 0;
  buffer[0] = '\0';
  for (; list->word != NULL && used < size; list++) {
    used += snprintf(buffer + used, size - used, "%s%s", used ? ", " : "", list->word);
  }
  return buffer;
}

const char *valid_words(const char *setting) {
  static char buffer[512];
  if (strcmp(setting, "fieras") == 0) {
    size_t used = 0;
    buffer[0] = '\0';
    for (const Animal *a = animals; a->word != NULL; a++) {
      used += snprintf(buffer + used, sizeof buffer - used, "%s%s", used ? ", " : "", a->word);
    }
    return buffer;
  }
  if (strcmp(setting, "construir") == 0) return join(buildings, buffer, sizeof buffer);
  if (strcmp(setting, "clima") == 0) return join(climates, buffer, sizeof buffer);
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
  int used;
  int line;
} Group;

typedef struct {
  const char *name;
  const char *size;
  const char *terrain;
  const char *climate;
  long water;
  int hasWater;
  Group common;
  Group epoch[15];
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
  case ANIMAL_STMT:
    group->used = 1;
    return add_kind(plan, group->animals, &group->animalCount, item, symbol->value.intValue);
  case BUILD_STMT:
    group->used = 1;
    return add_kind(plan, group->buildings, &group->buildingCount, item, symbol->value.intValue);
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

static int count_buildings(const Group *group) {
  int total = 0;
  for (int i = 0; i < group->buildingCount; i++) total += group->buildings[i].amount;
  return total;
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
  int normal = count_buildings(&plan->common);
  for (int e = 1; e <= 14; e++) {
    if (!check_limits(&plan->epoch[e])) return 0;
    int epochNormal = count_buildings(&plan->epoch[e]);
    if (normal + epochNormal > BUILDING_SPOTS) {
      fprintf(stderr, "DERROTA en la linea %d: en la epoca %d no caben mas de %d edificios alrededor del "
                      "capitolio (pediste %d)\n", plan->epoch[e].line, e, BUILDING_SPOTS,
              normal + epochNormal);
      return 0;
    }
  }
  if (normal > BUILDING_SPOTS) {
    fprintf(stderr, "DERROTA: no caben mas de %d edificios alrededor del capitolio (pediste %d)\n",
            BUILDING_SPOTS, normal);
    return 0;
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

typedef struct {
  double x;
  int building;
} Cursor;

static Cursor write_group(FILE *map, const Group *group, Cursor at) {
  double x = at.x;
  for (int i = 0; i < group->unitCount; i++) {
    const char *game = game_unit_name(group->units[i].word);
    double step = strstr(game, "Citizen") ? 0.5 : 1.0;
    for (long k = 0; k < group->units[i].amount; k++) {
      if (k > 0 && k % 5 == 0) x -= 1.0;
      fprintf(map, "PlaceUnit\t\t\t\t(%s,\t\t%.1f,\t%.1f,\t\t180)\r\n", game, x,
              -3 + (k % 5) * step);
    }
    if (group->units[i].amount > 0) x -= step + 0.5;
  }
  for (int i = 0; i < group->treasureCount; i++) {
    const char *game = game_resource_name(group->treasures[i].word);
    for (long k = 0; k < group->treasures[i].amount; k++) {
      fprintf(map, "PlaceResourceInRing (%s, 6, 8)\r\n", game);
    }
  }
  for (int i = 0; i < group->buildingCount; i++) {
    const char *game = game_building_name(group->buildings[i].word);
    for (long k = 0; k < group->buildings[i].amount; k++) {
      const double *spot = building_spots[at.building++];
      fprintf(map, "PlaceUnit\t\t\t\t(%s,\t\t%.1f,\t%.1f,\t\t180)\r\n", game, spot[0],
              spot[1]);
    }
  }
  for (int i = 0; i < group->animalCount; i++) {
    const Animal *a = find_animal(group->animals[i].word);
    for (long k = 0; k < group->animals[i].amount; k++) {
      fprintf(map, "PlaceWorldUnitInRing (%s, %s)\r\n", a->game, a->wild ? "14, 18" : "9, 12");
    }
  }
  at.x = x;
  return at;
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
  Cursor start = {-3, 0};
  Cursor after = write_group(map, &plan->common, start);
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

static void print_group(const Group *group) {
  if (group->unitCount == 0 && group->treasureCount == 0 && group->animalCount == 0 &&
      group->buildingCount == 0) {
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
  for (int i = 0; i < group->animalCount; i++) {
    const Animal *a = find_animal(group->animals[i].word);
    printf("    %ld %s cerca (%s)\n", group->animals[i].amount, a->word,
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
  printf("\n  Tamano:     escoger %s en el menu de la partida\n", game_size_name(plan.size));
  printf("  Cada jugador empieza con lo normal del mapa, y ademas:\n");
  print_group(&plan.common);
  for (int e = 1; e <= 14; e++) {
    if (!plan.epoch[e].used) continue;
    printf("  Si la partida empieza en la epoca %d (%s), tambien:\n", e, epoch_names[e]);
    print_group(&plan.epoch[e]);
  }
  if (plan.merged > 0) {
    printf("  Optimizacion: se juntaron %d instruccion(es) repetida(s)\n", plan.merged);
  }
  printf("  Archivo creado: %s\n", out);
  printf("  Para jugarlo: Empire Earth > Un jugador > Mapa aleatorio > tipo de mapa \"%s\"\n",
         plan.name);
  return 1;
}
