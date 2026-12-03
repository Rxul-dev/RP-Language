/* CICLOS: repiten un bloque.
 *
 *     dale i de 0 hasta 4               for i in range(0, 5):        (cuenta 0, 1, 2, 3, 4)
 *         contame i                         print(i)
 *     ya estuvo
 *
 *     dale i de 10 hasta 0 de a -2      for i in range(10, -1, -2):  (cuenta 10, 8, 6, 4, 2, 0)
 *
 *     mientras intentos < 3             while intentos < 3:
 *         ponele intentos + 1 a intentos    intentos = intentos + 1
 *     ya estuvo
 *
 * En 'dale' los dos límites se incluyen: 'de 1 hasta 5' cuenta 1, 2, 3, 4 y 5.
 * Para recorrer un chorizo: 'dale i de 0 hasta cuantos notas - 1'.
 */
#include "instrucciones/instrucciones.h"

#include <stdio.h>

/* ============================================================ dale i de 0 hasta 9 */

/* Sintaxis:  dale → 'dale' IDENT 'de' expresion 'hasta' expresion [ 'de' 'a' expresion ] SALTO bloque */
Nodo *parsear_dale(Parser *p) {
    const Token *inicio = avanzar(p);
    char buf[200];
    Nodo *n = NULL;

    const Token *nombre = leer_nombre(p, "variable", "después de 'dale' (la que va contando)");
    if (!nombre) goto error;
    n = nodo_con_nombre(NODO_DALE, inicio->linea, nombre->lexema);

    if (!verificar(p, TK_DE)) {
        error_en(p, actual(p), "falta 'de': la forma es 'dale %s de <inicio> hasta <fin>' (se encontró %s)",
                 nombre->lexema, describir(actual(p), buf, sizeof buf));
        goto error;
    }
    avanzar(p);
    n->valor = parsear_expresion(p, "después de 'de'");
    if (!n->valor) goto error;

    if (!verificar(p, TK_HASTA)) {
        error_en(p, actual(p), "falta 'hasta': la forma es 'dale %s de <inicio> hasta <fin>' (se encontró %s)",
                 nombre->lexema, describir(actual(p), buf, sizeof buf));
        goto error;
    }
    avanzar(p);
    n->hasta = parsear_expresion(p, "después de 'hasta'");
    if (!n->hasta) goto error;

    if (verificar(p, TK_DE)) {
        avanzar(p);
        if (!verificar(p, TK_A)) {
            error_en(p, actual(p), "para indicar de cuánto en cuánto se cuenta escriba 'de a <número>', por "
                     "ejemplo 'de a 2' (se encontró %s)", describir(actual(p), buf, sizeof buf));
            goto error;
        }
        avanzar(p);
        n->paso = parsear_expresion(p, "después de 'de a'");
        if (!n->paso) goto error;
    }

    if (cuerpo_de_bloque(p, n, "dale", inicio->linea)) return n;
    ast_liberar(n);
    return NULL;

error:
    ast_liberar(n);
    saltar_bloque(p);
    return NULL;
}

static void revisar_cabal(Semantico *sem, Nodo *valor, int linea, const char *que) {
    TipoRP tipo = tipo_expresion(sem, valor);
    if (tipo != RP_DESCONOCIDO && tipo != RP_CABAL)
        error_semantico(sem, linea, "%s del 'dale' debe ser un cabal, pero es de tipo %s", que, tipo_rp_nombre(tipo));
}

/* Semántica: los límites son cabales; la variable que cuenta se crea si no existe en este ámbito */
void verificar_dale(Semantico *sem, Nodo *nodo) {
    revisar_cabal(sem, nodo->valor, nodo->linea, "el inicio ('de')");
    revisar_cabal(sem, nodo->hasta, nodo->linea, "el fin ('hasta')");
    if (nodo->paso) revisar_cabal(sem, nodo->paso, nodo->linea, "el paso ('de a')");

    Simbolo *s = ts_buscar_en_ambito(sem->tabla, nodo->nombre);
    if (s && s->clase == SIM_CHAMBA) {
        error_semantico(sem, nodo->linea, "'%s' es una chamba; el 'dale' necesita una variable para contar",
                        nodo->nombre);
    } else if (s) {
        cambiar_tipo(s, RP_CABAL, nodo->linea);
    } else {
        ts_declarar(sem->tabla, nodo->nombre, RP_CABAL, nodo->linea);
    }
    anotar(nodo, RP_CABAL);
    analizar_cuerpos_opcionales(sem, nodo, NULL);
}

