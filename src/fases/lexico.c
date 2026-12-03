/* ANALIZADOR LÉXICO (fase 1)
 *
 * ¿Qué hace?
 *   Lee el programa letra por letra y lo parte en piezas llamadas "tokens",
 *   igual que al leer una oración uno separa las palabras. Por ejemplo:
 *
 *       fijate que edad es 19
 *       →  FIJATE  QUE  IDENT(edad)  ES  CABAL(19)  SALTO
 *
 *   Si encuentra algo que no es parte de RP (como '@' o '2do'), lo anota
 *   como error y sigue leyendo.
 *
 * ¿Cómo está ordenado este archivo?
 *   1. Las TABLAS de lo que RP reconoce: palabras reservadas y símbolos.
 *      Para agregar una palabra o un símbolo nuevo basta con agregar una línea
 *      aquí (y su token en token.h).
 *   2. Funciones pequeñas para reconocer letras y dígitos.
 *   3. Una función por cada clase de token: nombres, números, chismes, símbolos.
 *   4. lexico_analizar(): el ciclo principal que lo une todo.
 */
#include "fases/lexico.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>

#include "base/util.h"

/* ============================================================ 1. TABLAS */

typedef struct {
    const char *texto;  /* cómo se escribe en RP  */
    TipoToken token;    /* el token que produce   */
} Regla;

/* Palabras reservadas: no se pueden usar como nombres de variables */
static const Regla PALABRAS[] = {
    {"fijate",    TK_FIJATE},     /* fijate que edad es 19        */
    {"que",       TK_QUE},
    {"es",        TK_ES},
    {"ponele",    TK_PONELE},     /* ponele 20 a edad             */
    {"a",         TK_A},
    {"onda",      TK_ONDA},       /* que onda edad                */
    {"simon",     TK_SIMON},      /* verdadero                    */
    {"nel",       TK_NEL},        /* falso                        */
    {"ni",        TK_NI},         /* ni maiz = sin valor          */
    {"maiz",      TK_MAIZ},
    {"contame",   TK_CONTAME},    /* contame edad                 */
    {"chamba",    TK_CHAMBA},     /* chamba sumar(x, y)           */
    {"devolveme", TK_DEVOLVEME},  /* devolveme x + y              */
    {"si",        TK_SI},         /* si edad >= 18                */
    {"ya",        TK_YA},         /* ya estuvo = fin del bloque   */
    {"estuvo",    TK_ESTUVO},
    {"metele",    TK_METELE},     /* metele 4 a notas             */
    {"cuantos",   TK_CUANTOS},    /* cuantos notas                */
    {"sino",      TK_SINO},       /* si ... sino ... ya estuvo    */
    {"dale",      TK_DALE},       /* dale i de 1 hasta 10 de a 2  */
    {"de",        TK_DE},
    {"hasta",     TK_HASTA},
    {"mientras",  TK_MIENTRAS},   /* mientras x < 10              */
    {"preguntame", TK_PREGUNTAME}, /* preguntame "Edad: " a edad  */
    {"y",         TK_Y},          /* x > 0 y x < 10               */
    {"o",         TK_O},          /* x < 0 o x > 10               */
};

/* Símbolos permitidos. Los de dos caracteres van primero: así "<=" no se lee como "<" y "=" */
static const Regla SIMBOLOS[] = {
    {"==", TK_IGUAL},
    {"!=", TK_DISTINTO},
    {"<=", TK_MENOR_IGUAL},
    {">=", TK_MAYOR_IGUAL},
    {"<", TK_MENOR},
    {">", TK_MAYOR},
    {"(", TK_PAR_ABRE},
    {")", TK_PAR_CIERRA},
    {"[", TK_CORCHETE_ABRE},
    {"]", TK_CORCHETE_CIERRA},
    {",", TK_COMA},
    {"+", TK_MAS},
    {"-", TK_MENOS},
    {"*", TK_POR},
    {"/", TK_ENTRE},
    {"%", TK_RESTO},
};

/* Símbolos que la gente suele escribir por costumbre de otros lenguajes;
 * en vez de solo decir "no permitido", se explica qué usar en RP */
static const struct {
    char simbolo;
    const char *mensaje;
} SIMBOLOS_CON_AYUDA[] = {
    {'=', "RP no usa '=' solo; para declarar use 'fijate que <nombre> es <valor>', "
          "para asignar 'ponele <valor> a <nombre>' y para comparar '=='"},
    {'.', "punto suelto: un 'con vuelto' lleva dígitos a ambos lados del punto (ej. 2.5)"},
};

