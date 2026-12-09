/*
 * calculatrice.c — Calculatrice scientifique en ligne de commande
 *
 * Compilation : gcc -O2 -Wall -Wextra -std=c99 -o calculatrice calculatrice.c -lm
 * Utilisation :  ./calculatrice "2+3*4"        (une expression en argument)
 *                ./calculatrice                (mode interactif, quitter avec q)
 *
 * Fonctionnalités :
 *   opérateurs : + - * / % ^ (puissance, associative à droite), !
 *                (factorielle, postfixe), parenthèses, priorité usuelle
 *   constantes : pi, e
 *   fonctions  : sqrt, sin, cos, tan, asin, acos, atan,
 *                sinh, cosh, tanh, log (base 10), log10, ln, exp, abs, fact
 *
 * Le parseur est une descente récursive, sans eval :
 *   expression := terme { ('+'|'-') terme }
 *   terme      := facteur { ('*'|'/'|'%') facteur }
 *   facteur    := ('+'|'-') facteur | puissance
 *   puissance  := postfixe [ '^' facteur ]        (associatif à droite)
 *   postfixe   := primaire { '!' }
 *   primaire   := nombre | constante | fonction '(' expression ')'
 *               | '(' expression ')'
 *
 * Les erreurs (division par zéro, domaine, parenthèses, syntaxe)
 * sont signalées proprement, sans planter le programme.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>

/* Constantes mathématiques (M_PI / M_E ne sont pas définies en C99 strict). */
#define PI_VALEUR 3.14159265358979323846
#define E_VALEUR  2.71828182845904523536

/* ------------------------------------------------------------------ */
/* Gestion des erreurs                                                */
/* ------------------------------------------------------------------ */

static char erreur_msg[256];
static int  a_erreur;

static void erreur(const char *msg)
{
    if (!a_erreur) {
        strncpy(erreur_msg, msg, sizeof(erreur_msg) - 1);
        erreur_msg[sizeof(erreur_msg) - 1] = '\0';
        a_erreur = 1;
    }
}

/* ------------------------------------------------------------------ */
/* Analyseur (descente récursive)                                     */
/* ------------------------------------------------------------------ */

static const char *p; /* position courante dans l'expression */

/* Ignore les espaces. */
static void sauter_espaces(void)
{
    while (*p == ' ' || *p == '\t')
        p++;
}

/* Déclarations anticipées (récursion mutuelle). */
static double analyser_expression(void);
static double analyser_facteur(void);

/* factorielle : n! pour n entier, 0 <= n <= 170 (au-delà, dépassement). */
static double factorielle(double x)
{
    double resultat = 1.0;
    long n, i;

    if (x < 0.0 || floor(x) != x) {
        erreur("factorielle définie seulement pour un entier >= 0");
        return 0.0;
    }
    if (x > 170.0) {
        erreur("factorielle trop grande (dépassement)");
        return 0.0;
    }
    n = (long)x;
    for (i = 2; i <= n; i++)
        resultat *= (double)i;
    return resultat;
}

/* Vérifie qu'un résultat est un nombre fini, sinon signale une erreur. */
static double verifier_fini(double x, const char *contexte)
{
    if (isnan(x)) {
        erreur(contexte);
        return 0.0;
    }
    if (isinf(x)) {
        erreur("résultat infini (dépassement ou hors domaine)");
        return 0.0;
    }
    return x;
}

/* Applique une fonction à un argument, avec contrôle du domaine. */
static double appliquer_fonction(const char *nom, double x)
{
    if (strcmp(nom, "sqrt") == 0) {
        if (x < 0.0) { erreur("sqrt : argument négatif"); return 0.0; }
        return sqrt(x);
    }
    if (strcmp(nom, "sin") == 0)   return sin(x);
    if (strcmp(nom, "cos") == 0)   return cos(x);
    if (strcmp(nom, "tan") == 0)   return verifier_fini(tan(x), "tan : résultat non défini");
    if (strcmp(nom, "asin") == 0) {
        if (x < -1.0 || x > 1.0) { erreur("asin : argument hors de [-1, 1]"); return 0.0; }
        return asin(x);
    }
    if (strcmp(nom, "acos") == 0) {
        if (x < -1.0 || x > 1.0) { erreur("acos : argument hors de [-1, 1]"); return 0.0; }
        return acos(x);
    }
    if (strcmp(nom, "atan") == 0)  return atan(x);
    if (strcmp(nom, "sinh") == 0)  return verifier_fini(sinh(x), "sinh : dépassement");
    if (strcmp(nom, "cosh") == 0)  return verifier_fini(cosh(x), "cosh : dépassement");
    if (strcmp(nom, "tanh") == 0)  return tanh(x);
    if (strcmp(nom, "log") == 0 || strcmp(nom, "log10") == 0) {
        if (x <= 0.0) { erreur("log : argument <= 0"); return 0.0; }
        return log10(x);
    }
    if (strcmp(nom, "ln") == 0) {
        if (x <= 0.0) { erreur("ln : argument <= 0"); return 0.0; }
        return log(x);
    }
    if (strcmp(nom, "exp") == 0)   return verifier_fini(exp(x), "exp : dépassement");
    if (strcmp(nom, "abs") == 0)   return fabs(x);
    if (strcmp(nom, "fact") == 0)  return factorielle(x);

    erreur("fonction inconnue");
    return 0.0;
}

