# Compilador Empire Earth

![Empire Earth](img/portada.jpg)

Proyecto final de Compiladores (IS-581). Es un compilador para un lenguaje que inventé basado en el juego Empire Earth. Las variables son "unidades" que se reclutan y cada tipo de dato es algo del juego.

Está hecho en C con Flex y Bison.

La meta es que con el lenguaje se pueda escribir un mundo completo (el mapa y con qué empieza cada jugador) y que el compilador lo convierta en un mapa que el juego de verdad pueda abrir en Mapa aleatorio.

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

Con los números se puede sumar, restar, multiplicar y dividir (`+ - * /`).

### Mundo e imperios

Con `mundo` se describe el mapa y con `imperio` lo que tiene cada jugador al empezar. El compilador lo convierte en un mapa `.rmv` que el juego abre en **Mapa aleatorio**.

```
mundo "Tierra de Hugo" {
    tamano mediano;
    terreno pradera;
    agua 0;
}

imperio todos {
    poblar ciudadano juntar(5, 5);
    poblar garrotero 5;
    tesoro oro 3;
}
```

| Palabra | Qué se puede poner |
|---|---|
| `terreno` | pradera, montanas, continente, islas, islitas, mediterraneo, torneo |
| `tamano` | diminuto, pequeno, mediano, grande, enorme, gigante |
| `agua` | de 0 (nada) a 10 (casi todo agua) |
| `poblar` | 46 unidades de todas las épocas: ciudadano, ciudadana, sacerdote, profeta, garrotero, lanzapiedras, lancero, macero, falange, vikingo, barbaro, piquero, espadachin, alabardero, mosquetero, granadero, ametrallador, francotirador, bazuca, lanzallamas, marine, centinela, guardian, hondero, arquero, ballestero, arquero_largo, arquero_montado, jinete, elefante, catafracto, caballero, ariete, torre_asedio, panzer, sherman, tanque, leopard, gladiador, centurion, zeus, apolo, ares, hades, minotauro, poseidon (máximo 50 de cada uno) |
| `poblar` (héroes) | gilgamesh, sargon, alejandro, anibal, cesar, carlomagno, ricardo, enrique, isabel, isabel_i, cromwell, napoleon, bismarck, rommel, molotov (solo 1 de cada uno) |
| `tesoro` | oro, hierro, piedra, bayas (máximo 20 minas de cada uno) |
| `clima` | pasto, nieve, desierto (si no se pone, el juego lo sortea) |
| `relieve` | plano, normal, montanoso |
| `bosques` | pocos, normal, muchos |
| `construir` | casa, granero, granja, cuartel, arqueria, establo, asedio, templo, hospital, universidad, torre, fortaleza, aldea, fabrica_tanques, antiaerea, fabrica_cyber (máximo 10 de cada uno; hay 24 lugares en la ciudad y 10 más para torres y antiaéreas) |
| `fieras` | venado, cabra, caballo, jirafa, avestruz, elefante, morsa, hipopotamo para cazar; lobo y tigre salvajes (máximo 10 de cada uno) |
| `muralla` | cobre, bronce, medieval, imperial, atomica, digital (una muralla cuadrada con 2 puertas alrededor de la ciudad) |

- Solo hay un `mundo` y un `imperio`, porque el juego le da a todos los jugadores lo mismo del mapa.
- El `terreno` escoge el mapa del juego que se usa de base. El `tamano` se escoge en el menú de la partida, así que el compilador solo lo recuerda en el reporte.
- Las cantidades pueden ser números, unidades, cuentas o llamadas a estrategias.
- Si se repite un `poblar`, `tesoro`, `construir` o `fieras` del mismo tipo, se juntan en uno solo.
- Si un nombre está mal escrito, el compilador busca el más parecido y pregunta "quisiste decir...?".
- Un héroe solo puede salir una vez: si está en el imperio, no puede estar también en un bloque de época. Lo mismo con la muralla.
- El mapa se arma como una **ciudad en defensa**: los aldeanos trabajan alrededor del capitolio, los edificios lo rodean por todos lados, las torres y antiaéreas van en las esquinas de la muralla y junto a las puertas, y el ejército se reparte entre las dos puertas (norte y sur): infantería al frente, arqueros detrás, caballería en los flancos, tanques y asedio atrás, y los héroes con sus tropas. No importa en qué orden se escriban las unidades.
- Si algo ya no cabe en la ciudad, el compilador da DERROTA en vez de hacer un mapa roto.
- Los animales para cazar salen cerca y los salvajes un poco más lejos.
- El mapa se guarda en `Data/Random Map Scripts` del juego. Si el juego está en otra carpeta, se pone en la variable `EE_MAPAS`.

Dentro del imperio, `barrio` llena una esquina de la ciudad por dentro de la muralla (noreste, noroeste, sureste o suroeste), con hasta 2 edificios y 15 unidades. Con `afueras` se ponen minas y animales lejos de la ciudad, entre 25 y 40 casillas, como hacen los mapas del juego con el oro y los tigres. El juego no deja poner edificios ni unidades del jugador a más de unas 20 casillas del capitolio (probado: a 24 ya no pone nada), por eso las afueras solo llevan `tesoro` y `fieras`.

```
barrio noreste {
    construir granja 2;
    poblar ciudadano 8;
}
afueras {
    tesoro oro 4;
    fieras tigre 3;
}
```

