# This is a Guia for me D:

## Parte 1 · Lo que hay que dominar antes

| RP | Qué hace | En Python |
|---|---|---|
| `fijate que x es 5` | Crea una variable | `x = 5` |
| `fijate que x` | Crea una variable vacía (vale `ni maiz`) | `x = None` |
| `ponele 10 a x` | Cambia el valor de una variable que ya existe | `x = 10` |
| `contame "Hola " + x` | Muestra en pantalla | `print("Hola " + str(x))` |
| `preguntame "Edad: " a x` | Lee del teclado y lo guarda en `x` | `x = input("Edad: ")` |
| `[1, 2, 3]` | Un **chorizo** (arreglo, lista) | `[1, 2, 3]` |
| `notas[0]` | El valor en la posición 0 (la primera) | `notas[0]` |
| `metele 7 a notas` | Agrega al final del chorizo | `notas.append(7)` |
| `cuantos notas` | Cuántos valores tiene | `len(notas)` |
| `si` … `sino si` … `sino` … `ya estuvo` | Decisiones | `if` / `elif` / `else` |
| `dale i de 0 hasta 4` … `ya estuvo` | Ciclo que cuenta 0, 1, 2, 3, 4 | `for i in range(0, 5):` |
| `mientras x < 3` … `ya estuvo` | Ciclo que repite mientras se cumpla | `while x < 3:` |
| `chamba f(a, b)` … `devolveme` … `ya estuvo` | Función | `def f(a, b): ... return` |

Además:

- **`%` (residuo):** lo que sobra de una división. `7 % 2` = `1`, `8 % 2` = `0`.
- **`y` / `o`:** unen condiciones. `monto > 0 y monto <= saldo`.
- **`que onda x`:** dentro de una expresión da el tipo de `x` como texto:
  `"cabal"`, `"con vuelto"`, `"chisme"`…
- **Tipos:** `cabal` (entero), `con vuelto` (decimal), `chisme` (texto),
  `simonel` (`simon` = verdadero, `nel` = falso), `ni maiz` (vacío), `chorizo` (arreglo).


## Parte 1 · Los 5 patrones que se repiten

Los 7 ejercicios están armados con estas 5 recetas. Apréndalas y podrá
explicar cualquier línea.

### Patrón A · Recorrer un chorizo

```
dale i de 0 hasta cuantos numeros - 1
    contame numeros[i]
ya estuvo
```

`i` toma cada posición, y `numeros[i]` es el valor en esa posición.
**Aparece en:** todos los ejercicios.

### Patrón B · Contador

Cuenta cuántas veces pasa algo. Empieza en 0 y suma 1 cada vez.

```
fijate que aprobados es 0
...
ponele aprobados + 1 a aprobados
```

**Aparece en:** ej. 1 (aprobados y reprobados), ej. 3 (pares e impares) y ej. 7 (intentos).

### Patrón C · Acumulador

Junta valores sumándolos. Empieza en 0 y suma el valor cada vez.

```
fijate que suma es 0
...
ponele suma + notas[i] a suma
```

**Aparece en:** ej. 1 (suma de notas), ej. 3 (suma de pares), ej. 6 (total) y ej. 7 (saldo).

### Patrón D · Bandera o "lo mejor hasta ahora"

Una variable recuerda algo encontrado durante el recorrido:

- **Ej. 2:** `mayor` recuerda el número más grande visto hasta ahora.
- **Ej. 5:** `asiento` empieza en 0, que significa "no lo encontré".
- **Ej. 7:** `autenticado` empieza en `nel` y pasa a `simon` cuando el PIN es correcto.

### Patrón E · Pedir un dato hasta que sea válido

```
chamba pedir_entero(pregunta, minimo, maximo)
    fijate que valor
    preguntame pregunta a valor
    mientras que onda valor != "cabal" o valor < minimo o valor > maximo
        contame "   Escriba un número entero entre " + minimo + " y " + maximo + "."
        preguntame pregunta a valor
    ya estuvo
    devolveme valor
ya estuvo
```


La condición dice: "está mal si no es un `cabal`, **o** es menor que el mínimo,
**o** es mayor que el máximo".

¿Por qué no falla con `valor < minimo` si el usuario escribió `hola`? Porque
`o` deja de evaluar en cuanto encuentra algo verdadero. Si `que onda valor !=
"cabal"` ya es `simon`, RP no llega a comparar `"hola" < 1`, que daría error.
A eso se le llama **evaluación en cortocircuito**.

