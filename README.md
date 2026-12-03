# Compilador Empire Earth

![Empire Earth](img/portada.jpg)

Proyecto final de Compiladores (IS-581). Es un compilador para un lenguaje que inventé basado en el juego Empire Earth. Las variables son "unidades" que se reclutan y cada tipo de dato es algo del juego.

Está hecho en C con Flex y Bison.

Con el lenguaje se escribe un mundo completo: el mapa, la ciudad con la que empieza cada jugador y lo que cambia según la época. El compilador lo revisa, lo ejecuta y lo convierte en un mapa `.rmv` que el juego de verdad abre en **Mapa aleatorio**. La ciudad sale armada como si la partida ya estuviera en defensa: muralla, torres, ejército en las puertas, aldeanos trabajando y barrios en las esquinas.

## Cómo correrlo

Se necesita `gcc`, `flex`, `bison` y `make`.

```
make
./compiler mundo.ee
```

Con `-t` también muestra los tokens:

```
./compiler -t mundo.ee
```

Para borrar lo compilado:

```
make clean
```

El mapa se guarda solo en `Data/Random Map Scripts` del juego (en Wine es `~/.wine/drive_c/Program Files (x86)/Empire Earth/Empire Earth/`). Si el juego está en otra carpeta, se pone en la variable `EE_MAPAS`:

```
EE_MAPAS="/otra/carpeta" ./compiler mundo.ee
```

Para jugarlo: Empire Earth › Un jugador › Mapa aleatorio › escoger el mapa por su nombre, el tamaño y la época. Con ciudades grandes (con muralla y barrios) conviene el tamaño **Gigante**; en Grande los jugadores salen muy pegados.

## El lenguaje

Todo programa empieza con `fundar_ciudad` y termina con `victoria`.

Para declarar se usa `reclutar`, y para asignar se usa `<-`:

```
fundar_ciudad
    reclutar recurso comida, madera, oro;
    reclutar epoca era <- 1;
    reclutar moral animo;
    reclutar heroe lider <- "Alejandro";
    reclutar aliado vecino;

    comida <- 200;
    madera <- 150;
    oro    <- comida;
    era    <- 5;
    animo  <- 3;
    vecino <- paz;
victoria
```

### Tipos

| Tipo | Qué guarda | Valor inicial |
|------|------------|---------------|
| recurso | números enteros (0 o más) | 0 |
| epoca | número entero del 1 al 14, como las épocas del juego | 1 |
| moral | número entero del 0 al 5, como los puntos de moral de las unidades | 0 |
| heroe | texto entre comillas | "" |
| aliado | `paz` o `guerra` (el verdadero y falso del lenguaje) | guerra |

Con los números se puede sumar, restar, multiplicar y dividir (`+ - * /`).

### Estrategias (funciones)

Una estrategia es una función. Se crea con `estrategia`, los parámetros llevan el tipo antes del nombre, y después de `:` va el tipo de lo que devuelve. Para devolver un valor se usa `tributo`. Si no devuelve nada el tipo es `nada`.

```
estrategia juntar(recurso a, recurso b): recurso {
    tributo a + b;
}

estrategia firmar_paz(heroe nombre): nada {
    lider <- nombre;
    vecino <- paz;
}

oro <- juntar(comida, madera) * 2;
firmar_paz("Carlomagno");
```

### Listas

Cualquier tipo se puede volver lista poniéndole `[]`. Las posiciones empiezan en 0.

```
reclutar recurso[] almacen <- [100, 250, 75];
reclutar heroe[] heroes <- ["Alejandro", "Carlomagno"];

almacen.agregar(500);
oro <- almacen[0];
oro <- almacen.quitar();
oro <- almacen.largo();
```

- `agregar(x)` mete un valor al final de la lista.
- `quitar()` saca el último y lo devuelve.
- `largo()` dice cuántos tiene.
- Una lista sin valor empieza vacía, y también se puede pasar a una estrategia.

### Si y mientras

```
si (oro >= 200) {
    animo <- 5;
} sino {
    animo <- 1;
}

mientras (era < 14) {
    era <- era + 1;
}
```

- La condición va entre paréntesis y tiene que dar `paz` o `guerra`.
- `<`, `>`, `<=` y `>=` solo sirven con números.
- Si un `mientras` da más de 100000 vueltas, el programa se detiene con una derrota.

## El mundo y el imperio

Con `mundo` se describe el mapa y con `imperio` lo que tiene cada jugador al empezar. Las cantidades pueden ser números, unidades, cuentas o llamadas a estrategias, así que el mapa sale de un programa que se ejecuta.