Dentro del imperio, `en epoca` agrega cosas que solo salen si la partida empieza en esa época (se escoge en el menú):

```
imperio todos {
    poblar ciudadano 5;
    en epoca 14 {
        poblar zeus 2;
    }
    en epoca 12 {
        poblar tanque 3;
        tesoro oro 2;
    }
}
```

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

### Listas

Cualquier tipo se puede volver lista poniéndole `[]`. Las posiciones empiezan en 0.

```
reclutar recurso[] almacen <- [100, 250, 75];
reclutar heroe[] heroes <- ["Alejandro", "Carlomagno"];
reclutar epoca[] eras;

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

### Tipos

| Tipo | Qué guarda | Valor inicial |
|------|------------|---------------|
| recurso | números enteros (0 o más) | 0 |
| epoca | número entero del 1 al 14, como las épocas del juego | 1 |
| moral | número entero del 0 al 5, como los puntos de moral de las unidades | 0 |
| heroe | texto entre comillas | "" |
| aliado | `paz` o `guerra` | guerra |

La `epoca` va del 1 al 14 porque en el juego hay 14 épocas, desde la Prehistoria hasta la Era Nano.

| | |
|---|---|
| ![Edad del Cobre](img/edad_cobre.jpg) | ![Edad Media](img/edad_media.jpg) |
| Edad del Cobre | Edad Media |
| ![Segunda Guerra Mundial](img/segunda_guerra.jpg) | ![Era Nano](img/era_nano.jpg) |
| Segunda Guerra Mundial | Era Nano |

### Reglas

- Cada instrucción termina en `;`.
- No se puede usar una unidad sin reclutarla antes.
- No se puede reclutar dos veces la misma unidad.
- El valor tiene que ser del tipo de la unidad.
- Una `epoca` solo puede valer de 1 a 14.
- Una `moral` solo puede valer de 0 a 5.
- Los nombres no pueden empezar con número ni llevar tildes o ñ.
- Los comentarios empiezan con `#`.
- Una estrategia se tiene que crear antes de usarla y no puede ir dentro de otra.
- Hay que pasarle la misma cantidad de parámetros que pide y del tipo correcto.
- Si la estrategia no es de tipo `nada` tiene que entregar `tributo`.
- `tributo` solo se puede usar dentro de una estrategia.
- Las unidades que se reclutan dentro de una estrategia solo existen ahí.
- Un recurso no puede quedar negativo y no se puede dividir entre 0.
- `tamano`, `terreno` y `agua` solo van dentro del `mundo`; `poblar` y `tesoro` solo dentro de un `imperio`.
- No se puede crear un imperio dentro de otro ni repetir el nombre de un imperio.
- Las cantidades de `poblar`, `tesoro` y `agua` son números enteros y no pueden quedar negativas.

Si algo está mal el compilador muestra `DERROTA en la linea N:` y qué fue lo que pasó. Si todo sale bien muestra `VICTORIA`.

## Qué hace el compilador

1. Análisis léxico y sintáctico (`lexer.l` y `parser.y`)
2. Arma el árbol de sintaxis (AST) y lo muestra como tabla (`ast.c`)
3. Análisis semántico: revisa que las unidades, estrategias e imperios existan y que los tipos cuadren (`semantic.c`)
4. Optimización: calcula de una vez las cuentas que solo tienen números (`2 + 3` pasa a `5`, `10 < 4` pasa a `guerra`) y quita los `si` y `mientras` que nunca se cumplen (`optimizer.c`)
5. Ejecuta el programa y calcula lo que tiene cada imperio (`runtime.c`)
6. Muestra la tabla de símbolos con las unidades, estrategias, parámetros, el mundo y los imperios, en qué ámbito están y el valor final (`symbol_table.c`)
7. Genera el mapa `.rmv`, lo copia a la carpeta del juego y muestra un reporte de lo que creó (`codegen.c`)

## Lo que falta

- [x] Léxico, sintáctico, AST, tabla de símbolos, semántico y ejecución
- [x] Estrategias (funciones)
- [x] Mundo e imperios
- [x] Listas (arreglos)
- [x] Estructuras de control (`si` y `mientras`)
- [x] Generar el archivo `.rmv` del mapa y copiarlo a la carpeta del juego
- [x] Cosas distintas según la época de la partida
- [x] Optimización sencilla y reporte final
- [x] Clima, edificios y animales en el mapa
- [x] Héroes, más unidades, murallas, relieve y bosques
- [x] Sugerencias "quisiste decir...?" en los errores
- [x] Ciudad acomodada en defensa, barrios en las esquinas y afueras con minas y animales

## Cómo correrlo

Se necesita `gcc`, `flex`, `bison` y `make`.

```
make
./compiler source.ee
```

Con `-t` también muestra los tokens:

```
./compiler -t source.ee
```

Para borrar lo compilado:

```
make clean
```

## Capturas del juego

| | |
|---|---|
| ![](img/menu.jpg) | ![](img/ejercito.jpg) |
| ![](img/heroe.jpg) | ![](img/batalla_naval.jpg) |
| ![](img/primera_guerra.jpg) | ![](img/ciudad_nano.jpg) |
| ![](img/civilizacion.jpg) | ![](img/editor.jpg) |