¿Por qué es una chamba? Porque se usa varias veces. Además, una chamba **no
puede cambiar variables globales** en RP. Por eso **devuelve** el valor y quien
la llama lo guarda:

```
ponele pedir_entero("Elija una opción: ", 1, 4) a opcion
```

**Aparece en:** ej. 1, 3, 6 y 7.

---

## Ejercicio 1 · Calculadora de calificaciones

**Archivo:** `1_calificaciones.rp` · **Patrones:** A, B, C, E

**Qué pide:** pedir las notas de N estudiantes, guardarlas en un arreglo,
recorrerlo con un ciclo `for` y calcular el promedio, cuántos aprobaron
(nota ≥ 60) y cuántos reprobaron.

### Cómo está compuesto

| Parte | Qué hace |
|---|---|
| `chamba pedir_numero` | Pide una nota (entero o decimal) entre 0 y 100 (patrón E) |
| `chamba pedir_entero` | Pide la cantidad de estudiantes: debe ser entero, porque es el límite del `dale` |
| `chamba dos_decimales` | Redondea el promedio a 2 decimales |
| Primer `dale` | Pide cada nota y la mete al chorizo `notas` |
| Segundo `dale` | Recorre `notas`: acumula la suma y cuenta aprobados y reprobados |
| Final | Muestra los resultados |

### Explicación del código

**Primer ciclo: llenar el arreglo.**

```
fijate que notas es []
dale i de 1 hasta cantidad
    metele pedir_numero("Nota del estudiante " + i + ": ", 0, 100) a notas
ya estuvo
```

- Empieza con un chorizo vacío `[]`.
- Cuenta de 1 hasta `cantidad`, porque se le muestra al usuario "estudiante 1, 2, 3…".
- Cada nota que devuelve `pedir_numero` se mete al final del chorizo.

**Segundo ciclo: recorrerlo.**

```
dale i de 0 hasta cuantos notas - 1
    ponele suma + notas[i] a suma
    si notas[i] >= 60
        ponele aprobados + 1 a aprobados
    sino
        ponele reprobados + 1 a reprobados
    ya estuvo
ya estuvo
```

- Ahora cuenta desde 0 porque son **posiciones** del chorizo (patrón A).
- Suma cada nota (acumulador) y decide si aprobó o no (dos contadores).

**El promedio.**

```
dos_decimales(suma * 1.0 / cuantos notas)
```

- El `* 1.0` convierte la suma en decimal. Sin él, `356 / 5` daría `71` (división entera).
- `dos_decimales` funciona así con 71.3:
  1. `71.3 * 100 + 0.5` = `7130.5`.
  2. `7130.5 % 1` = `0.5`, que es la parte decimal; se le resta y queda `7130.0`.
  3. `7130.0 / 100` = `71.3`.
- El `+ 0.5` sirve para que redondee en lugar de solo cortar los decimales.

### Traza con las respuestas de `entradas/1_calificaciones.txt`

Entrada: 5 estudiantes con notas 85, 59, 100, 40.5 y 72.

| i | notas[i] | suma | ¿≥ 60? | aprobados | reprobados |
|---|---|---|---|---|---|
| 0 | 85 | 85 | sí | 1 | 0 |
| 1 | 59 | 144 | no | 1 | 1 |
| 2 | 100 | 244 | sí | 2 | 1 |
| 3 | 40.5 | 284.5 | no | 2 | 2 |
| 4 | 72 | 356.5 | sí | 3 | 2 |

Promedio = 356.5 / 5 = **71.3** · Aprobados **3** · Reprobados **2**.

### Preguntas probables

- **¿Por qué dos ciclos y no uno?** El enunciado pide primero *almacenar* en el
  arreglo y *luego* recorrerlo. Se podría hacer en uno, pero así se ve
  claramente cada paso.
- **¿Qué pasa si escribo 150 o "abc"?** `pedir_numero` avisa y vuelve a preguntar.
- **¿Qué pasa si la nota es exactamente 60?** Aprueba, porque la condición es `>=`.

### Retos para practicar

1. Muestre también la nota más alta (use el patrón del ejercicio 2).
2. Cambie la nota mínima para aprobar a 70.
3. Muestre "Excelente" si el promedio es ≥ 90 (use `sino si`).

