/* Pruebas de las reglas de RP. Ejecutar con: make prueba */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "compilador.h"
#include "fases/interprete.h"

static int total = 0, fallos = 0;

#define VERIFICAR(condicion, ...)                                   \
    do {                                                            \
        total++;                                                    \
        if (!(condicion)) {                                         \
            fallos++;                                               \
            printf("  ✘ FALLO (%s:%d): ", __FILE__, __LINE__);      \
            printf(__VA_ARGS__);                                    \
            printf("\n");                                           \
        }                                                           \
    } while (0)

/* Junta en `buf` todo lo que imprime el programa, separado por '|' */
static void capturar(void *contexto, const char *texto) {
    char *buf = contexto;
    if (buf[0]) strcat(buf, "|");
    strcat(buf, texto);
}

/* En lugar del teclado, 'preguntame' recibe las respuestas de un texto separado por '\n'.
 * El contexto apunta a lo que falta por responder (NULL cuando ya no hay más). */
static int responder(void *contexto, const char *pregunta, char *respuesta, size_t n) {
    const char **resto = contexto;
    (void)pregunta;
    if (!*resto) return 0;
    const char *fin = strchr(*resto, '\n');
    int largo = fin ? (int)(fin - *resto) : (int)strlen(*resto);
    snprintf(respuesta, n, "%.*s", largo, *resto);
    *resto = fin ? fin + 1 : NULL;
    return 1;
}

/* Compila y ejecuta dando `respuestas` a 'preguntame'; devuelve 1 si compiló sin errores.
 * Un error de ejecución se agrega a la salida como "ERROR: <mensaje>". */
static int ejecutar_con(const char *fuente, const char *respuestas, char *salida) {
    Resultado r;
    compilar(fuente, &r);
    int ok = resultado_ok(&r);
    salida[0] = '\0';
    if (ok) {
        Interprete in;
        interprete_iniciar(&in, capturar, salida);
        in.preguntar = responder;
        in.contexto_pregunta = &respuestas;
        if (!interprete_ejecutar(&in, r.programa)) {
            char error[700];
            snprintf(error, sizeof error, "ERROR: %s", in.error.mensaje);
            capturar(salida, error);
        }
        interprete_liberar(&in);
    }
    resultado_liberar(&r);
    return ok;
}

static int ejecutar(const char *fuente, char *salida) {
    return ejecutar_con(fuente, NULL, salida);
}

/* Fase del primer error, o -1 si compiló sin errores */
static int fase_del_error(const char *fuente) {
    Resultado r;
    compilar(fuente, &r);
    ListaErrores todos = {0};
    resultado_todos_los_errores(&r, &todos);
    int fase = todos.cantidad ? (int)todos.datos[0].fase : -1;
    errores_liberar(&todos);
    resultado_liberar(&r);
    return fase;
}

static void verificar_salida(const char *fuente, const char *esperada) {
    char salida[1024];
    int ok = ejecutar(fuente, salida);
    VERIFICAR(ok && strcmp(salida, esperada) == 0, "'%s' → se esperaba '%s', salió '%s'", fuente, esperada, salida);
}

static void verificar_error(const char *fuente, Fase fase) {
    int obtenida = fase_del_error(fuente);
    VERIFICAR(obtenida == (int)fase, "'%s' → se esperaba error %s", fuente, fase_nombre(fase));
}

static void pruebas_declaracion(void) {
    const char *validas[] = {
        "fijate que edad", "fijate que nombre es \"Ana\"", "fijate que año es 2026",
        "fijate que _x1 es nel", "fijate que canción es 'hola'",
    };
    for (size_t i = 0; i < sizeof validas / sizeof *validas; i++)
        VERIFICAR(fase_del_error(validas[i]) == -1, "'%s' debería ser válida", validas[i]);

    verificar_error("fijate que 2do es 5", FASE_LEXICA);
    verificar_error("fijate que mi pisto es 100", FASE_SINTACTICA);
    verificar_error("fijate que onda es 3", FASE_SINTACTICA);
    verificar_error("edad es 20", FASE_SINTACTICA);
    verificar_error("fijate edad es 20", FASE_SINTACTICA);
    verificar_error("fijate que mi-pisto es 1", FASE_LEXICA);
    verificar_error("fijate que x@ es 1", FASE_LEXICA);
    verificar_error("fijate que x\nfijate que x", FASE_SEMANTICA);

    verificar_salida("fijate que edad\nque onda edad", "ni maiz");
}

