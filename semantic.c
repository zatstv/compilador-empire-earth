#include "semantic.h"

#include "codegen.h"
#include "string_utils.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

static int errors;
static const FunctionDeclaration *current_function;

static void defeat(int line, const char *format, ...) {
  va_list args;
  va_start(args, format);
  fprintf(stderr, "DERROTA en la linea %d: ", line);
  vfprintf(stderr, format, args);
  fprintf(stderr, "\n");
  va_end(args);
  errors++;
}

/* Cuantas letras hay que cambiar, quitar o poner para pasar de a a b. */
static size_t edit_distance(const char *a, const char *b) {
  size_t lengthB = strlen(b);
  size_t row[64];
  if (lengthB >= 64) return 99;
  for (size_t j = 0; j <= lengthB; j++) row[j] = j;
  for (size_t i = 1; a[i - 1] != '\0'; i++) {
    size_t diagonal = row[0];
    row[0] = i;
    for (size_t j = 1; j <= lengthB; j++) {
      size_t above = row[j];
      size_t cost = a[i - 1] == b[j - 1] ? 0 : 1;
      size_t best = diagonal + cost;
      if (row[j] + 1 < best) best = row[j] + 1;
      if (row[j - 1] + 1 < best) best = row[j - 1] + 1;
      row[j] = best;
      diagonal = above;
    }
  }
  return row[lengthB];
}

/* Busca en la lista "a, b, c" la palabra mas parecida (a 2 letras o menos). */
static const char *closest_word(const char *list, const char *word) {
  static char best[64];
  size_t bestDistance = 3;
  best[0] = '\0';
  while (*list != '\0') {
    size_t length = strcspn(list, ",");
    char candidate[64];
    if (length < sizeof candidate) {
      memcpy(candidate, list, length);
      candidate[length] = '\0';
      size_t distance = edit_distance(word, candidate);
      if (distance < bestDistance && distance < strlen(candidate)) {
        bestDistance = distance;
        strcpy(best, candidate);
      }
    }
    list += length;
    while (*list == ',' || *list == ' ') list++;
  }
  return best[0] ? best : NULL;
}

static const char *article(DataType type) {
  return (type == TYPE_EPOCA || type == TYPE_MORAL) ? "una" : "un";
}

static ValueKind kind_of_type(DataType type) {
  switch (type) {
  case TYPE_RECURSO:
  case TYPE_EPOCA:
  case TYPE_MORAL: return VALUE_INT;
  case TYPE_HEROE: return VALUE_TEXT;
  case TYPE_ALIADO: return VALUE_BOOL;
  case TYPE_RECURSO_ARRAY:
  case TYPE_EPOCA_ARRAY:
  case TYPE_MORAL_ARRAY:
  case TYPE_HEROE_ARRAY:
  case TYPE_ALIADO_ARRAY: return VALUE_ARRAY;
  case TYPE_NADA:
  case TYPE_UNKNOWN: return VALUE_NONE;
  }
  return VALUE_NONE;
}

static const char *kind_description(ValueKind kind) {
  switch (kind) {
  case VALUE_INT: return "numeros enteros";
  case VALUE_FLOAT: return "decimales";
  case VALUE_TEXT: return "texto";
  case VALUE_BOOL: return "paz ni guerra";
  case VALUE_ARRAY: return "listas";
  case VALUE_NONE: return "ese valor";
  }
  return "ese valor";
}

static int accepts(DataType target, ValueKind kind) {
  switch (target) {
  case TYPE_RECURSO:
  case TYPE_EPOCA:
  case TYPE_MORAL: return kind == VALUE_INT;
  case TYPE_HEROE: return kind == VALUE_TEXT;
  case TYPE_ALIADO: return kind == VALUE_BOOL;
  case TYPE_RECURSO_ARRAY:
  case TYPE_EPOCA_ARRAY:
  case TYPE_MORAL_ARRAY:
  case TYPE_HEROE_ARRAY:
  case TYPE_ALIADO_ARRAY: return kind == VALUE_ARRAY;
  case TYPE_NADA:
  case TYPE_UNKNOWN: return 0;
  }
  return 0;
}