### Guion de 30 segundos

> "Pido cuántos estudiantes son y, con un `dale`, pido cada nota y la meto al
> chorizo `notas`. Valido que sea un número entre 0 y 100. Después recorro el
> chorizo con otro `dale`: voy sumando las notas y, con un `si`, cuento
> aprobados y reprobados. Al final divido la suma entre la cantidad para sacar
> el promedio; multiplico por 1.0 para que la división no sea entera."

---

## Ejercicio 2 · Buscador del número mayor y menor

**Archivo:** `2_mayor_menor.rp` · **Patrones:** A, D · **No pide datos**

**Qué pide:** en un arreglo fijo de 10 números, encontrar el mayor, el menor y
el índice de cada uno, **sin** usar `max()` ni `min()`.

### Cómo está compuesto

| Parte | Qué hace |
|---|---|
| `numeros` | El chorizo fijo `[34, 12, 89, 5, 67, 23, 91, 4, 50, 18]` |
| 4 variables | `mayor`, `pos_mayor`, `menor`, `pos_menor` |
| Un `dale` | Compara cada número con el mayor y el menor vistos hasta ahora |

### La idea clave

Se **supone** que el primer número es a la vez el mayor y el menor:

```
fijate que mayor es numeros[0]
fijate que pos_mayor es 0
```

Luego se revisan los demás. Si alguno es más grande, pasa a ser el nuevo
`mayor` y se guarda su posición:

```
dale i de 1 hasta cuantos numeros - 1
    si numeros[i] > mayor
        ponele numeros[i] a mayor
        ponele i a pos_mayor
    ya estuvo
    si numeros[i] < menor
        ponele numeros[i] a menor
        ponele i a pos_menor
    ya estuvo
ya estuvo
```

El ciclo empieza en **1** porque la posición 0 ya se usó como punto de partida.

### Traza

| i | numeros[i] | mayor (pos) | menor (pos) |
|---|---|---|---|
| inicio | 34 | 34 (0) | 34 (0) |
| 1 | 12 | 34 (0) | **12 (1)** |
| 2 | 89 | **89 (2)** | 12 (1) |
| 3 | 5 | 89 (2) | **5 (3)** |
| 4 | 67 | 89 (2) | 5 (3) |
| 5 | 23 | 89 (2) | 5 (3) |
| 6 | 91 | **91 (6)** | 5 (3) |
| 7 | 4 | 91 (6) | **4 (7)** |
| 8 | 50 | 91 (6) | 4 (7) |
| 9 | 18 | 91 (6) | 4 (7) |

Resultado: **mayor 91 en el índice 6**, **menor 4 en el índice 7**.

### Preguntas probables

- **¿Por qué no empezar `mayor` en 0?** Si todos los números fueran negativos,
  0 sería mayor que todos y la respuesta saldría mal. Empezar con el primer
  elemento siempre funciona.
- **¿Por qué dos `si` separados y no `si` … `sino`?** Porque un número se
  compara contra los dos: con el mayor y con el menor.
- **¿Qué índice da si el mayor se repite?** El de la primera vez que aparece,
  porque se usa `>` y no `>=`.

### Retos para practicar

1. Cambie los números del chorizo y prediga el resultado antes de ejecutarlo.
2. Calcule también la suma y el promedio.
3. Haga que, si el mayor se repite, guarde el índice de la última aparición.

### Guion de 30 segundos

> "Supongo que el primer número es el mayor y el menor. Con un `dale` desde la
> posición 1 comparo cada número: si es más grande que el mayor, lo reemplazo y
> guardo su posición en `pos_mayor`; lo mismo con el menor. Al terminar el
> recorrido tengo los dos valores y sus índices, sin usar funciones nativas."

---

## Ejercicio 3 · Clasificador de pares e impares

**Archivo:** `3_pares_impares.rp` · **Patrones:** A, B, C, E

**Qué pide:** llenar un arreglo con 8 enteros, contar pares e impares y sumar
solo los pares.

### Cómo está compuesto

| Parte | Qué hace |
|---|---|
| `chamba pedir_entero` | Vuelve a preguntar hasta que escriban un entero |
| Primer `dale` (1 a 8) | Llena el chorizo `numeros` |
| Segundo `dale` | Clasifica con `%` y cuenta y suma |