static void pruebas_asignacion(void) {
    const char *base = "fijate que edad es 19\nfijate que nombre es \"Ana\"\nfijate que copia\n";
    const char *validas[] = {"ponele 20 a edad", "ponele \"Luis\" a nombre", "ponele edad a copia", "ponele 8.5 a edad"};
    char fuente[512];
    for (size_t i = 0; i < sizeof validas / sizeof *validas; i++) {
        snprintf(fuente, sizeof fuente, "%s%s", base, validas[i]);
        VERIFICAR(fase_del_error(fuente) == -1, "'%s' debería ser válida", validas[i]);
    }

    verificar_error("fijate que edad es 19\nponele 500 a sueldo", FASE_SEMANTICA);
    verificar_error("fijate que edad es 19\nponele a edad 20", FASE_SINTACTICA);
    verificar_error("fijate que edad es 19\nponele 20 edad", FASE_SINTACTICA);
    verificar_error("fijate que edad es 19\nedad = 20", FASE_LEXICA);
    verificar_error("fijate que edad es 19\nponele bono a edad", FASE_SEMANTICA);

    /* Tipado dinámico: la variable cambia de tipo */
    verificar_salida("fijate que edad es 19\nponele \"veinte\" a edad\nque onda edad", "chisme");
    verificar_salida("fijate que a1 es simon\nfijate que b\nponele a1 a b\nque onda b", "simonel");
    verificar_salida("fijate que x es \"hola\"\nponele x a x\nque onda x", "chisme");

    Resultado r;
    compilar("fijate que edad es 19\nponele 8.5 a edad\nponele \"x\" a edad", &r);
    Simbolo *s = ts_buscar(&r.tabla, "edad");
    VERIFICAR(s && s->historial.cantidad == 3 && s->historial.datos[0] == RP_CABAL &&
                  s->historial.datos[1] == RP_CON_VUELTO && s->historial.datos[2] == RP_CHISME,
              "historial de tipos de 'edad'");
    resultado_liberar(&r);
}

static void pruebas_tipos(void) {
    const char *valores[][2] = {
        {"150", "cabal"}, {"-3", "cabal"}, {"2.5", "con vuelto"}, {"-0.5", "con vuelto"},
        {"\"Ana\"", "chisme"}, {"'Ana'", "chisme"}, {"\"\"", "chisme"}, {"\"simon\"", "chisme"},
        {"simon", "simonel"}, {"nel", "simonel"}, {"ni maiz", "ni maiz"},
    };
    char fuente[256];
    for (size_t i = 0; i < sizeof valores / sizeof *valores; i++) {
        snprintf(fuente, sizeof fuente, "fijate que v es %s\nque onda v", valores[i][0]);
        verificar_salida(fuente, valores[i][1]);
    }

    verificar_error("fijate que v es .5", FASE_LEXICA);
    verificar_error("fijate que v es 5.", FASE_LEXICA);
    verificar_error("fijate que v es 1.2.3", FASE_LEXICA);
    verificar_error("fijate que v es - 5", FASE_SINTACTICA);  /* '-' suelto: el negativo va pegado */
    verificar_error("fijate que v es \"hola", FASE_LEXICA);
    verificar_error("fijate que v es 99999999999999999999", FASE_LEXICA);
    verificar_error("fijate que v es ni", FASE_SINTACTICA);
}

static void pruebas_expresiones(void) {
    verificar_salida("contame 2 + 3 * 4", "14");
    verificar_salida("contame (2 + 3) * 4", "20");
    verificar_salida("contame 10 - 2 - 3", "5");
    verificar_salida("contame 7 / 2", "3");
    verificar_salida("contame 7 / 2.0", "3.5");
    verificar_salida("contame 5-3", "2");
    verificar_salida("fijate que x es 5\ncontame x -1", "4");
    verificar_salida("contame -2 * -3", "6");
    verificar_salida("contame \"Edad: \" + 19", "Edad: 19");
    verificar_salida("contame \"hola\"", "hola");
    verificar_salida("contame simon", "simon");
    verificar_salida("fijate que x es 2.5 * 2\nque onda x", "con vuelto");
    verificar_salida("fijate que x es 3\nponele x * 2 + 1 a x\ncontame x", "7");

    verificar_error("contame \"a\" - 1", FASE_SEMANTICA);
    verificar_error("contame simon + 1", FASE_SEMANTICA);
    verificar_error("contame (1 + 2", FASE_SINTACTICA);
    verificar_error("contame 1 +", FASE_SINTACTICA);
    verificar_error("fijate que m es 1\nfijate que n es 2\ncontame m-n", FASE_LEXICA);
    verificar_salida("contame 1 / 0", "ERROR: división entre cero");
}