/* Evalúa un límite del 'dale'; 0 (con error) si no es un cabal */
static int limite(Interprete *in, const Nodo *valor, int linea, const char *que, long long *destino) {
    ValorRP v = evaluar(in, valor);
    if (in->hay_error) {
        valor_liberar(&v);
        return 0;
    }
    if (v.tipo != RP_CABAL) {
        error_ejecucion(in, linea, "%s del 'dale' debe ser un cabal, pero es de tipo %s", que, tipo_rp_nombre(v.tipo));
        valor_liberar(&v);
        return 0;
    }
    *destino = v.dato.cabal;
    return 1;
}

/* Ejecución: los límites se calculan una sola vez, al empezar */
void ejecutar_dale(Interprete *in, const Nodo *nodo) {
    long long desde, hasta, paso = 1;
    if (!limite(in, nodo->valor, nodo->linea, "el inicio ('de')", &desde)) return;
    if (!limite(in, nodo->hasta, nodo->linea, "el fin ('hasta')", &hasta)) return;
    if (nodo->paso && !limite(in, nodo->paso, nodo->linea, "el paso ('de a')", &paso)) return;
    if (paso == 0) {
        error_ejecucion(in, nodo->linea, "el paso del 'dale' no puede ser 0: nunca llegaría al final");
        return;
    }

    /* La celda se guarda por su posición: la memoria puede moverse cuando el cuerpo crea variables */
    Celda *c = buscar_en_marco(in, nodo->nombre);
    if (!c) c = nueva_celda(in, nodo->nombre);
    int celda = (int)(c - in->memoria);
    valor_liberar(&c->valor);
    c->valor = (ValorRP){.tipo = RP_CABAL, .dato.cabal = desde};

    for (long long i = desde; paso > 0 ? i <= hasta : i >= hasta; i += paso) {
        ValorRP *v = &in->memoria[celda].valor;
        valor_liberar(v);  /* el cuerpo pudo haberle puesto otro valor */
        *v = (ValorRP){.tipo = RP_CABAL, .dato.cabal = i};
        ejecutar_cuerpo(in, nodo);
        if (in->devolviendo || in->hay_error) return;
    }
}

/* ============================================================ mientras x < 10 */

/* Sintaxis:  mientras → 'mientras' expresion SALTO bloque */
Nodo *parsear_mientras(Parser *p) {
    const Token *inicio = avanzar(p);
    Nodo *condicion = parsear_expresion(p, "después de 'mientras'");
    if (!condicion) {
        saltar_bloque(p);
        return NULL;
    }
    Nodo *n = nodo_nuevo(NODO_MIENTRAS, inicio->linea);
    n->valor = condicion;
    if (cuerpo_de_bloque(p, n, "mientras", inicio->linea)) return n;
    ast_liberar(n);
    return NULL;
}

/* Semántica: la condición debe dar simon o nel */
void verificar_mientras(Semantico *sem, Nodo *nodo) {
    TipoRP tipo = tipo_expresion(sem, nodo->valor);
    if (tipo != RP_DESCONOCIDO && tipo != RP_SIMONEL)
        error_semantico(sem, nodo->linea, "la condición del 'mientras' debe dar simon o nel, pero da un valor de "
                        "tipo %s; use una comparación, por ejemplo 'intentos < 3'", tipo_rp_nombre(tipo));
    analizar_cuerpos_opcionales(sem, nodo, NULL);
}

/* Ejecución: revisa la condición antes de cada vuelta */
void ejecutar_mientras(Interprete *in, const Nodo *nodo) {
    for (;;) {
        ValorRP condicion = evaluar(in, nodo->valor);
        if (in->hay_error) {
            valor_liberar(&condicion);
            return;
        }
        if (condicion.tipo != RP_SIMONEL) {
            error_ejecucion(in, nodo->linea, "la condición del 'mientras' debe dar simon o nel, pero dio un valor "
                            "de tipo %s", tipo_rp_nombre(condicion.tipo));
            valor_liberar(&condicion);
            return;
        }
        if (!condicion.dato.simonel) return;
        ejecutar_cuerpo(in, nodo);
        if (in->devolviendo || in->hay_error) return;
    }
}
