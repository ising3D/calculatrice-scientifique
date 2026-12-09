# Calculatrice scientifique

Calculatrice scientifique en ligne de commande, écrite en C (C99, seule
dépendance : `libm`). Elle évalue des expressions avec un vrai parseur
(descente récursive) : priorité des opérateurs, parenthèses, fonctions
et constantes, avec une gestion propre des erreurs.

## Fonctionnalités

- **Opérateurs** : `+` `-` `*` `/` `%` (reste, décimaux acceptés),
  `^` (puissance, associative à droite : `2^3^2 = 512`),
  `!` (factorielle postfixe : `5! = 120`).
- **Priorité et parenthèses** : `2+3*4 = 14`, `(2+3)*4 = 20`,
  le moins unaire s'applique à toute la puissance : `-2^2 = -4`.
- **Constantes** : `pi` (≈ 3,14159265359), `e` (≈ 2,71828182846).
- **Fonctions** : `sqrt`, `sin`, `cos`, `tan`, `asin`, `acos`, `atan`,
  `sinh`, `cosh`, `tanh`, `log` (base 10), `log10`, `ln`, `exp`, `abs`,
  `fact`. Les angles sont en radians.
- **Erreurs propres** : division par zéro, domaine (`sqrt(-1)`,
  `log(0)`, `asin(2)`), factorielle non entière ou trop grande,
  parenthèses non fermées, syntaxe — le programme signale l'erreur
  et continue (mode interactif) ou sort avec le code 1 (mode argument).

## Compilation

```bash
make
```

Cela produit le binaire `./calculatrice` :

```bash
gcc -O2 -Wall -Wextra -std=c99 -o calculatrice calculatrice.c -lm
```

Aucun avertissement avec `-Wall -Wextra`. Pour nettoyer :

```bash
make clean
```

## Utilisation

### Une expression en argument

```bash
./calculatrice "2+3*4"
# 14

./calculatrice "sin(pi/2)"
# 1

./calculatrice "sqrt(2)"
# 1.41421356237

./calculatrice "5!"
# 120

./calculatrice "log(1000)"
# 3
```

On peut aussi passer l'expression sans guillemets, en plusieurs arguments :
`./calculatrice 2 + 3` donne `5`.

### Mode interactif

```bash
make run
# ou : ./calculatrice
```

```
calc> 2+3*4
= 14
calc> sqrt(3^2+4^2)
= 5
calc> exp(ln(5))
= 5
calc> q
```

Quitter avec `q`, `quit` ou `exit` (ou Ctrl+D). La commande `help`
réaffiche l'aide.

## Exemples et résultats attendus

| Expression | Résultat |
|---|---|
| `2+3*4` | `14` |
| `(2+3)*4` | `20` |
| `2^10` | `1024` |
| `2^3^2` | `512` |
| `10%3` | `1` |
| `5!` | `120` |
| `sin(pi/2)` | `1` |
| `cos(pi)` | `-1` |
| `tan(pi/4)` | `1` |
| `asin(1)` | `1,57079632679` (π/2) |
| `sqrt(2)` | `1,41421356237` |
| `log(1000)` | `3` |
| `ln(e)` | `1` |
| `exp(1)` | `2,71828182846` |
| `abs(-5)` | `5` |
| `sqrt(3^2+4^2)` | `5` |

Erreurs (message sur la sortie d'erreur, code de retour 1 en mode
argument) :

```bash
./calculatrice "1/0"
# Erreur : division par zéro

./calculatrice "sqrt(-1)"
# Erreur : sqrt : argument négatif

./calculatrice "2+"
# Erreur : syntaxe : nombre, '(' ou fonction attendu
```

## Tests

```bash
make test
```

Cela lance `run_tests.sh`, qui vérifie tous les cas de `tests.txt`
(arithmétique, priorités, fonctions, constantes, expressions
composées et cas d'erreur), avec une tolérance de 1e-9.

## Limites connues

- Les angles des fonctions trigonométriques sont en radians uniquement ;
  il n'y a pas de mode degrés.
- La factorielle n'est définie que pour les entiers de 0 à 170
  (au-delà, le résultat dépasse la capacité d'un `double`).
- Les nombres sont des `double` : la précision est d'environ 15 chiffres
  significatifs, les résultats sont affichés avec 12 chiffres (`%.12g`).
- Pas de variables, pas d'historique, pas de mode graphique.
- `tan` près de π/2 donne un très grand nombre (ou une erreur si le
  résultat n'est pas fini) ; c'est le comportement de `libm`.
