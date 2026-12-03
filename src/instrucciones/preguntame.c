/* PREGUNTAME:  preguntame "¿Cuál es su nota? " a nota
 *
 * Muestra la pregunta, espera que el usuario escriba algo en el teclado y lo
 * guarda en la variable. Si lo escrito es un número se guarda como cabal o con
 * vuelto; si no, como chisme. Equivale a 'nota = input("...")' en Python, pero
 * convirtiendo los números solo.
 */
#include "instrucciones/instrucciones.h"

#include <ctype.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

#include "base/util.h"

/* Sintaxis:  preguntame → 'preguntame' expresion 'a' IDENT */
Nodo *parsear_preguntame(Parser *p) {
    return instruccion_valor_a_nombre(p, NODO_PREGUNTAME);
}

/* Semántica: la variable debe poder cambiarse; su tipo se sabe hasta que el usuario responda */
void verificar_preguntame(Semantico *sem, Nodo *nodo) {
    tipo_expresion(sem, nodo->valor);  /* la pregunta puede ser cualquier valor: se muestra como texto */
    Simbolo *s = variable_a_cambiar(sem, nodo->nombre, nodo->linea, "preguntame");
    if (!s) return;
    anotar(nodo, RP_DESCONOCIDO);
    cambiar_tipo(s, RP_DESCONOCIDO, nodo->linea);
}

/* 1 si `s` es un número: un '-' opcional, dígitos y, si tiene punto, dígitos después */
static int parece_numero(const char *s, int *con_punto) {
    *con_punto = 0;
    if (*s == '-') s++;
    if (!isdigit((unsigned char)*s)) return 0;
    while (isdigit((unsigned char)*s)) s++;
    if (*s == '.') {
        *con_punto = 1;
        s++;
        if (!isdigit((unsigned char)*s)) return 0;
        while (isdigit((unsigned char)*s)) s++;
    }
    return *s == '\0';
}

/* Convierte lo que escribió el usuario: "85" → cabal, "2.5" → con vuelto, lo demás → chisme */
static ValorRP convertir_respuesta(char *texto) {
    /* Se quitan los espacios de los lados */
    while (isspace((unsigned char)*texto)) texto++;
    size_t n = strlen(texto);
    while (n > 0 && isspace((unsigned char)texto[n - 1])) texto[--n] = '\0';

    ValorRP v;
    int con_punto;
    if (parece_numero(texto, &con_punto)) {
        if (con_punto) {
            v.tipo = RP_CON_VUELTO;
            v.dato.con_vuelto = strtod(texto, NULL);
            return v;
        }
        errno = 0;
        long long cabal = strtoll(texto, NULL, 10);
        if (errno != ERANGE) {
            v.tipo = RP_CABAL;
            v.dato.cabal = cabal;
            return v;
        }
    }
    v.tipo = RP_CHISME;
    v.dato.chisme = xstrdup(texto);
    return v;
}

/* Ejecución: muestra la pregunta, lee la respuesta y la guarda en la variable */
void ejecutar_preguntame(Interprete *in, const Nodo *nodo) {
    ValorRP pregunta = evaluar(in, nodo->valor);
    if (in->hay_error) {
        valor_liberar(&pregunta);
        return;
    }
    char texto[512], respuesta[1024];
    valor_texto(&pregunta, texto, sizeof texto);
    int leyo = in->preguntar(in->contexto_pregunta, pregunta.tipo == RP_CHISME ? pregunta.dato.chisme : texto,
                             respuesta, sizeof respuesta);
    valor_liberar(&pregunta);
    if (!leyo) {
        error_ejecucion(in, nodo->linea, "'preguntame' esperaba una respuesta, pero ya no hay más entrada");
        return;
    }

    Celda *c = buscar_variable(in, nodo->nombre);
    if (!c) {
        error_ejecucion(in, nodo->linea, NO_EXISTE, nodo->nombre);
        return;
    }
    valor_liberar(&c->valor);
    c->valor = convertir_respuesta(respuesta);
}