static ValueKind check_expression(ASTNode *expr, SymbolTable *table);

static void check_range(DataType target, const ASTNode *value) {
  if (target == TYPE_EPOCA && value->type == INT_LITERAL &&
      (value->data.intValue < 1 || value->data.intValue > 14)) {
    defeat(value->line, "solo existen 14 epocas (se puso %ld)", value->data.intValue);
  }

  if (target == TYPE_MORAL && value->type == INT_LITERAL &&
      (value->data.intValue < 0 || value->data.intValue > 5)) {
    defeat(value->line, "la moral solo va de 0 a 5 (se puso %ld)", value->data.intValue);
  }
}

static DataType list_type(const ASTNode *expr, SymbolTable *table) {
  const char *name = expr->type == FUNCTION_CALL ? expr->data.functionCall.identifier
                                                 : expr->data.identifier;
  const Symbol *symbol = symbol_table_lookup(table, name);
  return symbol == NULL ? TYPE_UNKNOWN : symbol->type;
}

static void check_value(DataType target, ASTNode *value, SymbolTable *table);

static void check_list_value(DataType target, ASTNode *value, SymbolTable *table) {
  DataType element = array_element_type(target);
  if (value->type == ARRAY_LITERAL) {
    value->data.arrayLiteral.elementType = element;
    value->valueKind = VALUE_ARRAY;
    for (ASTNode *item = value->data.arrayLiteral.elements; item != NULL; item = item->next) {
      check_value(element, item, table);
    }
    return;
  }

  ValueKind kind = check_expression(value, table);
  if (kind == VALUE_NONE) {
    return;
  }
  if (kind != VALUE_ARRAY) {
    defeat(value->line, "una lista %s no acepta %s", data_type_name(target),
           kind_description(kind));
    return;
  }
  DataType source = list_type(value, table);
  if (source != target) {
    defeat(value->line, "una lista %s no acepta una lista %s", data_type_name(target),
           data_type_name(source));
  }
}

static void check_value(DataType target, ASTNode *value, SymbolTable *table) {
  if (array_element_type(target) != TYPE_UNKNOWN) {
    check_list_value(target, value, table);
    return;
  }

  ValueKind kind = check_expression(value, table);
  if (kind == VALUE_NONE) {
    return;
  }

  if (!accepts(target, kind)) {
    defeat(value->line, "%s %s no acepta %s", article(target), data_type_name(target),
           kind_description(kind));
    return;
  }

  check_range(target, value);
}

static DataType check_call(ASTNode *call, SymbolTable *table) {
  const char *name = call->data.functionCall.identifier;
  const Symbol *symbol = symbol_table_lookup(table, name);
  if (symbol == NULL) {
    defeat(call->line, "la estrategia '%s' no existe (hay que crearla antes de usarla)", name);
    return TYPE_UNKNOWN;
  }
  if (symbol->kind != SYMBOL_FUNCTION) {
    defeat(call->line, "'%s' es una unidad, no una estrategia", name);
    return TYPE_UNKNOWN;
  }

  const FunctionDeclaration *function = &symbol->function->data.functionDeclaration;
  const FunctionParameter *param = function->parameters;
  ASTNode *arg = call->data.functionCall.arguments;
  int params = 0;
  int args = 0;
  for (; param != NULL; param = param->next) params++;
  for (; arg != NULL; arg = arg->next) args++;
  if (params != args) {
    defeat(call->line, "la estrategia '%s' pide %d parametro(s) y se le dieron %d", name,
           params, args);
    return function->returnType;
  }

  param = function->parameters;
  for (arg = call->data.functionCall.arguments; arg != NULL; arg = arg->next) {
    if (array_element_type(param->dataType) != TYPE_UNKNOWN) {
      check_value(param->dataType, arg, table);
      param = param->next;
      continue;
    }
    ValueKind kind = check_expression(arg, table);
    if (kind != VALUE_NONE && !accepts(param->dataType, kind)) {
      defeat(arg->line, "el parametro '%s' de '%s' es %s y no acepta %s", param->identifier,
             name, data_type_name(param->dataType), kind_description(kind));
    } else if (kind != VALUE_NONE) {
      check_range(param->dataType, arg);
    }
    param = param->next;
  }
  return function->returnType;
}