static void pruebas_chambas(void) {
    const char *profe =
        "fijate que x es 30\n"
        "fijate que z es 20\n"
        "chamba sumar(x, z)\n"
        "    devolveme x + z\n"
        "ya estuvo\n"
        "chamba avisar(mensaje)\n"
        "    contame mensaje\n"
        "    devolveme\n"
        "ya estuvo\n"
        "fijate que resultado es sumar(x, z) * 2 / 4 - 3\n"
        "avisar(\"resultado calculado\")\n"
        "contame resultado\n";
    verificar_salida(profe, "resultado calculado|22");

    /* Sin 'devolveme' devuelve ni maiz; lo que sigue a 'devolveme' no se ejecuta */
    verificar_salida("chamba f()\n  contame 1\nya estuvo\nfijate que v es f()\nque onda v", "1|ni maiz");
    verificar_salida("chamba f()\n  devolveme 1\n  contame 99\nya estuvo\ncontame f()", "1");
    /* Las variables locales no se ven afuera ni se mezclan con las globales */
    verificar_salida("fijate que t es \"global\"\nchamba f()\n  fijate que t es 5\n  devolveme t\nya estuvo\n"
                     "contame f()\ncontame t", "5|global");
    /* Una chamba lee las globales y puede llamar a otra */
    verificar_salida("fijate que base es 10\nchamba doble(n)\n  devolveme n * 2\nya estuvo\n"
                     "chamba f(n)\n  devolveme doble(n) + base\nya estuvo\ncontame f(4)", "18");
    /* El tipo de un parámetro se revisa al ejecutar */
    verificar_salida("chamba resta(m, n)\n  devolveme m - n\nya estuvo\ncontame resta(\"x\", 1)",
                     "ERROR: no se puede usar '-' entre un chisme y un cabal; "
                     "esta operación solo funciona con números (cabal o con vuelto)");
    /* Recursión sin fin */
    char salida[1024];
    ejecutar("chamba f()\n  devolveme f()\nya estuvo\ncontame f()", salida);
    VERIFICAR(strncmp(salida, "ERROR: la chamba 'f' se llamó más de", 36) == 0, "recursión sin fin: '%s'", salida);

    /* Errores sintácticos */
    verificar_error("chamba f(\n  devolveme 1\nya estuvo", FASE_SINTACTICA);
    verificar_error("chamba f()\n  devolveme 1", FASE_SINTACTICA);
    verificar_error("chamba f() devolveme 1\nya estuvo", FASE_SINTACTICA);
    verificar_error("chamba f()\n  chamba g()\n  ya estuvo\nya estuvo", FASE_SINTACTICA);
    verificar_error("ya estuvo", FASE_SINTACTICA);
    verificar_error("chamba f(a)\nya estuvo", FASE_SINTACTICA);  /* 'a' es palabra reservada */
    verificar_error("chamba que()\nya estuvo", FASE_SINTACTICA);
    verificar_error("fijate que contame es 1", FASE_SINTACTICA);
    verificar_error("chamba f()\nya\n", FASE_SINTACTICA);

    /* Errores semánticos */
    verificar_error("devolveme 1", FASE_SEMANTICA);
    verificar_error("chamba f(p, p)\nya estuvo", FASE_SEMANTICA);
    verificar_error("chamba f()\nya estuvo\nchamba f()\nya estuvo", FASE_SEMANTICA);
    verificar_error("chamba f(p)\nya estuvo\nf(1, 2)", FASE_SEMANTICA);
    verificar_error("g()", FASE_SEMANTICA);
    verificar_error("fijate que g es 1\ng()", FASE_SEMANTICA);
    verificar_error("chamba f()\nya estuvo\ncontame f", FASE_SEMANTICA);
    verificar_error("chamba f()\nya estuvo\nfijate que f es 1", FASE_SEMANTICA);
    verificar_error("chamba f(p)\n  fijate que p es 1\nya estuvo", FASE_SEMANTICA);
    verificar_error("chamba f()\n  fijate que local es 1\nya estuvo\ncontame local", FASE_SEMANTICA);
    verificar_error("fijate que g es 1\nchamba f()\n  ponele 2 a g\nya estuvo", FASE_SEMANTICA);

    /* Ámbitos en la tabla de símbolos */
    Resultado r;
    compilar("fijate que x es 1\nchamba f(x)\n  fijate que z es x\nya estuvo", &r);
    int encontrados = 0;
    for (int i = 0; i < r.tabla.cantidad; i++) {
        const Simbolo *s = r.tabla.orden[i];
        if (strcmp(s->nombre, "f") == 0 && s->clase == SIM_CHAMBA && s->num_parametros == 1) encontrados++;
        if (strcmp(s->nombre, "x") == 0 && s->clase == SIM_PARAMETRO && strcmp(s->ambito, "chamba f") == 0)
            encontrados++;
        if (strcmp(s->nombre, "z") == 0 && strcmp(s->ambito, "chamba f") == 0) encontrados++;
    }
    VERIFICAR(resultado_ok(&r) && encontrados == 3, "ámbitos de la chamba 'f' en la tabla de símbolos");
    VERIFICAR(ts_buscar(&r.tabla, "z") == NULL, "'z' no debería verse desde el ámbito global");
    resultado_liberar(&r);
}