#define CANTIDAD(tabla) (sizeof(tabla) / sizeof((tabla)[0]))

/* ============================================================ estado del lector */

/* Por dónde va leyendo el analizador */
typedef struct {
    const char *fuente;     /* el programa completo */
    size_t pos;             /* posición actual (en bytes) */
    size_t largo;
    int linea;
    int columna;
    ListaTokens *tokens;    /* aquí se van guardando los tokens */
    ListaErrores *errores;  /* y aquí los errores */
} Lexico;

static const char *actual(Lexico *lx) {
    return lx->fuente + lx->pos;
}

/* Avanza `bytes` posiciones, llevando la cuenta de la línea y la columna */
static void avanzar(Lexico *lx, size_t bytes) {
    for (size_t i = 0; i < bytes && lx->pos < lx->largo; i++) {
        unsigned char c = (unsigned char)lx->fuente[lx->pos++];
        if (c == '\n') {
            lx->linea++;
            lx->columna = 1;
        } else if ((c & 0xC0) != 0x80) {
            lx->columna++;  /* la columna cuenta letras, no bytes: 'ñ' ocupa 2 bytes pero es 1 letra */
        }
    }
}

/* Guarda un token nuevo en la lista */
static Token *emitir(Lexico *lx, TipoToken tipo, const char *inicio, size_t n, int linea, int columna) {
    ListaTokens *l = lx->tokens;
    l->datos = crecer(l->datos, l->cantidad, &l->capacidad, sizeof *l->datos);
    Token *t = &l->datos[l->cantidad++];
    memset(t, 0, sizeof *t);
    t->tipo = tipo;
    t->lexema = xstrndup(inicio, n);
    t->linea = linea;
    t->columna = columna;
    return t;
}

/* Reporta un error y deja un token ERROR para que el parser no agregue errores en cascada */
static void error_lexico(Lexico *lx, const char *inicio, size_t n, int linea, int columna, const char *formato, ...) {
    emitir(lx, TK_ERROR, inicio, n, linea, columna);
    va_list args;
    va_start(args, formato);
    errores_agregarv(lx->errores, FASE_LEXICA, linea, columna, formato, args);
    va_end(args);
}

/* ============================================================ 2. LETRAS Y DÍGITOS */

static int es_digito(char c) {
    return c >= '0' && c <= '9';
}

/* Cuántos bytes ocupa la letra al inicio de `s` (0 si no es letra).
 * Acepta a-z, A-Z y también á é í ó ú ü ñ con sus mayúsculas (en UTF-8 ocupan 2 bytes). */
static int largo_letra(const char *s) {
    unsigned char c = (unsigned char)s[0];
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) return 1;
    if (c == 0xC3) {
        static const unsigned char segundo_byte[] = {
            0xA1, 0xA9, 0xAD, 0xB3, 0xBA, 0xBC, 0xB1, /* á é í ó ú ü ñ */
            0x81, 0x89, 0x8D, 0x93, 0x9A, 0x9C, 0x91, /* Á É Í Ó Ú Ü Ñ */
        };
        for (size_t i = 0; i < sizeof segundo_byte; i++) {
            if ((unsigned char)s[1] == segundo_byte[i]) return 2;
        }
    }
    return 0;
}

/* Un nombre empieza con letra o '_' ... */
static int largo_inicio_nombre(const char *s) {
    return s[0] == '_' ? 1 : largo_letra(s);
}

/* ... y después puede llevar letras, dígitos o '_' */
static int largo_parte_nombre(const char *s) {
    return es_digito(s[0]) ? 1 : largo_inicio_nombre(s);
}

/* Largo en bytes de una "palabra": letras, dígitos, '_' y, si se pide, también '.' */
static size_t largo_palabra(const char *s, int acepta_punto) {
    size_t n = 0;
    for (;;) {
        int k = largo_parte_nombre(s + n);
        if (k == 0 && acepta_punto && s[n] == '.') k = 1;
        if (k == 0) return n;
        n += (size_t)k;
    }
}

/* Cuántos bytes ocupa un carácter UTF-8, según su primer byte */
static int largo_utf8(const char *s) {
    unsigned char c = (unsigned char)s[0];
    if (c >= 0xF0) return 4;
    if (c >= 0xE0) return 3;
    if (c >= 0xC0) return 2;
    return 1;
}

/* 1 si el byte forma parte de un nombre (incluye los bytes de á, ñ, ...) */
static int es_byte_de_nombre(unsigned char c) {
    return es_digito((char)c) || c == '_' || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c >= 0x80;
}