static const Symbol *find_list(int line, const char *name, SymbolTable *table) {
  const Symbol *symbol = symbol_table_lookup(table, name);
  if (symbol == NULL) {
    defeat(line, "la unidad '%s' nunca fue reclutada", name);
    return NULL;
  }
  if (array_element_type(symbol->type) == TYPE_UNKNOWN ||
      (symbol->kind != SYMBOL_UNIT && symbol->kind != SYMBOL_PARAMETER)) {
    defeat(line, "'%s' no es una lista", name);
    return NULL;
  }
  return symbol;
}

static ValueKind check_list_call(ASTNode *call, SymbolTable *table) {
  const char *method = call->data.arrayMethodCall.methodName;
  ASTNode *arguments = call->data.arrayMethodCall.arguments;
  int count = 0;
  for (const ASTNode *arg = arguments; arg != NULL; arg = arg->next) count++;

  const Symbol *list = find_list(call->line, call->data.arrayMethodCall.identifier, table);
  if (list == NULL) {
    return VALUE_NONE;
  }
  DataType element = array_element_type(list->type);
  switch (call->data.arrayMethodCall.method) {
  case ARRAY_PUSH:
    if (count != 1) {
      defeat(call->line, "agregar recibe 1 valor y se le dieron %d", count);
      return VALUE_NONE;
    }
    check_value(element, arguments, table);
    return VALUE_NONE;
  case ARRAY_POP:
  case ARRAY_LENGTH:
    if (count != 0) {
      defeat(call->line, "%s no recibe valores (se le dieron %d)", method, count);
      return VALUE_NONE;
    }
    return call->data.arrayMethodCall.method == ARRAY_POP ? kind_of_type(element) : VALUE_INT;
  case ARRAY_UNKNOWN_METHOD:
    defeat(call->line, "las listas solo tienen agregar, quitar y largo (se puso '%s')", method);
    return VALUE_NONE;
  }
  return VALUE_NONE;
}

static ValueKind check_expression(ASTNode *expr, SymbolTable *table) {
  switch (expr->type) {
  case IDENTIFIER_REF: {
    const Symbol *source = symbol_table_lookup(table, expr->data.identifier);
    if (source == NULL) {
      defeat(expr->line, "la unidad '%s' nunca fue reclutada", expr->data.identifier);
      return VALUE_NONE;
    }
    if (source->kind == SYMBOL_FUNCTION) {
      defeat(expr->line, "'%s' es una estrategia, se usa con ( )", expr->data.identifier);
      return VALUE_NONE;
    }
    if (source->kind == SYMBOL_EMPIRE) {
      defeat(expr->line, "'%s' es un imperio y no guarda ningun valor", expr->data.identifier);
      return VALUE_NONE;
    }
    expr->valueKind = kind_of_type(source->type);
    break;
  }
  case FUNCTION_CALL: {
    DataType type = check_call(expr, table);
    if (type == TYPE_NADA) {
      defeat(expr->line, "la estrategia '%s' es de tipo nada y no entrega tributo",
             expr->data.functionCall.identifier);
    }
    expr->valueKind = kind_of_type(type);
    break;
  }
  case BINARY_OP: {
    ValueKind left = check_expression(expr->data.binary.left, table);
    ValueKind right = check_expression(expr->data.binary.right, table);
    if (left == VALUE_NONE || right == VALUE_NONE) {
      return VALUE_NONE;
    }
    if (expr->data.binary.op >= OP_EQ) {
      if (left == VALUE_ARRAY || right == VALUE_ARRAY) {
        defeat(expr->line, "no se pueden comparar listas, compara sus elementos con [ ]");
        return VALUE_NONE;
      }
      if (left != right) {
        defeat(expr->line, "no se puede comparar %s con %s", value_kind_name(left),
               value_kind_name(right));
        return VALUE_NONE;
      }
      if (left != VALUE_INT && expr->data.binary.op != OP_EQ && expr->data.binary.op != OP_NE) {
        defeat(expr->line, "el %s solo se puede usar con numeros enteros",
               binary_operator_name(expr->data.binary.op));
        return VALUE_NONE;
      }
      expr->valueKind = VALUE_BOOL;
      break;
    }
    if (left != VALUE_INT || right != VALUE_INT) {
      defeat(expr->line, "el %s solo se puede hacer con numeros enteros",
             binary_operator_name(expr->data.binary.op));
      return VALUE_NONE;
    }
    expr->valueKind = VALUE_INT;
    break;
  }
  case ARRAY_LITERAL:
    defeat(expr->line, "una lista [ ] solo se puede guardar en una unidad de lista (como recurso[])");
    return VALUE_NONE;
  case ARRAY_INDEX: {
    ASTNode *index = expr->data.arrayIndex.index;
    ValueKind kind = check_expression(index, table);
    if (kind != VALUE_NONE && kind != VALUE_INT) {
      defeat(index->line, "la posicion de una lista tiene que ser un numero entero (se puso %s)",
             value_kind_name(kind));
    }
    const Symbol *list = find_list(expr->line, expr->data.arrayIndex.identifier, table);
    if (list == NULL) {
      return VALUE_NONE;
    }
    expr->valueKind = kind_of_type(array_element_type(list->type));
    break;
  }
  case ARRAY_METHOD_CALL:
    if (expr->data.arrayMethodCall.method == ARRAY_PUSH) {
      defeat(expr->line, "agregar no entrega ningun valor, se usa solo en su linea");
      return VALUE_NONE;
    }
    expr->valueKind = check_list_call(expr, table);
    break;
  default:
    break;
  }
  return expr->valueKind;
}