static void pruebas_si(void) {
    /* Comparaciones */
    verificar_salida("contame 3 > 2", "simon");
    verificar_salida("contame 3 <= 2", "nel");
    verificar_salida("contame 2 == 2.0", "simon");
    verificar_salida("contame \"hola\" == \"hola\"", "simon");
    verificar_salida("contame \"hola\" != \"chao\"", "simon");
    verificar_salida("contame 1 == \"1\"", "nel");
    verificar_salida("fijate que x\ncontame x == ni maiz", "simon");
    verificar_salida("contame 1 + 1 == 2", "simon");
    verificar_salida("contame 3 > -5", "simon");
    verificar_salida("fijate que mayor es 20 >= 18\nque onda mayor", "simonel");

    /* El cuerpo solo se ejecuta si la condición es simon */
    verificar_salida("si 5 > 3\n  contame \"sí\"\nya estuvo\ncontame \"fin\"", "sí|fin");
    verificar_salida("si 1 > 2\n  contame \"no\"\nya estuvo\ncontame \"fin\"", "fin");
    verificar_salida("si simon\n  si nel\n    contame 1\n  ya estuvo\n  contame 2\nya estuvo", "2");
    /* 'devolveme' dentro de un si termina la chamba */
    verificar_salida("chamba factorial(n)\n  si n <= 1\n    devolveme 1\n  ya estuvo\n"
                     "  devolveme n * factorial(n - 1)\nya estuvo\ncontame factorial(5)", "120");
    /* Una variable que cambia de tipo dentro del si queda dinámica: no hay error semántico falso */
    verificar_salida("fijate que x es 1\nsi nel\n  ponele \"a\" a x\nya estuvo\ncontame x + 1", "2");
    /* Una variable declarada en un si que no se cumplió no existe */
    verificar_salida("si nel\n  fijate que v es 1\nya estuvo\ncontame v",
                     "ERROR: la variable 'v' no existe (¿se declaró dentro de un 'si' que no se cumplió?)");
    /* La condición dinámica se revisa al ejecutar */
    verificar_salida("chamba f(c)\n  si c\n    contame 1\n  ya estuvo\nya estuvo\nf(5)",
                     "ERROR: la condición del 'si' debe dar simon o nel, pero dio un valor de tipo cabal");

    /* Errores */
    verificar_error("fijate que x = 5", FASE_LEXICA);
    verificar_error("contame 1 ! 2", FASE_LEXICA);
    verificar_error("si 1 >\nya estuvo", FASE_SINTACTICA);
    verificar_error("si 1 > 2\n  contame 1", FASE_SINTACTICA);
    verificar_error("si 1 > 2 contame 1\nya estuvo", FASE_SINTACTICA);
    verificar_error("contame 1 < 2 < 3", FASE_SINTACTICA);
    verificar_error("si simon\n  chamba f()\n  ya estuvo\nya estuvo", FASE_SINTACTICA);
    verificar_error("fijate que si es 1", FASE_SINTACTICA);
    verificar_error("si 5\nya estuvo", FASE_SEMANTICA);
    verificar_error("contame \"a\" < 1", FASE_SEMANTICA);
    verificar_error("si simon\n  devolveme 1\nya estuvo", FASE_SEMANTICA);
}