```
mundo "Gran Imperio de Hugo" {
    tamano gigante;
    terreno pradera;
    clima pasto;
    relieve normal;
    bosques normal;
    agua 0;
}

imperio todos {
    poblar ciudadano 10;
    tesoro oro 3;
    construir casa 5;
    construir torre 10;
    fieras tigre 2;

    barrio noroeste {
        construir aldea 1;
        poblar sacerdote 2;
    }

    afueras {
        tesoro oro 4;
        fieras elefante 4;
    }

    en epoca 6 {
        muralla medieval;
        poblar ricardo 1;
        poblar caballero 10;
        construir establo 1;
    }
}
```

### Lo que va en el mundo

| Palabra | Qué se puede poner |
|---|---|
| `terreno` | pradera, montanas, continente, islas, islitas, mediterraneo, torneo |
| `tamano` | diminuto, pequeno, mediano, grande, enorme, gigante |
| `agua` | de 0 (nada) a 10 (casi todo agua) |
| `clima` | pasto, nieve, desierto (si no se pone, el juego lo sortea) |
| `relieve` | plano, normal, montanoso |
| `bosques` | pocos, normal, muchos |

El `terreno` escoge el mapa del juego que se usa de base. El `tamano` se escoge en el menú de la partida, así que el compilador solo lo recuerda en el reporte.

### Lo que va en el imperio

| Palabra | Qué se puede poner |
|---|---|
| `poblar` | 46 unidades de todas las épocas: ciudadano, ciudadana, sacerdote, profeta, garrotero, lanzapiedras, lancero, macero, falange, vikingo, barbaro, piquero, espadachin, alabardero, mosquetero, granadero, ametrallador, francotirador, bazuca, lanzallamas, marine, centinela, guardian, hondero, arquero, ballestero, arquero_largo, arquero_montado, jinete, elefante, catafracto, caballero, ariete, torre_asedio, panzer, sherman, tanque, leopard, gladiador, centurion, zeus, apolo, ares, hades, minotauro, poseidon (máximo 50 de cada uno) |
| `poblar` (héroes) | gilgamesh, sargon, alejandro, anibal, cesar, carlomagno, ricardo, enrique, isabel, isabel_i, cromwell, napoleon, bismarck, rommel, molotov (solo 1 de cada uno) |
| `tesoro` | oro, hierro, piedra, bayas (máximo 20 minas de cada uno) |
| `construir` | casa, granero, granja, cuartel, arqueria, establo, asedio, templo, hospital, universidad, torre, fortaleza, aldea, fabrica_tanques, antiaerea, fabrica_cyber (máximo 10 de cada uno) |
| `fieras` | venado, cabra, caballo, jirafa, avestruz, elefante, morsa, hipopotamo para cazar; lobo y tigre salvajes (máximo 10 de cada uno) |
| `muralla` | cobre, bronce, medieval, imperial, atomica, digital |
| `barrio` | noreste, noroeste, sureste o suroeste, con `poblar` y `construir` adentro |
| `afueras` | un bloque con `tesoro` y `fieras` adentro |
| `en epoca` | un número del 1 al 14, con lo que solo sale en esa época |

- Solo hay un `mundo` y un `imperio`, porque el juego le da a todos los jugadores lo mismo del mapa.
- Si se repite un `poblar`, `tesoro`, `construir` o `fieras` del mismo tipo, se juntan en uno solo.
- Un héroe solo puede salir una vez: si está en el imperio, no puede estar también en un barrio o en un bloque de época. Lo mismo con la muralla.

### Cómo queda la ciudad

El compilador no pone las cosas al azar: las acomoda como una **ciudad en defensa**, según el papel de cada una. No importa en qué orden se escriban.

- El capitolio queda al centro y los aldeanos trabajan alrededor.
- Los edificios rodean el capitolio por todos lados (hay 24 lugares).
- Las torres y antiaéreas van en las esquinas de la muralla, junto a las puertas y a mitad de los lados (10 lugares).
- La muralla es cuadrada, a 20 casillas del capitolio, con una puerta al norte y otra al sur.
- El ejército se reparte entre las dos puertas: infantería al frente, arqueros detrás, caballería en los flancos, tanques y asedio atrás, y los héroes con sus tropas.
- Cada `barrio` llena una esquina por dentro de la muralla, con hasta 2 edificios y 15 unidades.
- Las `afueras` ponen minas y animales lejos, entre 25 y 40 casillas, por el resto del mapa.
- Los animales del imperio salen cerca para cazar, y los salvajes un poco más lejos.
- Si algo ya no cabe, el compilador da DERROTA en vez de hacer un mapa roto.

