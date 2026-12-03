/* SI:  si edad >= 18 ... sino ... ya estuvo
 *
 * Ejecuta las líneas del bloque solo si la condición da simon; si da nel y hay
 * un 'sino', ejecuta las líneas del 'sino'. Un 'sino si <condición>' encadena
 * otra pregunta y comparte el mismo 'ya estuvo':
 *
 *     si nota >= 90              if nota >= 90:
 *         contame "A"                print("A")
 *     sino si nota >= 60         elif nota >= 60:
 *         contame "B"                print("B")
 *     sino                       else:
 *         contame "F"                print("F")
 *     ya estuvo
 */
#include "instrucciones/instrucciones.h"

#include <stdio.h>

static int parsear_sino(Parser *p, Nodo *si, const char *que);

/* Sintaxis:  si → 'si' expresion SALTO { linea } [ 'sino' ( si | SALTO bloque ) | 'ya' 'estuvo' ] */
Nodo *parsear_si(Parser *p) {
    const Token *inicio = avanzar(p);
    char buf[200], que[100];
    Nodo *condicion = parsear_expresion(p, "después de 'si'");
    if (!condicion) {
        saltar_bloque(p);
        return NULL;
    }
    if (!verificar(p, TK_SALTO)) {
        error_en(p, actual(p), "después de la condición del 'si' va un salto de línea; lo que se hace "
                 "se escribe en las líneas siguientes (sobra %s)", describir(actual(p), buf, sizeof buf));
        ast_liberar(condicion);
        saltar_bloque(p);
        return NULL;
    }
    Nodo *n = nodo_nuevo(NODO_SI, inicio->linea);
    n->valor = condicion;

    snprintf(que, sizeof que, "el 'si' de la línea %d", inicio->linea);
    p->bloques_abiertos++;
    int ok = bloque_o_sino(p, n, que);
    if (ok == 2) ok = parsear_sino(p, n, que);
    p->bloques_abiertos--;
    if (ok) return n;
    ast_liberar(n);
    return NULL;
}

/* Lo que sigue a 'sino' (la palabra ya se leyó): otro 'si' que comparte el 'ya estuvo', o un bloque */
static int parsear_sino(Parser *p, Nodo *si, const char *que) {
    char buf[200];
    const Token *palabra = &p->tokens->datos[p->pos - 1];
    si->sino = nodo_nuevo(NODO_SINO, palabra->linea);

    if (verificar(p, TK_SI)) {
        Nodo *otro = parsear_si(p);
        if (!otro) return 0;
        nodo_agregar_sentencia(si->sino, otro);
        return 1;
    }
    if (!verificar(p, TK_SALTO)) {
        error_en(p, actual(p), "después de 'sino' va un salto de línea, o 'sino si <condición>' para preguntar "
                 "otra cosa (sobra %s)", describir(actual(p), buf, sizeof buf));
        saltar_bloque(p);
        return 0;
    }
    return bloque(p, si->sino, que);  /* un segundo 'sino' aquí es un error */
}

/* Semántica: la condición debe dar simon o nel */
void verificar_si(Semantico *sem, Nodo *nodo) {
    TipoRP tipo = tipo_expresion(sem, nodo->valor);
    if (tipo != RP_DESCONOCIDO && tipo != RP_SIMONEL)
        error_semantico(sem, nodo->linea, "la condición del 'si' debe dar simon o nel, pero da un valor de tipo %s; "
                        "use una comparación, por ejemplo 'edad >= 18'", tipo_rp_nombre(tipo));
    analizar_cuerpos_opcionales(sem, nodo, nodo->sino);
}

/* Ejecución: si es simon se ejecuta el cuerpo y si no, el sino; un 'devolveme' adentro termina
 * también la chamba */
void ejecutar_si(Interprete *in, const Nodo *nodo) {
    ValorRP condicion = evaluar(in, nodo->valor);
    if (in->hay_error) {
        valor_liberar(&condicion);
        return;
    }
    if (condicion.tipo != RP_SIMONEL) {
        error_ejecucion(in, nodo->linea, "la condición del 'si' debe dar simon o nel, pero dio un valor "
                        "de tipo %s", tipo_rp_nombre(condicion.tipo));
        valor_liberar(&condicion);
        return;
    }
    if (condicion.dato.simonel)
        ejecutar_cuerpo(in, nodo);
    else if (nodo->sino)
        ejecutar_cuerpo(in, nodo->sino);
}