### La idea clave: el residuo

Un número es **par** si al dividirlo entre 2 no sobra nada:

```
si numeros[i] % 2 == 0
    ponele pares + 1 a pares
    ponele suma_pares + numeros[i] a suma_pares
sino
    ponele impares + 1 a impares
ya estuvo
```

- `12 % 2` = 0, así que es par.
- `7 % 2` = 1, así que es impar.
- `-4 % 2` = 0 (par) y `0 % 2` = 0 (el cero también es par).

### Traza con `entradas/3_pares_impares.txt`

Entrada: 12, 7, -4, 0, 33, 18, 5 y 21.

| número | % 2 | tipo | pares | impares | suma_pares |
|---|---|---|---|---|---|
| 12 | 0 | par | 1 | 0 | 12 |
| 7 | 1 | impar | 1 | 1 | 12 |
| -4 | 0 | par | 2 | 1 | 8 |
| 0 | 0 | par | 3 | 1 | 8 |
| 33 | 1 | impar | 3 | 2 | 8 |
| 18 | 0 | par | 4 | 2 | 26 |
| 5 | 1 | impar | 4 | 3 | 26 |
| 21 | 1 | impar | 4 | 4 | 26 |

Resultado: **4 pares**, **4 impares**, **suma de pares 26**.

### Preguntas probables

- **¿Por qué `sino` y no otro `si`?** Un entero solo puede ser par o impar:
  si no es lo uno, es lo otro.
- **¿Qué pasa si escriben 2.5?** `pedir_entero` lo rechaza, porque no es un
  `cabal`. Un decimal no es ni par ni impar.

### Retos para practicar

1. Sume también los impares.
2. Guarde los pares en otro chorizo con `metele` y muéstrelo.
3. Cuente cuántos son múltiplos de 3 (`% 3 == 0`).

### Guion de 30 segundos

> "Pido 8 enteros con un `dale` y los guardo en un chorizo. Luego lo recorro y
> uso el operador residuo: si `numero % 2` da 0 es par, entonces sumo 1 a
> `pares` y lo agrego a `suma_pares`; si no, sumo 1 a `impares`."

---

## Ejercicio 4 · Invertir el orden de un arreglo

**Archivo:** `4_invertir.rp` · **Patrones:** A

**Qué pide:** pedir 6 palabras o números, crear un arreglo con el orden
invertido (o invertir el mismo) y mostrar ambos. **El programa hace las dos formas.**

### Cómo está compuesto

| Parte | Qué hace |
|---|---|
| Primer `dale` | Pide 6 datos y llena `original` (acepta palabras o números) |
| Forma 1 | Un `dale` **hacia atrás** llena un chorizo nuevo, `invertido` |
| Forma 2 | Intercambia los extremos del mismo chorizo hacia el centro |

### Forma 1: recorrer al revés

```
dale i de cuantos original - 1 hasta 0 de a -1
    metele original[i] a invertido
ya estuvo
```

`de a -1` hace que cuente **hacia abajo**: 5, 4, 3, 2, 1, 0. Toma del último al
primero y los va metiendo al final de `invertido`.

| i | original[i] | invertido |
|---|---|---|
| 5 | cielo | [cielo] |
| 4 | 2.5 | [cielo, 2.5] |
| 3 | mar | [cielo, 2.5, mar] |
| … | … | … |
| 0 | sol | [cielo, 2.5, mar, 3, luna, sol] |

### Forma 2: intercambiar en el mismo chorizo

```
dale i de 0 hasta cuantos mismo / 2 - 1
    ponele mismo[i] a temporal
    ponele mismo[cuantos mismo - 1 - i] a mismo[i]
    ponele temporal a mismo[cuantos mismo - 1 - i]
ya estuvo
```

- Con 6 elementos, `i` va de 0 a 2 (`6 / 2 - 1` = 2), o sea, **solo hasta la mitad**.
- `cuantos mismo - 1 - i` es la posición **espejo** de `i`: 0↔5, 1↔4, 2↔3.
- `temporal` es necesario. Si se escribiera `ponele mismo[5] a mismo[0]`
  directamente, se perdería el valor que tenía `mismo[0]`. Es como cambiar el
  contenido de dos vasos: se necesita un tercer vaso.