### Épocas

Lo que va dentro de `en epoca` solo sale si la partida empieza en esa época (se escoge en el menú). Así un mismo mapa da garroteros en la prehistoria y mechs zeus en la Nano Edad.

| Época | Nombre en el menú del juego | | Época | Nombre en el menú del juego |
|---|---|---|---|---|
| 1 | Edad Prehistórica | | 8 | Edad Imperial |
| 2 | Edad de Piedra | | 9 | Edad Industrial |
| 3 | Edad de Cobre | | 10 | Edad Atómica - IGM (Primera Guerra) |
| 4 | Edad de Bronce | | 11 | Edad Atómica - IIGM (Segunda Guerra) |
| 5 | Edad Oscura | | 12 | Edad Atómica - Moderna |
| 6 | Edad Media | | 13 | Edad Digital |
| 7 | Renacimiento | | 14 | Nano Edad |

- El número de la época puede ser una cuenta o una unidad de tipo `epoca`.
- Si dos bloques son de la misma época, se juntan.

| | |
|---|---|
| ![Edad de Cobre](img/edad_cobre.jpg) | ![Edad Media](img/edad_media.jpg) |
| Edad de Cobre | Edad Media |
| ![Edad Atómica - IIGM](img/segunda_guerra.jpg) | ![Nano Edad](img/era_nano.jpg) |
| Edad Atómica - IIGM | Nano Edad |

## Lo que descubrí probando en el juego

Antes de dejar cada palabra en el lenguaje la probé en el juego con mapas de prueba. Algunas cosas no se pueden, y el compilador las convierte en reglas:

| Qué | Resultado |
|---|---|
| Unidades, héroes, minas, edificios, murallas, clima, relieve, bosques y animales | Funcionan |
| Cosas distintas según la época | Funcionan en las 14 épocas |
| Maravillas (Coliseo y demás) | El juego se cae, por eso no están |
| Poner algo del jugador a más de unas 20 casillas del capitolio | El mapa sale vacío y pierdes al instante (probado a 24, 28 y 32). Por eso las afueras solo llevan minas y animales |
| Dejar el mapa sin bosques o completamente plano | El juego se cae, por eso `plano` y `pocos` usan valores que sí aguanta |
| Girar las piezas de la muralla | El juego ignora el giro, así que las piezas se ponen muy juntas para que no queden huecos |
| Tamaño del mapa | Se escoge en el menú, el archivo no lo puede cambiar |
| Algo distinto para cada jugador | No se puede: el mapa le da lo mismo a todos |

## Ejemplos

En `ejemplos/` están los 10 ejemplos de para qué sirve el lenguaje. Cada uno es un caso de uso y genera su mapa (menos el 9, que muestra cómo el compilador encuentra los errores antes de jugar):

| # | Ejemplo | Para qué sirve |
|---|---|---|
| 1 | `01_practica_defensa.ee` | Practicar aguantar ataques: muralla, torres y defensores desde el inicio |
| 2 | `02_practica_ataque.ee` | Practicar atacar sin esperar: ejército y asedio listos |
| 3 | `03_torneo_parejo.ee` | Un torneo o LAN donde todos empiezan igual |
| 4 | `04_partida_rapida.ee` | Saltarse la parte lenta con más aldeanos y minas |
| 5 | `05_mapa_por_epocas.ee` | Un solo mapa que da cosas distintas según la época |
| 6 | `06_invierno_en_las_montanas.ee` | Un mapa temático: nieve, montañas y animales de frío |
| 7 | `07_reino_de_heroes.ee` | Jugar con los héroes famosos y la muralla de cada época |
| 8 | `08_mapa_calculado.ee` | Repartir los recursos con un programa (listas, ciclos y estrategias) |
| 9 | `09_revisar_antes_de_jugar.ee` | Encontrar los errores de un mapa antes de abrir el juego |
| 10 | `10_gran_imperio.ee` | Todo junto: ciudad en defensa, barrios, afueras y las 14 épocas |

En `ejemplos/errores/` están los programas con errores a propósito, para ver cómo responde el compilador en cada etapa.

```
./compiler ejemplos/01_practica_defensa.ee
./compiler ejemplos/errores/01_errores_lexicos.ee
```

## Errores

Si algo está mal el compilador muestra `DERROTA en la linea N:` y qué fue lo que pasó. Si todo sale bien muestra `VICTORIA`. Los errores de léxico y sintaxis paran todo; los semánticos se juntan para verlos todos de una vez.