static void pruebas_chorizos(void) {
    /* Crear, leer y mostrar */
    verificar_salida("fijate que n es [90, 85, 70]\ncontame n", "[90, 85, 70]");
    verificar_salida("fijate que n es [90, 85, 70]\ncontame n[0] + n[2]", "160");
    verificar_salida("fijate que n es []\nque onda n\ncontame cuantos n", "chorizo|0");
    verificar_salida("contame [\"Ana\", 2.5, simon, ni maiz, [1]]", "[\"Ana\", 2.5, simon, ni maiz, [1]]");
    verificar_salida("fijate que m es [[1, 2], [3, 4]]\ncontame m[1][0]", "3");
    verificar_salida("fijate que n es [1, 2]\ncontame n[1] -1", "1");
    /* ponele a una posición, metele y cuantos */
    verificar_salida("fijate que n es [1, 2]\nponele 9 a n[0]\nmetele 3 a n\ncontame n\ncontame cuantos n + 1",
                     "[9, 2, 3]|4");
    verificar_salida("contame cuantos \"año\"", "3");
    /* Comparación y unión con chismes */
    verificar_salida("contame [1, 2] == [1, 2.0]", "simon");
    verificar_salida("contame [1, 2] != [2, 1]", "simon");
    verificar_salida("contame \"lista: \" + [1, 2]", "lista: [1, 2]");
    /* Se copian completos: cambiar la copia no cambia el original */
    verificar_salida("fijate que x es [1]\nfijate que z es x\nmetele 2 a z\ncontame x\ncontame z", "[1]|[1, 2]");
    /* Una chamba recibe un chorizo y lo recorre */
    verificar_salida("chamba suma(l, i)\n  si i >= cuantos l\n    devolveme 0\n  ya estuvo\n"
                     "  devolveme l[i] + suma(l, i + 1)\nya estuvo\ncontame suma([1, 2, 3], 0)", "6");

    /* Errores de ejecución */
    verificar_salida("fijate que n es [1, 2]\ncontame n[2]",
                     "ERROR: la posición 2 no existe: el chorizo tiene 2 valor(es), en las posiciones 0 a 1");
    verificar_salida("fijate que n es []\nponele 1 a n[0]", "ERROR: la posición 0 no existe: el chorizo está vacío");
    verificar_salida("chamba f(x)\n  metele 1 a x\n  devolveme x\nya estuvo\nf(5)",
                     "ERROR: 'metele' solo funciona con un chorizo, pero 'x' es de tipo cabal");

    /* Errores */
    verificar_error("contame [1, 2", FASE_SINTACTICA);
    verificar_error("contame [1 2]", FASE_SINTACTICA);
    verificar_error("fijate que n es [1]\ncontame n[0", FASE_SINTACTICA);
    verificar_error("fijate que n es [1]\nmetele 2 n", FASE_SINTACTICA);
    verificar_error("fijate que metele es 1", FASE_SINTACTICA);
    verificar_error("fijate que n es 5\ncontame n[0]", FASE_SEMANTICA);
    verificar_error("fijate que n es [1]\ncontame n[\"a\"]", FASE_SEMANTICA);
    verificar_error("fijate que n es 5\nmetele 1 a n", FASE_SEMANTICA);
    verificar_error("metele 1 a n", FASE_SEMANTICA);
    verificar_error("contame cuantos 5", FASE_SEMANTICA);
    verificar_error("contame [1] - [1]", FASE_SEMANTICA);
    verificar_error("fijate que n es [1]\nchamba f()\n  metele 2 a n\nya estuvo", FASE_SEMANTICA);
}

static void verificar_con_respuestas(const char *fuente, const char *respuestas, const char *esperada) {
    char salida[1024];
    int ok = ejecutar_con(fuente, respuestas, salida);
    VERIFICAR(ok && strcmp(salida, esperada) == 0, "'%s' → se esperaba '%s', salió '%s'", fuente, esperada, salida);
}

static void pruebas_sino(void) {
    verificar_salida("si 1 > 2\n  contame 1\nsino\n  contame 2\nya estuvo", "2");
    verificar_salida("si 3 > 2\n  contame 1\nsino\n  contame 2\nya estuvo", "1");
    /* 'sino si' encadena preguntas y comparte el 'ya estuvo' */
    const char *nota = "chamba letra(n)\n  si n >= 90\n    devolveme \"A\"\n  sino si n >= 60\n    devolveme \"B\"\n"
                       "  sino\n    devolveme \"F\"\n  ya estuvo\nya estuvo\n"
                       "contame letra(95) + letra(70) + letra(10)";
    verificar_salida(nota, "ABF");
    verificar_salida("si nel\n  contame 1\nsino si nel\n  contame 2\nya estuvo\ncontame 3", "3");
    /* Un 'sino' dentro de un 'si' de adentro es de ese 'si' */
    verificar_salida("si simon\n  si nel\n    contame 1\n  sino\n    contame 2\n  ya estuvo\nsino\n  contame 3\n"
                     "ya estuvo", "2");
    /* Una variable que cambia de tipo en el sino queda dinámica */
    verificar_salida("fijate que x es 1\nsi simon\n  contame 0\nsino\n  ponele \"a\" a x\nya estuvo\ncontame x + 1",
                     "0|2");

    verificar_error("sino\n  contame 1\nya estuvo", FASE_SINTACTICA);
    verificar_error("si simon\n  contame 1\nsino\n  contame 2\nsino\n  contame 3\nya estuvo", FASE_SINTACTICA);
    verificar_error("si simon\n  contame 1\nsino contame 2\nya estuvo", FASE_SINTACTICA);
    verificar_error("dale i de 1 hasta 2\n  contame 1\nsino\n  contame 2\nya estuvo", FASE_SINTACTICA);
    verificar_error("si simon\n  contame 1\nsino si 5\n  contame 2\nya estuvo", FASE_SEMANTICA);
}