| i | espejo | intercambio | chorizo después |
|---|---|---|---|
| 0 | 5 | sol ↔ cielo | [cielo, luna, 3, mar, 2.5, sol] |
| 1 | 4 | luna ↔ 2.5 | [cielo, 2.5, 3, mar, luna, sol] |
| 2 | 3 | 3 ↔ mar | [cielo, 2.5, mar, 3, luna, sol] |

### Preguntas probables

- **¿Por qué solo hasta la mitad?** Si sigue hasta el final, vuelve a
  intercambiar los pares ya intercambiados y el chorizo queda como al principio.
- **¿`fijate que mismo es original` copia el chorizo?** Sí, en RP los chorizos
  se copian completos. Por eso cambiar `mismo` no cambia `original`.
- **¿Funciona con una cantidad impar?** Sí: el elemento del centro se queda en su lugar.

### Retos para practicar

1. Cambie a 7 elementos y verifique que el del centro no se mueve.
2. Diga si una palabra es palíndromo comparando `original == invertido`.

### Guion de 30 segundos

> "Guardo 6 datos en un chorizo. La primera forma usa un `dale` que cuenta
> hacia atrás con `de a -1` y mete cada elemento en un chorizo nuevo. La
> segunda forma invierte el mismo chorizo: intercambio la posición `i` con su
> espejo, `cuantos - 1 - i`, usando una variable temporal, y solo llego hasta
> la mitad."

---

## Ejercicio 5 · Buscador de invitados (búsqueda lineal)

**Archivo:** `5_invitados.rp` · **Patrones:** A, D

**Qué pide:** una lista de 7 invitados. Se pide un nombre y se busca con un
`for`. Si está, mostrar "Acceso permitido" y su asiento (índice + 1); si no,
"No se encuentra en la lista".

### Cómo está compuesto

| Parte | Qué hace |
|---|---|
| `invitados` | Chorizo con 7 nombres |
| `preguntame` | Lee el nombre a buscar |
| `asiento` | Bandera: 0 = no encontrado |
| `dale` | Compara cada invitado con el nombre |
| `si` … `sino` | Muestra el resultado |

### La idea clave

```
fijate que asiento es 0
dale i de 0 hasta cuantos invitados - 1
    si invitados[i] == nombre
        ponele i + 1 a asiento
    ya estuvo
ya estuvo
```

- **Búsqueda lineal** = revisar uno por uno, en orden.
- `asiento` empieza en 0, que significa "no encontrado". Ningún asiento real es
  0, porque empiezan en 1.
- Asiento = `i + 1` porque las posiciones empiezan en 0, pero los asientos se
  numeran desde 1. Por ejemplo, Carmen está en la posición 4, así que tiene el **asiento 5**.

### Traza buscando "Carmen"

| i | invitados[i] | ¿== "Carmen"? | asiento |
|---|---|---|---|
| 0 | Ana | no | 0 |
| 1 | Luis | no | 0 |
| 2 | María | no | 0 |
| 3 | José | no | 0 |
| 4 | Carmen | **sí** | **5** |
| 5 | Pedro | no | 5 |
| 6 | Sofía | no | 5 |

### Preguntas probables

- **¿Distingue mayúsculas?** Sí: "carmen" no es igual a "Carmen". Hay que
  escribirlo tal como está en la lista.
- **¿Por qué sigue recorriendo después de encontrarlo?** Para mantenerlo
  simple. Si se pone la búsqueda dentro de una chamba, un `devolveme i + 1`
  la termina en cuanto lo encuentra.
- **¿Por qué no usar `nombre in invitados`?** El ejercicio pide hacerlo con un ciclo.

### Retos para practicar

1. Repita la búsqueda en un `mientras` hasta que escriban "salir".
2. Convierta la búsqueda en una `chamba buscar(lista, nombre)` que devuelva el
   asiento, y use `devolveme` para salir apenas lo encuentre.

### Guion de 30 segundos

> "Tengo los invitados en un chorizo. Pido un nombre y lo comparo con cada
> invitado usando un `dale`. La variable `asiento` empieza en 0, que significa
> no encontrado; si lo encuentro, guardo `i + 1` porque los asientos empiezan
> en 1. Al final, si `asiento` es mayor que 0, doy acceso; si no, aviso que no
> está en la lista."

---

## Ejercicio 6 · Mini punto de venta (arreglos paralelos)

