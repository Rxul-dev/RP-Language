/* VALORES DE RP
 *
 * ¿Qué hace?
 *   Define cómo se guarda un valor de RP (un cabal, un chisme, simon, un
 *   chorizo...) y las operaciones + - * / y las comparaciones entre valores.
 *
 *   Cada valor lleva su tipo pegado (una "unión etiquetada"): así una variable
 *   puede guardar un cabal y luego un chisme, igual que en Python.
 */
#include "base/valor.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "base/util.h"

const char *tipo_rp_nombre(TipoRP tipo) {
    switch (tipo) {
        case RP_CABAL: return "cabal";
        case RP_CON_VUELTO: return "con vuelto";
        case RP_CHISME: return "chisme";
        case RP_SIMONEL: return "simonel";
        case RP_NI_MAIZ: return "ni maiz";
        case RP_CHORIZO: return "chorizo";
        default: return "dinámico";
    }
}

ValorRP chorizo_nuevo(void) {
    ValorRP v = {RP_CHORIZO, {0}};
    v.dato.chorizo = xcalloc(1, sizeof(Chorizo));
    return v;
}

void chorizo_agregar(ValorRP *chorizo, ValorRP valor) {
    Chorizo *c = chorizo->dato.chorizo;
    c->valores = crecer(c->valores, c->cantidad, &c->capacidad, sizeof *c->valores);
    c->valores[c->cantidad++] = valor;
}

/* El chisme y el chorizo se duplican completos para que cada variable tenga el suyo */
ValorRP valor_copiar(const ValorRP *v) {
    if (v->tipo == RP_CHISME) {
        ValorRP copia = *v;
        copia.dato.chisme = xstrdup(v->dato.chisme);
        return copia;
    }
    if (v->tipo == RP_CHORIZO) {
        ValorRP copia = chorizo_nuevo();
        for (int i = 0; i < v->dato.chorizo->cantidad; i++)
            chorizo_agregar(&copia, valor_copiar(&v->dato.chorizo->valores[i]));
        return copia;
    }
    return *v;
}

void valor_liberar(ValorRP *v) {
    if (v->tipo == RP_CHISME) free(v->dato.chisme);
    if (v->tipo == RP_CHORIZO) {
        for (int i = 0; i < v->dato.chorizo->cantidad; i++) valor_liberar(&v->dato.chorizo->valores[i]);
        free(v->dato.chorizo->valores);
        free(v->dato.chorizo);
    }
    v->tipo = RP_NI_MAIZ;
}

/* [1, "Ana", simon]: cada valor se muestra con valor_formatear (los chismes con comillas) */
static void formatear_chorizo(const Chorizo *c, char *buf, size_t n) {
    char parte[512];
    snprintf(buf, n, "[");
    for (int i = 0; i < c->cantidad; i++) {
        if (i) agregar_texto(buf, n, ", ");
        valor_formatear(&c->valores[i], parte, sizeof parte);
        agregar_texto(buf, n, parte);
    }
    agregar_texto(buf, n, "]");
}

void valor_formatear(const ValorRP *v, char *buf, size_t n) {
    switch (v->tipo) {
        case RP_CABAL:
            snprintf(buf, n, "%lld", v->dato.cabal);
            break;
        case RP_CON_VUELTO:
            snprintf(buf, n, "%.15g", v->dato.con_vuelto);
            /* 12.0 se imprimiría "12"; se agrega ".0" para que siga viéndose decimal */
            if (!strpbrk(buf, ".en")) strncat(buf, ".0", n - strlen(buf) - 1);
            break;
        case RP_CHISME:
            snprintf(buf, n, "\"%s\"", v->dato.chisme);
            break;
        case RP_SIMONEL:
            snprintf(buf, n, "%s", v->dato.simonel ? "simon" : "nel");
            break;
        case RP_CHORIZO:
            formatear_chorizo(v->dato.chorizo, buf, n);
            break;
        default:
            snprintf(buf, n, "ni maiz");
    }
}

void valor_texto(const ValorRP *v, char *buf, size_t n) {
    if (v->tipo == RP_CHISME)
        snprintf(buf, n, "%s", v->dato.chisme);
    else
        valor_formatear(v, buf, n);
}

static int es_numero(TipoRP t) {
    return t == RP_CABAL || t == RP_CON_VUELTO;
}

int operador_es_comparacion(const char *op) {
    return strchr("=!<>", op[0]) != NULL;
}

int operador_es_logico(const char *op) {
    return strcmp(op, "y") == 0 || strcmp(op, "o") == 0;
}

static int es_igualdad(const char *op) {
    return strcmp(op, "==") == 0 || strcmp(op, "!=") == 0;
}

int tipo_operacion(const char *op, TipoRP a, TipoRP b, TipoRP *resultado) {
    if (operador_es_comparacion(op)) {
        *resultado = RP_SIMONEL;
        return es_igualdad(op) || (es_numero(a) && es_numero(b));
    }
    if (operador_es_logico(op)) {
        *resultado = RP_SIMONEL;
        return a == RP_SIMONEL && b == RP_SIMONEL;
    }
    if (op[0] == '+' && (a == RP_CHISME || b == RP_CHISME)) {
        *resultado = RP_CHISME;
        return 1;
    }
    if (!es_numero(a) || !es_numero(b)) return 0;
    *resultado = a == RP_CABAL && b == RP_CABAL ? RP_CABAL : RP_CON_VUELTO;
    return 1;
}