/* Lit un identifiant (lettres puis lettres/chiffres, ex. log10) en minuscules. */
static void lire_identifiant(char *buf, size_t taille)
{
    size_t i = 0;
    while (isalnum((unsigned char)*p) && i + 1 < taille) {
        buf[i++] = (char)tolower((unsigned char)*p);
        p++;
    }
    buf[i] = '\0';
}

/* primaire := nombre | constante | fonction '(' expr ')' | '(' expr ')' */
static double analyser_primaire(void)
{
    double valeur;
    char nom[32];

    sauter_espaces();

    if (*p == '(') {
        p++; /* consomme '(' */
        valeur = analyser_expression();
        if (a_erreur)
            return 0.0;
        sauter_espaces();
        if (*p != ')') {
            erreur("parenthèse fermante ')' attendue");
            return 0.0;
        }
        p++; /* consomme ')' */
        return valeur;
    }

    if (isalpha((unsigned char)*p)) {
        lire_identifiant(nom, sizeof(nom));
        sauter_espaces();
        if (strcmp(nom, "pi") == 0)
            return PI_VALEUR;
        if (strcmp(nom, "e") == 0)
            return E_VALEUR;
        /* Une fonction doit être suivie de '('. */
        if (*p != '(') {
            erreur("fonction : '(' attendue après le nom");
            return 0.0;
        }
        p++; /* consomme '(' */
        valeur = analyser_expression();
        if (a_erreur)
            return 0.0;
        sauter_espaces();
        if (*p != ')') {
            erreur("parenthèse fermante ')' attendue après l'argument");
            return 0.0;
        }
        p++; /* consomme ')' */
        return appliquer_fonction(nom, valeur);
    }

    /* Nombre décimal (strtod gère aussi la notation scientifique). */
    {
        char *fin = NULL;
        valeur = strtod(p, &fin);
        if (fin == p) {
            erreur("syntaxe : nombre, '(' ou fonction attendu");
            return 0.0;
        }
        p = fin;
    }
    return valeur;
}

/* postfixe := primaire { '!' } */
static double analyser_postfixe(void)
{
    double valeur = analyser_primaire();
    sauter_espaces();
    while (*p == '!') {
        p++;
        valeur = factorielle(valeur);
        if (a_erreur)
            return 0.0;
        sauter_espaces();
    }
    return valeur;
}

/* puissance := postfixe [ '^' facteur ]  (associative à droite) */
static double analyser_puissance(void)
{
    double base = analyser_postfixe();
    double exposant;

    if (a_erreur)
        return 0.0;
    sauter_espaces();
    if (*p == '^') {
        p++; /* consomme '^' */
        exposant = analyser_facteur();
        if (a_erreur)
            return 0.0;
        if (base < 0.0 && floor(exposant) != exposant) {
            erreur("puissance : base négative avec exposant non entier");
            return 0.0;
        }
        return verifier_fini(pow(base, exposant), "puissance : résultat non défini");
    }
    return base;
}

/* facteur := ('+'|'-') facteur | puissance
 * Le '-' unaire s'applique à toute la puissance : -2^2 = -(2^2) = -4. */
static double analyser_facteur(void)
{
    sauter_espaces();
    if (*p == '+') {
        p++;
        return analyser_facteur();
    }
    if (*p == '-') {
        p++;
        return -analyser_facteur();
    }
    return analyser_puissance();
}