**Archivo:** `6_punto_de_venta.rp` · **Patrones:** A, C, E

**Qué pide:** dos arreglos del mismo tamaño, uno con los nombres de 5 productos
y otro con sus precios. Mostrar el catálogo con un `for`, dejar elegir
productos por número y calcular el total.

### La idea clave: arreglos paralelos

```
fijate que productos es ["Pan", "Leche", "Huevos", "Café", "Azúcar"]
fijate que precios   es [1.50,  2.00,    3.75,     4.50,   1.80]
```

**La misma posición en los dos chorizos habla del mismo producto.** Por
ejemplo, `productos[3]` es "Café" y `precios[3]` es su precio, 4.50.

### Cómo está compuesto

| Parte | Qué hace |
|---|---|
| `chamba pedir_opcion` | Pide un número entre 0 y 5 (patrón E) |
| `chamba dinero` | Muestra un precio con 2 decimales: `1.5` → `$1.50` |
| `dale` del catálogo | Muestra `1. Pan $1.50`, etc. |
| `mientras opcion != 0` | Repite: elegir producto, sumar al total y guardarlo en `carrito` |
| Ticket | Recorre `carrito` y muestra cada producto y el total |

### Explicación del código

**El catálogo.** Se muestra `i + 1` porque al usuario se le muestran números
desde 1:

```
dale i de 0 hasta cuantos productos - 1
    contame (i + 1) + ". " + productos[i] + "  " + dinero(precios[i])
ya estuvo
```

**El menú de compra.**

```
fijate que opcion es -1
mientras opcion != 0
    ponele pedir_opcion("Producto (0 para terminar): ", 0, cuantos productos) a opcion
    si opcion != 0
        metele opcion - 1 a carrito
        ponele total + precios[opcion - 1] a total
        ...
    ya estuvo
ya estuvo
```

- `opcion` empieza en `-1` para que el `mientras` entre la primera vez.
- El usuario escribe 1 para Pan, pero Pan está en la posición 0: por eso se usa `opcion - 1`.
- `carrito` guarda **posiciones**, no nombres. Con una posición se sacan el
  nombre y el precio de los dos chorizos paralelos.
- El `si opcion != 0` evita sumar algo cuando el usuario escribe 0 para terminar.

**El ticket.** Usa `productos[carrito[i]]`, un índice dentro de otro:
`carrito[i]` da la posición del producto, y con esa posición se lee el nombre.

**`dinero(x)`.** RP muestra `1.5` y no `1.50`. La chamba agrega el cero que
falta. Si `x * 10` no tiene decimales, el número tiene un solo decimal y se
agrega un `"0"`. Si es `cabal`, se agrega `".00"`.

### Traza con `entradas/6_punto_de_venta.txt`

Entrada: 1, 4, 4, 9, 2 y 0.

| opción | qué pasa | carrito | total |
|---|---|---|---|
| 1 | Pan (pos 0) | [0] | 1.50 |
| 4 | Café (pos 3) | [0, 3] | 6.00 |
| 4 | Café (pos 3) | [0, 3, 3] | 10.50 |
| 9 | "Opción no válida", vuelve a preguntar | [0, 3, 3] | 10.50 |
| 2 | Leche (pos 1) | [0, 3, 3, 1] | 12.50 |
| 0 | termina | | **$12.50** |

### Preguntas probables

- **¿Qué pasa si los dos arreglos no tienen el mismo tamaño?** Se desalinean
  los precios o da error de posición. Por eso deben ser paralelos.
- **¿Por qué `mientras` y no `dale`?** Porque no se sabe cuántos productos va a
  comprar. `dale` es para una cantidad conocida y `mientras` para "hasta que pase algo".

### Retos para practicar

1. Agregue un sexto producto. Fíjese en que solo hay que tocar los dos
   chorizos: `cuantos productos` se ajusta solo.
2. Pida también una cantidad por producto y multiplique.
3. Aplique 10 % de descuento si el total pasa de $20.

### Guion de 30 segundos

> "Uso dos chorizos paralelos: la posición `i` del de nombres corresponde a la
> posición `i` del de precios. Muestro el catálogo con un `dale` sumando 1 a la
> posición. Con un `mientras` pido productos hasta que escriban 0; resto 1 para
> convertir el número en posición, sumo el precio al total y guardo la posición
> en el carrito. Al final recorro el carrito para imprimir el ticket."