static const char *con_articulo(TipoRP t) {
    switch (t) {
        case RP_CABAL: return "un cabal";
        case RP_CON_VUELTO: return "un con vuelto";
        case RP_CHISME: return "un chisme";
        case RP_SIMONEL: return "un simonel";
        case RP_CHORIZO: return "un chorizo";
        default: return "ni maiz";
    }
}

void mensaje_operacion_invalida(const char *op, TipoRP a, TipoRP b, char *buf, size_t n) {
    const char *motivo = operador_es_logico(op)      ? "'y' y 'o' solo unen simon o nel, por ejemplo "
                                                       "'edad >= 18 y edad < 65'"
                         : operador_es_comparacion(op) ? "'<', '>', '<=' y '>=' solo comparan números"
                         : op[0] == '+'              ? "'+' solo suma números o une un chisme con otro valor"
                                                     : "esta operación solo funciona con números (cabal o con vuelto)";
    snprintf(buf, n, "no se puede usar '%s' entre %s y %s; %s", op, con_articulo(a), con_articulo(b), motivo);
}

static double como_decimal(const ValorRP *v) {
    return v->tipo == RP_CABAL ? (double)v->dato.cabal : v->dato.con_vuelto;
}

/* 1 si los dos valores son iguales */
static int son_iguales(const ValorRP *a, const ValorRP *b) {
    if (es_numero(a->tipo) && es_numero(b->tipo)) return como_decimal(a) == como_decimal(b);
    if (a->tipo != b->tipo) return 0;
    switch (a->tipo) {
        case RP_CHISME: return strcmp(a->dato.chisme, b->dato.chisme) == 0;
        case RP_SIMONEL: return a->dato.simonel == b->dato.simonel;
        case RP_CHORIZO: {
            /* Dos chorizos son iguales si tienen los mismos valores en el mismo orden */
            const Chorizo *x = a->dato.chorizo, *y = b->dato.chorizo;
            if (x->cantidad != y->cantidad) return 0;
            for (int i = 0; i < x->cantidad; i++) {
                if (!son_iguales(&x->valores[i], &y->valores[i])) return 0;
            }
            return 1;
        }
        default: return 1;  /* ni maiz == ni maiz */
    }
}

static int comparar(const char *op, const ValorRP *a, const ValorRP *b) {
    if (strcmp(op, "==") == 0) return son_iguales(a, b);
    if (strcmp(op, "!=") == 0) return !son_iguales(a, b);
    double x = como_decimal(a), y = como_decimal(b);
    if (strcmp(op, "<") == 0) return x < y;
    if (strcmp(op, ">") == 0) return x > y;
    if (strcmp(op, "<=") == 0) return x <= y;
    return x >= y;
}

int valor_operar(const char *op, const ValorRP *a, const ValorRP *b, ValorRP *resultado, char *error, size_t n) {
    TipoRP tipo;
    if (!tipo_operacion(op, a->tipo, b->tipo, &tipo)) {
        mensaje_operacion_invalida(op, a->tipo, b->tipo, error, n);
        return 0;
    }
    resultado->tipo = tipo;

    if (operador_es_comparacion(op)) {
        resultado->dato.simonel = comparar(op, a, b);
        return 1;
    }

    if (tipo == RP_CHISME) {
        char texto_a[512], texto_b[512];
        const char *ta = a->tipo == RP_CHISME ? a->dato.chisme : texto_a;
        const char *tb = b->tipo == RP_CHISME ? b->dato.chisme : texto_b;
        valor_texto(a, texto_a, sizeof texto_a);
        valor_texto(b, texto_b, sizeof texto_b);
        size_t la = strlen(ta), lb = strlen(tb);
        char *unido = xmalloc(la + lb + 1);
        memcpy(unido, ta, la);
        memcpy(unido + la, tb, lb + 1);
        resultado->dato.chisme = unido;
        return 1;
    }

    if ((op[0] == '/' || op[0] == '%') && como_decimal(b) == 0) {
        snprintf(error, n, op[0] == '/' ? "división entre cero" : "residuo ('%%') de una división entre cero");
        resultado->tipo = RP_NI_MAIZ;
        return 0;
    }
    if (tipo == RP_CABAL) {
        long long x = a->dato.cabal, y = b->dato.cabal;
        switch (op[0]) {
            case '+': resultado->dato.cabal = x + y; break;
            case '-': resultado->dato.cabal = x - y; break;
            case '*': resultado->dato.cabal = x * y; break;
            case '%': resultado->dato.cabal = x % y; break;
            default: resultado->dato.cabal = x / y;
        }
    } else {
        double x = como_decimal(a), y = como_decimal(b);
        switch (op[0]) {
            case '+': resultado->dato.con_vuelto = x + y; break;
            case '-': resultado->dato.con_vuelto = x - y; break;
            case '*': resultado->dato.con_vuelto = x * y; break;
            case '%': resultado->dato.con_vuelto = x - y * (double)(long long)(x / y); break;
            default: resultado->dato.con_vuelto = x / y;
        }
    }
    return 1;
}