static void pruebas_ciclos(void) {
    /* dale: los dos límites se incluyen */
    verificar_salida("dale i de 1 hasta 3\n  contame i\nya estuvo", "1|2|3");
    verificar_salida("dale i de 10 hasta 0 de a -5\n  contame i\nya estuvo", "10|5|0");
    verificar_salida("dale i de 0 hasta 9 de a 4\n  contame i\nya estuvo", "0|4|8");
    verificar_salida("dale i de 3 hasta 1\n  contame i\nya estuvo\ncontame \"fin\"", "fin");
    /* Recorrer un chorizo */
    verificar_salida("fijate que n es [4, 5, 6]\nfijate que s es 0\ndale i de 0 hasta cuantos n - 1\n"
                     "  ponele s + n[i] a s\nya estuvo\ncontame s", "15");
    verificar_salida("fijate que n es []\ndale i de 0 hasta cuantos n - 1\n  contame n[i]\nya estuvo\ncontame 0", "0");
    /* La variable que cuenta puede existir antes, y cambiarla en el cuerpo no cambia la cuenta */
    verificar_salida("fijate que i es \"x\"\ndale i de 1 hasta 2\n  ponele 100 a i\nya estuvo\ncontame i", "100");
    verificar_salida("dale i de 1 hasta 2\n  contame i\nya estuvo\ndale i de 5 hasta 5\n  contame i\nya estuvo",
                     "1|2|5");
    /* Ciclos uno dentro de otro, y una declaración dentro del cuerpo */
    verificar_salida("dale i de 1 hasta 2\n  dale j de 1 hasta 2\n    fijate que p es i * j\n    contame p\n"
                     "  ya estuvo\nya estuvo", "1|2|2|4");
    /* Dentro de una chamba, y con devolveme */
    verificar_salida("chamba buscar(l, x)\n  dale i de 0 hasta cuantos l - 1\n    si l[i] == x\n      devolveme i\n"
                     "    ya estuvo\n  ya estuvo\n  devolveme -1\nya estuvo\ncontame buscar([5, 7, 9], 9)\n"
                     "contame buscar([5], 1)", "2|-1");
    /* mientras */
    verificar_salida("fijate que n es 1\nmientras n < 20\n  ponele n * 3 a n\nya estuvo\ncontame n", "27");
    verificar_salida("mientras nel\n  contame 1\nya estuvo\ncontame 2", "2");

    /* Errores de ejecución */
    verificar_salida("dale i de 1 hasta 5 de a 0\n  contame i\nya estuvo",
                     "ERROR: el paso del 'dale' no puede ser 0: nunca llegaría al final");
    verificar_salida("chamba f(x)\n  dale i de 1 hasta x\n  ya estuvo\nya estuvo\nf(2.5)",
                     "ERROR: el fin ('hasta') del 'dale' debe ser un cabal, pero es de tipo con vuelto");
    verificar_salida("chamba f(x)\n  mientras x\n  ya estuvo\nya estuvo\nf(1)",
                     "ERROR: la condición del 'mientras' debe dar simon o nel, pero dio un valor de tipo cabal");

    /* Errores */
    verificar_error("dale i 1 hasta 3\nya estuvo", FASE_SINTACTICA);
    verificar_error("dale i de 1 a 3\nya estuvo", FASE_SINTACTICA);
    verificar_error("dale i de 1 hasta 3 de 2\nya estuvo", FASE_SINTACTICA);
    verificar_error("dale i de 1 hasta 3\n  contame i", FASE_SINTACTICA);
    verificar_error("dale de de 1 hasta 3\nya estuvo", FASE_SINTACTICA);
    verificar_error("mientras simon contame 1\nya estuvo", FASE_SINTACTICA);
    verificar_error("dale i de 1 hasta 2\n  chamba f()\n  ya estuvo\nya estuvo", FASE_SINTACTICA);
    verificar_error("fijate que hasta es 1", FASE_SINTACTICA);
    verificar_error("dale i de 1 hasta \"3\"\nya estuvo", FASE_SEMANTICA);
    verificar_error("dale i de 1.5 hasta 3\nya estuvo", FASE_SEMANTICA);
    verificar_error("mientras 1\nya estuvo", FASE_SEMANTICA);
    verificar_error("chamba f()\nya estuvo\ndale f de 1 hasta 2\nya estuvo", FASE_SEMANTICA);
}