| Etapa | Ejemplo |
|---|---|
| Léxico | `DERROTA en la linea 4: los nombres no llevan tildes ni ene: 'cañones'` |
| Sintaxis | `DERROTA en la linea 2: falta un ; al final de la linea` |
| Semántico | `DERROTA en la linea 10: la unidad 'piedra' nunca fue reclutada` |
| Semántico | `DERROTA en la linea 10: 'tigres' no es un animal del juego, quisiste decir 'tigre'?` |
| Semántico | `DERROTA en la linea 6: en un barrio solo se puede poblar y construir` |
| Ejecución | `DERROTA en la linea 5: solo existen 14 epocas ('en epoca' quedaria en 15)` |
| Ejecución | `DERROTA en la linea 5: no caben mas de 10 edificios de tipo casa por jugador (pediste 12)` |

Si un nombre del juego está mal escrito por poco, el compilador busca el más parecido y pregunta "quisiste decir...?". Si no se parece a ninguno, dice cuáles se pueden usar.

### Reglas

- Cada instrucción termina en `;`.
- No se puede usar una unidad sin reclutarla antes ni reclutar dos veces la misma.
- El valor tiene que ser del tipo de la unidad.
- Una `epoca` solo puede valer de 1 a 14 y una `moral` de 0 a 5.
- Los nombres no pueden empezar con número ni llevar tildes o ñ.
- Los comentarios empiezan con `#`.
- Una estrategia se tiene que crear antes de usarla y no puede ir dentro de otra.
- Hay que pasarle la misma cantidad de parámetros que pide y del tipo correcto.
- Si la estrategia no es de tipo `nada` tiene que entregar `tributo`, y `tributo` solo se usa dentro de una estrategia.
- Las unidades que se reclutan dentro de una estrategia solo existen ahí.
- Un recurso no puede quedar negativo y no se puede dividir entre 0.
- `tamano`, `terreno`, `agua`, `clima`, `relieve` y `bosques` solo van dentro del `mundo`.
- `poblar`, `tesoro`, `construir`, `fieras`, `muralla`, `barrio`, `afueras` y `en epoca` solo van dentro del `imperio`.
- En un `barrio` solo se puede poblar y construir; en las `afueras`, solo tesoro y fieras.
- No se puede repetir un barrio en la misma esquina.
- Las cantidades son números enteros y no pueden quedar negativas.

## Qué hace el compilador

Al correrlo muestra cada etapa en orden:

1. **Análisis léxico y sintáctico** (`lexer.l` y `parser.y`): reconoce las palabras y revisa la gramática.
2. **Árbol de sintaxis** (`ast.c`): arma el árbol y lo muestra como tabla.
3. **Análisis semántico** (`semantic.c`): revisa que las unidades, estrategias y nombres del juego existan y que los tipos cuadren.
4. **Optimización** (`optimizer.c`): calcula de una vez las cuentas que solo tienen números (`2 + 3` pasa a `5`, `10 < 4` pasa a `guerra`) y quita los `si` y `mientras` que nunca se cumplen.
5. **Ejecución** (`runtime.c`): corre el programa y calcula lo que tiene el imperio.
6. **Tabla de símbolos** (`symbol_table.c`): muestra las unidades, estrategias, parámetros, el mundo, el imperio y los barrios, en qué ámbito están y su valor final.
7. **Generación del mapa** (`codegen.c`): acomoda la ciudad, escribe el `.rmv`, lo copia a la carpeta del juego y da un reporte de todo lo que puso, época por época.

## Lo que tiene

- [x] Léxico, sintáctico, AST, tabla de símbolos, semántico y ejecución
- [x] Estrategias (funciones)
- [x] Listas (arreglos)
- [x] Estructuras de control (`si` y `mientras`)
- [x] Mundo e imperio
- [x] Generar el archivo `.rmv` del mapa y copiarlo a la carpeta del juego
- [x] Cosas distintas según la época de la partida
- [x] Optimización y reporte final
- [x] Clima, relieve, bosques, edificios y animales
- [x] Héroes, 46 unidades y murallas de cada época
- [x] Sugerencias "quisiste decir...?" en los errores
- [x] Ciudad acomodada en defensa, barrios en las esquinas y afueras con minas y animales

## Capturas del juego

| | |
|---|---|
| ![](img/menu.jpg) | ![](img/ejercito.jpg) |
| ![](img/heroe.jpg) | ![](img/batalla_naval.jpg) |
| ![](img/primera_guerra.jpg) | ![](img/ciudad_nano.jpg) |
| ![](img/civilizacion.jpg) | ![](img/editor.jpg) |