static int has_return(const ASTNode *body) {
  for (; body != NULL; body = body->next) {
    if (body->type == RETURN_STMT) return 1;
    if (body->type == IF_STMT && has_return(body->data.ifStatement.thenBody) &&
        has_return(body->data.ifStatement.elseBody)) {
      return 1;
    }
  }
  return 0;
}

static void check_statement(ASTNode *node, SymbolTable *table);

static void check_if_body(ASTNode *body, const char *name, SymbolTable *table) {
  const char *outer_scope = table->scopeName;
  symbol_table_enter_scope(table, name);
  for (; body != NULL; body = body->next) {
    check_statement(body, table);
  }
  symbol_table_exit_scope(table);
  table->scopeName = outer_scope;
}

static void check_if(ASTNode *node, SymbolTable *table) {
  ASTNode *condition = node->data.ifStatement.condition;
  ValueKind kind = check_expression(condition, table);
  if (kind != VALUE_NONE && kind != VALUE_BOOL) {
    defeat(condition->line, "la condicion del si tiene que dar paz o guerra (dio %s)",
           value_kind_name(kind));
  }
  check_if_body(node->data.ifStatement.thenBody, "si", table);
  check_if_body(node->data.ifStatement.elseBody, "sino", table);
}

static void check_while(ASTNode *node, SymbolTable *table) {
  ASTNode *condition = node->data.whileStatement.condition;
  ValueKind kind = check_expression(condition, table);
  if (kind != VALUE_NONE && kind != VALUE_BOOL) {
    defeat(condition->line, "la condicion del mientras tiene que dar paz o guerra (dio %s)",
           value_kind_name(kind));
  }
  check_if_body(node->data.whileStatement.body, "mientras", table);
}