/* 1 si el último token es un valor (5, x, "hola", ')', ']'...).
 * Sirve para saber qué significa un '-':  'x -7' es una resta, 'es -7' es un número negativo. */
static int anterior_es_valor(const Lexico *lx) {
    if (lx->tokens->cantidad == 0) return 0;
    switch (lx->tokens->datos[lx->tokens->cantidad - 1].tipo) {
        case TK_IDENT: case TK_CABAL: case TK_CON_VUELTO: case TK_CHISME:
        case TK_SIMON: case TK_NEL: case TK_MAIZ: case TK_PAR_CIERRA: case TK_CORCHETE_CIERRA:
            return 1;
        default:
            return 0;
    }
}

/* ============================================================ 3. CADA CLASE DE TOKEN */

/* ---- Nombres y palabras reservadas:  edad, año, fijate, chamba ... */
static void leer_palabra(Lexico *lx, int linea, int columna) {
    const char *inicio = actual(lx);
    size_t n = largo_palabra(inicio, 0);
    avanzar(lx, n);
    Token *t = emitir(lx, TK_IDENT, inicio, n, linea, columna);

    /* Si está en la tabla PALABRAS es una palabra reservada; si no, es un nombre (IDENT) */
    for (size_t i = 0; i < CANTIDAD(PALABRAS); i++) {
        if (strcmp(t->lexema, PALABRAS[i].texto) == 0) t->tipo = PALABRAS[i].token;
    }
}

/* ---- Números:  19, -7 (cabal)  ·  3.5, -0.5 (con vuelto) */

static int es_cabal(const char *s) {
    if (*s == '-') s++;
    if (!es_digito(*s)) return 0;
    while (es_digito(*s)) s++;
    return *s == '\0';
}

static int es_con_vuelto(const char *s) {
    if (*s == '-') s++;
    if (!es_digito(*s)) return 0;
    while (es_digito(*s)) s++;
    if (*s++ != '.' || !es_digito(*s)) return 0;
    while (es_digito(*s)) s++;
    return *s == '\0';
}

/* Explica por qué un número está mal escrito */
static void numero_invalido(Lexico *lx, const char *lexema, size_t n, int linea, int columna) {
    const char *cuerpo = lexema[0] == '-' ? lexema + 1 : lexema;
    int tiene_letra = 0, puntos = 0;
    for (const char *p = cuerpo; *p; p++) {
        if (largo_inicio_nombre(p)) tiene_letra = 1;
        if (*p == '.') puntos++;
    }
    if (tiene_letra && lexema[0] == '-')
        error_lexico(lx, lexema, n, linea, columna, "'%s' no es válido: el '-' no se permite en nombres", lexema);
    else if (tiene_letra)
        error_lexico(lx, lexema, n, linea, columna,
                     "'%s' no es un nombre válido: los nombres no pueden empezar con un dígito", lexema);
    else if (puntos > 1)
        error_lexico(lx, lexema, n, linea, columna, "'%s' no es un número válido: tiene más de un punto", lexema);
    else
        error_lexico(lx, lexema, n, linea, columna,
                     "'%s' no es un número válido: un 'con vuelto' necesita al menos un dígito "
                     "después del punto (ej. 5.0)", lexema);
}

static void leer_numero(Lexico *lx, int linea, int columna) {
    const char *inicio = actual(lx);
    size_t n = inicio[0] == '-' ? 1 : 0;
    /* Se toma la "palabra" completa (2do, 5., 1.2.3) para reportarla en un solo error */
    n += largo_palabra(inicio + n, 1);
    avanzar(lx, n);
    char *lexema = xstrndup(inicio, n);

    if (es_cabal(lexema)) {
        errno = 0;
        long long valor = strtoll(lexema, NULL, 10);
        if (errno == ERANGE)
            error_lexico(lx, lexema, n, linea, columna, "'%s' es demasiado grande para un cabal", lexema);
        else
            emitir(lx, TK_CABAL, lexema, n, linea, columna)->entero = valor;
    } else if (es_con_vuelto(lexema)) {
        emitir(lx, TK_CON_VUELTO, lexema, n, linea, columna)->decimal = strtod(lexema, NULL);
    } else {
        numero_invalido(lx, lexema, n, linea, columna);
    }
    free(lexema);
}

/* ---- Chismes (textos):  "hola"  o  'hola' */
static void leer_chisme(Lexico *lx, int linea, int columna) {
    const char *inicio = actual(lx);
    char comilla = inicio[0];
    size_t n = 1;
    while (inicio[n] != '\0' && inicio[n] != '\n' && inicio[n] != comilla) n++;
    if (inicio[n] == comilla) {
        avanzar(lx, n + 1);
        emitir(lx, TK_CHISME, inicio, n + 1, linea, columna);
    } else {
        avanzar(lx, n);
        error_lexico(lx, inicio, n, linea, columna,
                     "chisme sin cerrar: falta la comilla de cierre %c antes del fin de la línea", comilla);
    }
}