---

## Ejercicio 7 · Cajero automático (ATM)

**Archivo:** `7_atm.rp` · **Patrones:** B, C, D, E · **El más completo**

**Qué pide:**

- Pedir un PIN de 4 dígitos (1234), con 3 intentos como máximo; si se acaban, bloquear la cuenta.
- Un menú en bucle con 4 opciones: saldo, depositar, retirar y salir.
- Saldo inicial de $1,000.00, sin depósitos de 0 o negativos y sin retiros de 0, negativos o mayores al saldo.

### Cómo está compuesto

| Parte | Qué hace |
|---|---|
| `pin_correcto`, `saldo` | Datos de la cuenta |
| `chamba pedir_opcion` | Pide la opción del menú, de 1 a 4 (patrón E) |
| `chamba pedir_monto` | Pide un monto: acepta entero o decimal, pero no letras |
| `chamba dinero` | Formato `$1000.00` |
| **Bloque 1:** autenticación | `mientras` con contador de intentos y bandera `autenticado` |
| **Bloque 2:** `si autenticado == nel` | Bloquea o entra al menú |
| **Bloque 3:** menú | `mientras opcion != 4` con `si` / `sino si` para cada opción |

### Bloque 1 · Autenticación

```
fijate que intentos es 0
fijate que autenticado es nel
mientras intentos < 3 y autenticado == nel
    preguntame "Ingrese su PIN de 4 dígitos: " a pin
    ponele intentos + 1 a intentos
    si pin == pin_correcto
        ponele simon a autenticado
    sino si intentos < 3
        contame "   PIN incorrecto. Le quedan " + (3 - intentos) + " intento(s)."
    ya estuvo
ya estuvo
```

- El ciclo sigue **mientras** queden intentos **y** todavía no se haya
  autenticado. En cuanto se cumple una de las dos cosas, termina.
- `intentos` es un contador y `autenticado` es una bandera.
- `sino si intentos < 3` evita decir "le quedan 0 intentos" en el último intento.

### Bloque 2 · Bloquear o entrar

```
si autenticado == nel
    contame "   PIN incorrecto. Cuenta bloqueada: se agotaron los 3 intentos."
sino
    ... todo el menú ...
ya estuvo
```

Si se bloquea, no se ejecuta nada más y el programa **finaliza**, que es lo que pide el enunciado.

### Bloque 3 · El menú

```
mientras opcion != 4
    (muestra las 4 opciones)
    ponele pedir_opcion("Elija una opción: ", 1, 4) a opcion
    si opcion == 1
        ... saldo ...
    sino si opcion == 2
        ... depósito ...
    sino si opcion == 3
        ... retiro ...
    ya estuvo
ya estuvo
```

- Se repite hasta que elija 4 (Salir).
- `sino si` encadena las opciones y todas comparten un solo `ya estuvo`. Es como un `switch`.
- La opción 4 no necesita un `si`: al elegirla, la condición `opcion != 4` da
  `nel` y el ciclo termina.

**Reglas de negocio:**

```
# Depósito
si monto <= 0
    contame "   Depósito rechazado: el monto debe ser mayor a cero."
sino
    ponele saldo + monto a saldo
ya estuvo

# Retiro
si monto <= 0
    contame "   Retiro rechazado: el monto debe ser mayor a cero."
sino si monto > saldo
    contame "   Fondos insuficientes: su saldo es " + dinero(saldo)
sino
    ponele saldo - monto a saldo
ya estuvo
```

El orden importa: primero se revisa el caso inválido y solo al final, en el
`sino`, se mueve el dinero. Así nunca se resta un monto que no está permitido.

### Traza con `entradas/7_atm.txt`

| Entrada | Qué pasa | saldo |
|---|---|---|
| 1111 | PIN incorrecto, le quedan 2 | 1000.00 |
| 1234 | Bienvenido | 1000.00 |
| 1 | Consulta saldo | 1000.00 |
| 2, -50 | Depósito rechazado (≤ 0) | 1000.00 |
| 2, 500 | Depósito exitoso | 1500.00 |
| 3, 5000 | Fondos insuficientes (sobregiro) | 1500.00 |
| 3, 250.75 | Retiro exitoso | 1249.25 |
| 1 | Consulta saldo | 1249.25 |
| hola | Opción no válida, vuelve a preguntar | 1249.25 |
| 4 | Sale | 1249.25 |