static void check_function(ASTNode *node, SymbolTable *table) {
  const FunctionDeclaration *function = &node->data.functionDeclaration;
  const Symbol *existing = symbol_table_lookup_current(table, function->identifier);
  if (existing != NULL) {
    defeat(node->line, "'%s' ya existe desde la linea %d", function->identifier, existing->line);
    return;
  }
  Symbol *symbol = symbol_table_insert(table, function->identifier, function->returnType,
                                       SYMBOL_FUNCTION, node->line);
  if (symbol == NULL) {
    defeat(node->line, "no hay memoria para la estrategia '%s'", function->identifier);
    return;
  }
  symbol->function = node;
  symbol->visible = 0;

  symbol_table_enter_scope(table, function->identifier);
  for (const FunctionParameter *param = function->parameters; param != NULL;
       param = param->next) {
    const Symbol *repeated = symbol_table_lookup_current(table, param->identifier);
    if (repeated != NULL) {
      defeat(param->line, "el parametro '%s' esta repetido", param->identifier);
    } else if (symbol_table_insert(table, param->identifier, param->dataType, SYMBOL_PARAMETER,
                                   param->line) == NULL) {
      defeat(param->line, "no hay memoria para el parametro '%s'", param->identifier);
    }
  }

  current_function = function;
  for (ASTNode *statement = function->body; statement != NULL; statement = statement->next) {
    check_statement(statement, table);
  }
  current_function = NULL;

  if (function->returnType != TYPE_NADA && !has_return(function->body)) {
    defeat(node->line, "la estrategia '%s' tiene que entregar tributo de tipo %s",
           function->identifier, data_type_name(function->returnType));
  }
  symbol_table_exit_scope(table);
  symbol->visible = 1;
}

static void check_world_item(ASTNode *item, SymbolTable *table) {
  const char *name = item->data.worldItem.word;
  SymbolKind kind = SYMBOL_SETTING;
  switch (item->type) {
  case SIZE_STMT: name = "tamano"; break;
  case TERRAIN_STMT: name = "terreno"; break;
  case WATER_STMT: name = "agua"; break;
  case CLIMATE_STMT: name = "clima"; break;
  case RELIEF_STMT: name = "relieve"; break;
  case FOREST_STMT: name = "bosques"; break;
  case WALL_STMT: name = "muralla"; break;
  case POPULATE_STMT: kind = SYMBOL_POPULATE; break;
  case TREASURE_STMT: kind = SYMBOL_TREASURE; break;
  case ANIMAL_STMT: kind = SYMBOL_ANIMAL; break;
  case BUILD_STMT: kind = SYMBOL_BUILD; break;
  default: break;
  }

  const char *word = item->data.worldItem.word;
  const char *setting = NULL, *what = NULL, *valid = NULL;
  switch (item->type) {
  case SIZE_STMT: setting = "tamano"; what = "un tamano"; valid = game_size_name(word); break;
  case TERRAIN_STMT: setting = "terreno"; what = "un terreno"; valid = game_map_name(word); break;
  case CLIMATE_STMT: setting = "clima"; what = "un clima"; valid = game_climate_name(word); break;
  case RELIEF_STMT: setting = "relieve"; what = "un relieve"; valid = game_relief_name(word); break;
  case FOREST_STMT: setting = "bosques"; what = "una cantidad de bosques"; valid = game_forest_name(word); break;
  case POPULATE_STMT: setting = "poblar"; what = "una unidad"; valid = game_unit_name(word); break;
  case TREASURE_STMT: setting = "tesoro"; what = "un recurso"; valid = game_resource_name(word); break;
  case ANIMAL_STMT: setting = "fieras"; what = "un animal"; valid = game_animal_name(word); break;
  case BUILD_STMT: setting = "construir"; what = "un edificio"; valid = game_building_name(word); break;
  case WALL_STMT: setting = "muralla"; what = "una muralla"; valid = game_wall_name(word); break;
  default: break;
  }
  if (setting != NULL && valid == NULL) {
    const char *closest = closest_word(valid_words(setting), word);
    if (closest != NULL) {
      defeat(item->line, "'%s' no es %s del juego, quisiste decir '%s'?", word, what, closest);
    } else {
      defeat(item->line, "'%s' no es %s del juego (se puede: %s)", word, what, valid_words(setting));
    }
  }

  ASTNode *amount = item->data.worldItem.amount;
  if (amount != NULL) {
    check_value(TYPE_RECURSO, amount, table);
  }
  Symbol *symbol = symbol_table_insert(table, name, amount ? TYPE_RECURSO : TYPE_UNKNOWN, kind,
                                       item->line);
  if (symbol == NULL) {
    defeat(item->line, "no hay memoria para '%s'", name);
    return;
  }
  symbol->item = item;
  symbol->visible = 0;
  if (amount == NULL) {
    symbol->value.strValue = string_copy(item->data.worldItem.word);
    symbol->hasValue = 1;
  }
}