/* terme := facteur { ('*'|'/'|'%') facteur } */
static double analyser_terme(void)
{
    double gauche = analyser_facteur();
    double droite;
    char op;

    if (a_erreur)
        return 0.0;
    for (;;) {
        sauter_espaces();
        op = *p;
        if (op != '*' && op != '/' && op != '%')
            break;
        p++;
        droite = analyser_facteur();
        if (a_erreur)
            return 0.0;
        if (op == '*') {
            gauche *= droite;
        } else if (op == '/') {
            if (droite == 0.0) {
                erreur("division par zéro");
                return 0.0;
            }
            gauche /= droite;
        } else { /* '%' : reste, via fmod pour les décimaux */
            if (droite == 0.0) {
                erreur("modulo par zéro");
                return 0.0;
            }
            gauche = fmod(gauche, droite);
        }
        gauche = verifier_fini(gauche, "résultat non défini");
        if (a_erreur)
            return 0.0;
    }
    return gauche;
}

/* expression := terme { ('+'|'-') terme } */
static double analyser_expression(void)
{
    double gauche = analyser_terme();
    double droite;
    char op;

    if (a_erreur)
        return 0.0;
    for (;;) {
        sauter_espaces();
        op = *p;
        if (op != '+' && op != '-')
            break;
        p++;
        droite = analyser_terme();
        if (a_erreur)
            return 0.0;
        if (op == '+')
            gauche += droite;
        else
            gauche -= droite;
    }
    return gauche;
}

/* Évalue une expression complète. Renvoie 1 en cas de succès, 0 sinon. */
static int evaluer(const char *expression, double *resultat)
{
    p = expression;
    a_erreur = 0;
    erreur_msg[0] = '\0';

    *resultat = analyser_expression();
    if (a_erreur)
        return 0;
    sauter_espaces();
    if (*p != '\0') {
        erreur("syntaxe : caractères inattendus en fin d'expression");
        return 0;
    }
    if (isnan(*resultat) || isinf(*resultat)) {
        erreur("résultat non fini");
        return 0;
    }
    return 1;
}

/* ------------------------------------------------------------------ */
/* Programme principal                                                */
/* ------------------------------------------------------------------ */

static void afficher_aide(void)
{
    printf("Calculatrice scientifique — tapez une expression par ligne.\n"
           "Opérateurs : + - * / %% ^ !  (parenthèses, priorité usuelle)\n"
           "Constantes : pi, e\n"
           "Fonctions  : sqrt, sin, cos, tan, asin, acos, atan,\n"
           "             sinh, cosh, tanh, log (base 10), log10, ln, exp, abs, fact\n"
           "Exemples   : 2+3*4, sin(pi/2), sqrt(2), 5!, log(1000)\n"
           "Quitter    : q, quit ou exit\n");
}

int main(int argc, char *argv[])
{
    /* Mode une expression : ./calculatrice "2+3*4" */
    if (argc >= 2) {
        /* Concatène les arguments (permet ./calculatrice 2 + 3). */
        char expression[1024] = "";
        int i;
        double resultat;

        for (i = 1; i < argc; i++) {
            if (i > 1)
                strncat(expression, " ", sizeof(expression) - strlen(expression) - 1);
            strncat(expression, argv[i], sizeof(expression) - strlen(expression) - 1);
        }
        if (!evaluer(expression, &resultat)) {
            fprintf(stderr, "Erreur : %s\n", erreur_msg);
            return 1;
        }
        printf("%.12g\n", resultat);
        return 0;
    }

    /* Mode interactif. */
    {
        char ligne[1024];
        double resultat;

        afficher_aide();
        for (;;) {
            printf("calc> ");
            fflush(stdout);
            if (fgets(ligne, sizeof(ligne), stdin) == NULL) {
                printf("\n");
                break; /* fin de fichier (Ctrl+D) */
            }
            /* Retire le saut de ligne final. */
            ligne[strcspn(ligne, "\r\n")] = '\0';

            if (strcmp(ligne, "q") == 0 || strcmp(ligne, "quit") == 0 ||
                strcmp(ligne, "exit") == 0)
                break;
            if (strcmp(ligne, "help") == 0 || strcmp(ligne, "h") == 0) {
                afficher_aide();
                continue;
            }
            if (ligne[0] == '\0')
                continue;

            if (!evaluer(ligne, &resultat)) {
                fprintf(stderr, "Erreur : %s\n", erreur_msg);
                continue;
            }
            printf("= %.12g\n", resultat);
        }
    }
    return 0;
}