static void pruebas_operadores(void) {
    /* Residuo */
    verificar_salida("contame 7 % 2\ncontame 8 % 2\ncontame 2 + 7 % 4", "1|0|5");
    verificar_salida("contame 7.5 % 2", "1.5");
    verificar_salida("contame 5 % 0", "ERROR: residuo ('%') de una división entre cero");
    verificar_error("contame \"a\" % 2", FASE_SEMANTICA);
    /* y / o, con 'y' antes que 'o' */
    verificar_salida("contame 1 < 2 y 2 < 3\ncontame 1 > 2 y 2 < 3", "simon|nel");
    verificar_salida("contame 1 > 2 o 2 < 3\ncontame nel o nel", "simon|nel");
    verificar_salida("contame simon o simon y nel", "simon");
    verificar_salida("contame (simon o simon) y nel", "nel");
    /* El lado derecho solo se evalúa si hace falta */
    verificar_salida("fijate que l es [1]\nfijate que i es 3\ncontame i < cuantos l y l[i] > 0", "nel");
    verificar_salida("fijate que l es [1]\nfijate que i es 3\ncontame i >= cuantos l o l[i] > 0", "simon");
    verificar_error("contame 1 y simon", FASE_SEMANTICA);
    verificar_error("chamba f(x)\n  devolveme x y 5\nya estuvo", FASE_SEMANTICA);
    verificar_error("contame simon y", FASE_SINTACTICA);
    verificar_salida("chamba f(x)\n  devolveme x o nel\nya estuvo\ncontame f(3)",
                     "ERROR: no se puede usar 'o' entre un cabal y un simonel; 'y' y 'o' solo unen simon o nel, por "
                     "ejemplo 'edad >= 18 y edad < 65'");
    /* que onda como valor */
    verificar_salida("fijate que x es 2.5\ncontame \"tipo: \" + que onda x", "tipo: con vuelto");
    verificar_salida("fijate que x es 1\ncontame que onda x == \"cabal\"", "simon");
    verificar_error("contame que onda nada", FASE_SEMANTICA);
}

static void pruebas_preguntame(void) {
    /* Convierte lo que se escribe: números a cabal o con vuelto, lo demás a chisme */
    const char *tipos = "fijate que x\ndale i de 1 hasta 5\n  preguntame \"? \" a x\n  que onda x\nya estuvo";
    verificar_con_respuestas(tipos, "42\n-3.5\nAna\n  7  \n1.2.3", "cabal|con vuelto|chisme|cabal|chisme");
    verificar_con_respuestas("fijate que x\npreguntame \"Nota: \" a x\ncontame x + 1", "59", "60");
    verificar_con_respuestas("fijate que x\npreguntame \"Nombre: \" a x\ncontame \"Hola, \" + x", "Ana", "Hola, Ana");
    verificar_con_respuestas("fijate que x\npreguntame \"? \" a x\ncontame cuantos x", "", "0");
    /* Dentro de una chamba, en una variable local */
    verificar_con_respuestas("chamba pedir(p)\n  fijate que r\n  preguntame p a r\n  devolveme r * 2\nya estuvo\n"
                             "contame pedir(\"? \") + pedir(\"? \")", "1\n2", "6");
    verificar_con_respuestas("fijate que x\npreguntame \"? \" a x\npreguntame \"? \" a x", "1",
                             "ERROR: 'preguntame' esperaba una respuesta, pero ya no hay más entrada");

    verificar_error("preguntame \"? \" a nada", FASE_SEMANTICA);
    verificar_error("fijate que x\nchamba f()\n  preguntame \"? \" a x\nya estuvo", FASE_SEMANTICA);
    verificar_error("fijate que x\npreguntame a x", FASE_SINTACTICA);
    verificar_error("fijate que x\npreguntame \"? \" x", FASE_SINTACTICA);
}

/* Lee un archivo completo; NULL (con fallo) si no existe */
static char *leer_archivo(const char *ruta) {
    FILE *f = fopen(ruta, "rb");
    VERIFICAR(f != NULL, "no se encontró %s (ejecute desde la carpeta del proyecto)", ruta);
    if (!f) return NULL;
    static char fuente[16384];
    size_t n = fread(fuente, 1, sizeof fuente - 1, f);
    fuente[n] = '\0';
    fclose(f);
    return fuente;
}