static void check_epoch_block(ASTNode *node, SymbolTable *table) {
  ASTNode *epoch = node->data.epochBlock.epoch;
  check_value(TYPE_EPOCA, epoch, table);
  Symbol *symbol = symbol_table_insert(table, "en epoca", TYPE_EPOCA, SYMBOL_SETTING, node->line);
  if (symbol == NULL) {
    defeat(node->line, "no hay memoria para el bloque de epoca");
    return;
  }
  symbol->item = node;
  symbol->visible = 0;

  const char *outer_scope = table->scopeName;
  symbol_table_enter_scope(table, "epoca");
  for (ASTNode *item = node->data.epochBlock.body; item != NULL; item = item->next) {
    check_world_item(item, table);
  }
  symbol_table_exit_scope(table);
  table->scopeName = outer_scope;
}

static void check_outpost_block(ASTNode *node, SymbolTable *table) {
  const char *direction = node->data.block.identifier;
  if (game_outpost_name(direction) == NULL) {
    const char *closest = closest_word(valid_words("barrio"), direction);
    if (closest != NULL) {
      defeat(node->line, "'%s' no es una esquina de la ciudad, quisiste decir '%s'?", direction, closest);
    } else {
      defeat(node->line, "'%s' no es una esquina de la ciudad (se puede: %s)", direction,
             valid_words("barrio"));
    }
  }
  Symbol *symbol = symbol_table_insert(table, "barrio", TYPE_UNKNOWN, SYMBOL_SETTING, node->line);
  if (symbol == NULL) {
    defeat(node->line, "no hay memoria para el barrio");
    return;
  }
  symbol->item = node;
  symbol->visible = 0;
  symbol->value.strValue = string_copy(direction);
  symbol->hasValue = 1;

  const char *outer_scope = table->scopeName;
  symbol_table_enter_scope(table, "barrio");
  for (ASTNode *item = node->data.block.body; item != NULL; item = item->next) {
    if (item->type != POPULATE_STMT && item->type != BUILD_STMT) {
      defeat(item->line, "en un barrio solo se puede poblar y construir");
    }
    check_world_item(item, table);
  }
  symbol_table_exit_scope(table);
  table->scopeName = outer_scope;
}

static void check_outskirts_block(ASTNode *node, SymbolTable *table) {
  Symbol *symbol = symbol_table_insert(table, "afueras", TYPE_UNKNOWN, SYMBOL_SETTING, node->line);
  if (symbol == NULL) {
    defeat(node->line, "no hay memoria para las afueras");
    return;
  }
  symbol->item = node;
  symbol->visible = 0;
  symbol->value.strValue = string_copy("lejos");
  symbol->hasValue = 1;

  const char *outer_scope = table->scopeName;
  symbol_table_enter_scope(table, "afueras");
  for (ASTNode *item = node->data.block.body; item != NULL; item = item->next) {
    if (item->type != TREASURE_STMT && item->type != ANIMAL_STMT) {
      defeat(item->line, "en las afueras solo se puede poner tesoro y fieras (el juego no deja "
                         "construir tan lejos del capitolio)");
    }
    check_world_item(item, table);
  }
  symbol_table_exit_scope(table);
  table->scopeName = outer_scope;
}

static void check_block(ASTNode *node, SymbolTable *table) {
  const BlockDeclaration *block = &node->data.block;
  const Symbol *existing = symbol_table_lookup_current(table, block->identifier);
  if (existing != NULL) {
    defeat(node->line, "'%s' ya existe desde la linea %d", block->identifier, existing->line);
    return;
  }
  SymbolKind kind = node->type == WORLD_DECL ? SYMBOL_WORLD : SYMBOL_EMPIRE;
  if (symbol_table_insert(table, block->identifier, TYPE_UNKNOWN, kind, node->line) == NULL) {
    defeat(node->line, "no hay memoria para '%s'", block->identifier);
    return;
  }

  symbol_table_enter_scope(table, block->identifier);
  for (ASTNode *item = block->body; item != NULL; item = item->next) {
    if (item->type == EPOCH_BLOCK) {
      check_epoch_block(item, table);
    } else if (item->type == OUTPOST_BLOCK) {
      check_outpost_block(item, table);
    } else if (item->type == OUTSKIRTS_BLOCK) {
      check_outskirts_block(item, table);
    } else {
      check_world_item(item, table);
    }
  }
  symbol_table_exit_scope(table);
}