Con `entradas/7_atm_bloqueo.txt` (0000, 9999, 1111) se ve el bloqueo de la cuenta.

### Preguntas probables

- **¿Qué pasa si escriben letras en el PIN?** Se guardan como `chisme`, y un
  chisme nunca es igual a 1234: cuenta como intento fallido.
- **¿Y letras en el monto?** `pedir_monto` vuelve a preguntar hasta recibir un número.
- **¿Por qué `saldo` empieza en `1000.00` y no en `1000`?** Para que sea
  `con vuelto` (decimal) y acepte retiros con centavos como 250.75.
- **¿Por qué el menú está dentro del `sino`?** Porque solo se debe mostrar si
  el usuario se autenticó.
- **¿Se puede retirar exactamente todo el saldo?** Sí: la condición de rechazo
  es `monto > saldo`, no `>=`.

### Retos para practicar

1. Agregue la opción "5. Cambiar PIN".
2. Ponga un límite de retiro de $500 por operación.
3. Cuente cuántas operaciones hizo el usuario y muéstrelo al salir.

### Guion de 30 segundos

> "Primero autentico con un `mientras` que sigue mientras queden intentos y no
> se haya acertado el PIN; uso un contador y una bandera. Si se agotan los 3
> intentos, la cuenta se bloquea. Si entra, muestro el menú con otro `mientras`
> hasta que elija salir, y con `sino si` elijo la operación. En depósito y
> retiro valido primero que el monto sea mayor a cero y que no exceda el saldo,
> y solo entonces cambio el saldo."

---

## Parte 3 · Si le preguntan por el compilador

Durante la defensa pueden preguntar **cómo** RP ejecuta el programa. Muéstrelo
con:

```bash
./rp ejercicios/2_mayor_menor.rp -f
```

Se ven las 4 fases:

| Fase | Qué hace | Qué se ve con `-f` |
|---|---|---|
| 1. Léxico | Parte el texto en *tokens* (`dale`, `i`, `de`, `0`…) | Tabla de tokens con línea y columna |
| 2. Sintáctico | Revisa el orden de los tokens y arma el **AST** (árbol) | El árbol: `Dale` → límites → cuerpo |
| 3. Semántico | Revisa que tenga sentido (variables declaradas, tipos) | Tabla de símbolos |
| 4. Intérprete | Recorre el árbol y ejecuta | La salida del programa |

**Un error de cada fase para demostrar:**

| Escriba esto | Fase | Mensaje |
|---|---|---|
| `dale i de 1 a 3` | Sintáctica | falta 'hasta': la forma es 'dale i de <inicio> hasta <fin>' |
| `mientras total` (con total = 0) | Semántica | la condición del 'mientras' debe dar simon o nel… |
| `dale i de 0 hasta cuantos l` (sin `- 1`) | Ejecución | la posición 2 no existe: el chorizo tiene 2 valor(es)… |

Dónde está el código de cada instrucción nueva:

- `dale` y `mientras`: `src/instrucciones/ciclos.c`
- `preguntame`: `src/instrucciones/preguntame.c`
- `si` / `sino`: `src/instrucciones/si.c`
- `%`, `y` y `o`: `src/instrucciones/expresiones.c` y `src/base/valor.c`

Cada archivo tiene tres funciones, una por fase: `parsear_…` (sintáctico),
`verificar_…` (semántico) y `ejecutar_…` (intérprete).

---

## Resumen para repasar antes de la defensa

| # | Ejercicio | La idea en una línea |
|---|---|---|
| 1 | Calificaciones | Llenar el chorizo, recorrerlo, acumular la suma y contar aprobados |
| 2 | Mayor y menor | Suponer que el primero es el mejor y reemplazarlo si aparece uno mejor |
| 3 | Pares e impares | `n % 2 == 0` significa que es par |
| 4 | Invertir | `de a -1` para contar al revés; intercambiar con el espejo `cuantos - 1 - i` |
| 5 | Invitados | Revisar uno por uno; asiento = índice + 1; 0 = no está |
| 6 | Punto de venta | Misma posición = mismo producto; `opcion - 1` convierte número en posición |
| 7 | ATM | `mientras` con contador y bandera; validar antes de mover el saldo |