/* ---- Símbolos:  ( ) [ ] , + - * / %  == != < > <= >= */
static void leer_simbolo(Lexico *lx, int linea, int columna) {
    const char *inicio = actual(lx);

    /* Caso especial: 'mi-pisto' parece un nombre con guion. Para restar se dejan espacios: 'mi - pisto' */
    if (inicio[0] == '-' && lx->pos > 0 && es_byte_de_nombre((unsigned char)lx->fuente[lx->pos - 1]) &&
        largo_inicio_nombre(inicio + 1)) {
        avanzar(lx, 1);
        error_lexico(lx, inicio, 1, linea, columna,
                     "el '-' no se permite en nombres; si quiere restar, deje espacios (ej. 'a - b')");
        return;
    }

    /* ¿Está en la tabla SIMBOLOS? */
    for (size_t i = 0; i < CANTIDAD(SIMBOLOS); i++) {
        size_t largo = strlen(SIMBOLOS[i].texto);
        if (strncmp(inicio, SIMBOLOS[i].texto, largo) == 0) {
            avanzar(lx, largo);
            emitir(lx, SIMBOLOS[i].token, inicio, largo, linea, columna);
            return;
        }
    }

    size_t n = (size_t)largo_utf8(inicio);
    if (n > lx->largo - lx->pos) n = lx->largo - lx->pos;
    avanzar(lx, n);
    /* ¿Es uno de los que tienen una explicación especial? */
    for (size_t i = 0; i < CANTIDAD(SIMBOLOS_CON_AYUDA); i++) {
        if (inicio[0] == SIMBOLOS_CON_AYUDA[i].simbolo) {
            error_lexico(lx, inicio, n, linea, columna, "%s", SIMBOLOS_CON_AYUDA[i].mensaje);
            return;
        }
    }
    error_lexico(lx, inicio, n, linea, columna, "símbolo '%.*s' no permitido en RP", (int)n, inicio);
}

/* ============================================================ 4. CICLO PRINCIPAL */

void lexico_analizar(const char *fuente, int linea_inicial, ListaTokens *tokens, ListaErrores *errores) {
    Lexico lx = {fuente, 0, strlen(fuente), linea_inicial, 1, tokens, errores};

    /* Los archivos guardados con el Bloc de notas de Windows pueden empezar con 3 bytes invisibles (BOM) */
    if (strncmp(fuente, "\xEF\xBB\xBF", 3) == 0) lx.pos = 3;

    while (lx.pos < lx.largo) {
        const char *s = actual(&lx);
        int linea = lx.linea, columna = lx.columna;  /* dónde empieza el token */

        if (*s == ' ' || *s == '\t' || *s == '\r') {
            avanzar(&lx, 1);                                   /* espacios: se ignoran */
        } else if (*s == '\n') {
            emitir(&lx, TK_SALTO, "\\n", 2, linea, columna);   /* fin de línea = fin de la instrucción */
            avanzar(&lx, 1);
        } else if (*s == '#') {
            while (lx.pos < lx.largo && *actual(&lx) != '\n') avanzar(&lx, 1);  /* comentario: se ignora */
        } else if (*s == '"' || *s == '\'') {
            leer_chisme(&lx, linea, columna);
        } else if (es_digito(*s) || (*s == '-' && es_digito(s[1]) && !anterior_es_valor(&lx))) {
            leer_numero(&lx, linea, columna);
        } else if (*s == '.' && es_digito(s[1])) {
            size_t n = largo_palabra(s, 1);
            avanzar(&lx, n);
            error_lexico(&lx, s, n, linea, columna,
                         "'%.*s' no es un número válido: un 'con vuelto' necesita al menos un dígito "
                         "antes del punto (ej. 0.5)", (int)n, s);
        } else if (largo_inicio_nombre(s)) {
            leer_palabra(&lx, linea, columna);
        } else {
            leer_simbolo(&lx, linea, columna);
        }
    }

    /* La última instrucción también termina con un fin de línea, aunque el archivo no lo tenga */
    if (tokens->cantidad == 0 || tokens->datos[tokens->cantidad - 1].tipo != TK_SALTO)
        emitir(&lx, TK_SALTO, "\\n", 2, lx.linea, lx.columna);
    emitir(&lx, TK_FIN, "", 0, lx.linea, lx.columna);
}