/* Los ejercicios de ejercicios/ con las respuestas de ejercicios/entradas/: la salida debe
 * terminar con `final` */
static void prueba_ejercicio(const char *programa, const char *entrada, const char *final) {
    static char fuente[16384], respuestas[4096], salida[16384];
    char *texto = leer_archivo(programa);
    if (!texto) return;
    snprintf(fuente, sizeof fuente, "%s", texto);
    respuestas[0] = '\0';
    if (entrada) {
        texto = leer_archivo(entrada);
        if (!texto) return;
        snprintf(respuestas, sizeof respuestas, "%s", texto);
    }
    int ok = ejecutar_con(fuente, entrada ? respuestas : NULL, salida);
    size_t ls = strlen(salida), lf = strlen(final);
    VERIFICAR(ok && ls >= lf && strcmp(salida + ls - lf, final) == 0, "%s → se esperaba que terminara en '%s', salió '%s'",
              programa, final, salida);
}

/* Los programas de ejemplos/ deben dar la salida que dicen sus comentarios */
static void prueba_ejemplo(const char *ruta, const char *esperada) {
    FILE *f = fopen(ruta, "rb");
    VERIFICAR(f != NULL, "no se encontró %s (ejecute desde la carpeta del proyecto)", ruta);
    if (!f) return;
    char fuente[4096];
    size_t n = fread(fuente, 1, sizeof fuente - 1, f);
    fuente[n] = '\0';
    fclose(f);
    verificar_salida(fuente, esperada);
}

int main(void) {
    pruebas_declaracion();
    pruebas_asignacion();
    pruebas_tipos();
    pruebas_expresiones();
    pruebas_chambas();
    pruebas_si();
    pruebas_chorizos();
    pruebas_sino();
    pruebas_ciclos();
    pruebas_operadores();
    pruebas_preguntame();
    prueba_ejemplo("ejemplos/chambas.rp", "resultado calculado|22");
    prueba_ejemplo("ejemplos/si.rp", "Es mayor de edad|120");
    prueba_ejemplo("ejemplos/chorizos.rp", "[90, 85, 70]|90|[90, 95, 70, 60]|4|chorizo|2|Total: 315");
    prueba_ejercicio("ejercicios/1_calificaciones.rp", "ejercicios/entradas/1_calificaciones.txt",
                     "Notas ingresadas:  [85, 59, 100, 40.5, 72]|Promedio general:  71.3|Aprobados (>= 60): 3|"
                     "Reprobados (< 60): 2");
    prueba_ejercicio("ejercicios/2_mayor_menor.rp", NULL,
                     "El mayor es 91 y está en el índice 6|El menor es 4 y está en el índice 7");
    prueba_ejercicio("ejercicios/3_pares_impares.rp", "ejercicios/entradas/3_pares_impares.txt",
                     "Cantidad de pares:   4|Cantidad de impares: 4|Suma de los pares:   26");
    prueba_ejercicio("ejercicios/4_invertir.rp", "ejercicios/entradas/4_invertir.txt",
                     "Invertido: [\"cielo\", 2.5, \"mar\", 3, \"luna\", \"sol\"]|"
                     "Invertido en el mismo chorizo: [\"cielo\", 2.5, \"mar\", 3, \"luna\", \"sol\"]");
    prueba_ejercicio("ejercicios/5_invitados.rp", "ejercicios/entradas/5_invitados.txt",
                     "Acceso permitido. Su asiento es el número 5");
    prueba_ejercicio("ejercicios/5_invitados.rp", NULL, "ERROR: 'preguntame' esperaba una respuesta, pero ya no hay "
                     "más entrada");
    prueba_ejercicio("ejercicios/6_punto_de_venta.rp", "ejercicios/entradas/6_punto_de_venta.txt",
                     "Leche  $2.00|Total a pagar: $12.50");
    prueba_ejercicio("ejercicios/7_atm.rp", "ejercicios/entradas/7_atm.txt",
                     "4. Salir|   Saldo actual: $1249.25||1. Consultar saldo|2. Depositar dinero|3. Retirar dinero|"
                     "4. Salir|   Opción no válida: escriba un número del 1 al 4.|Gracias por usar el cajero RP. ¡Feliz día!");
    prueba_ejercicio("ejercicios/7_atm.rp", "ejercicios/entradas/7_atm_bloqueo.txt",
                     "Le quedan 1 intento(s).|   PIN incorrecto. Cuenta bloqueada: se agotaron los 3 intentos.");
    printf("%d de %d pruebas pasaron\n", total - fallos, total);
    return fallos ? 1 : 0;
}