static void check_statement(ASTNode *node, SymbolTable *table) {
  if (node->type == VAR_DECL) {
    VarDeclaration *decl = &node->data.varDeclaration;
    if (decl->init != NULL) {
      check_value(decl->dataType, decl->init, table);
    }
    const Symbol *existing = symbol_table_lookup_current(table, decl->identifier);
    if (existing != NULL) {
      defeat(node->line, "la unidad '%s' ya fue reclutada en la linea %d", decl->identifier,
             existing->line);
    } else if (symbol_table_insert(table, decl->identifier, decl->dataType, SYMBOL_UNIT,
                                   node->line) == NULL) {
      defeat(node->line, "no hay memoria para reclutar '%s'", decl->identifier);
    }
  } else if (node->type == ASSIGNMENT) {
    Assignment *assign = &node->data.assignment;
    const Symbol *target = symbol_table_lookup(table, assign->identifier);
    if (target == NULL) {
      defeat(node->line, "la unidad '%s' nunca fue reclutada", assign->identifier);
      return;
    }
    if (target->kind == SYMBOL_FUNCTION) {
      defeat(node->line, "'%s' es una estrategia y no se le puede asignar", assign->identifier);
      return;
    }
    if (target->kind == SYMBOL_EMPIRE) {
      defeat(node->line, "'%s' es un imperio y no se le puede asignar", assign->identifier);
      return;
    }
    check_value(target->type, assign->value, table);
  } else if (node->type == FUNCTION_DECL) {
    check_function(node, table);
  } else if (node->type == FUNCTION_CALL) {
    check_call(node, table);
  } else if (node->type == ARRAY_METHOD_CALL) {
    check_list_call(node, table);
  } else if (node->type == WORLD_DECL || node->type == EMPIRE_DECL) {
    check_block(node, table);
  } else if (node->type == IF_STMT) {
    check_if(node, table);
  } else if (node->type == WHILE_STMT) {
    check_while(node, table);
  } else if (node->type == RETURN_STMT) {
    ASTNode *value = node->data.returnStatement.value;
    if (current_function == NULL) {
      defeat(node->line, "tributo solo se usa dentro de una estrategia");
    } else if (value == NULL && current_function->returnType != TYPE_NADA) {
      defeat(node->line, "la estrategia '%s' tiene que entregar tributo de tipo %s",
             current_function->identifier, data_type_name(current_function->returnType));
    } else if (value != NULL && current_function->returnType == TYPE_NADA) {
      defeat(node->line, "la estrategia '%s' es de tipo nada y no entrega tributo",
             current_function->identifier);
    } else if (value != NULL) {
      check_value(current_function->returnType, value, table);
    }
  }
}

int semantic_analysis(ASTNode *program, SymbolTable *table) {
  errors = 0;
  current_function = NULL;
  const ASTNode *world = NULL;
  const ASTNode *empire = NULL;
  for (ASTNode *node = program; node != NULL; node = node->next) {
    check_statement(node, table);
    if (node->type == WORLD_DECL) {
      if (world != NULL) {
        defeat(node->line, "solo puede haber un mundo (ya hay uno en la linea %d)", world->line);
      }
      world = node;
    } else if (node->type == EMPIRE_DECL) {
      if (empire != NULL) {
        defeat(node->line, "el mapa le da lo mismo a todos los jugadores, asi que solo puede haber "
                           "un imperio (ya hay uno en la linea %d)", empire->line);
      } else {
        empire = node;
      }
    }
  }
  if (empire != NULL && world == NULL) {
    defeat(empire->line, "el imperio necesita un mundo donde vivir");
  }
  return errors;
}
