#!/bin/sh
# run_tests.sh — lance les cas de tests.txt contre ./calculatrice
# Comparaison avec une tolérance de 1e-9 (relative ou absolue).
# Usage : ./run_tests.sh
# Sortie : une ligne PASS/FAIL par cas, puis un résumé. Code 0 si tout passe.

BIN="./calculatrice"
FICHIER="tests.txt"
ok=0
ko=0

if [ ! -x "$BIN" ]; then
    echo "Binaire $BIN introuvable : lancez d'abord 'make'." >&2
    exit 1
fi

while IFS= read -r ligne || [ -n "$ligne" ]; do
    # Ignore les lignes vides et les commentaires.
    case "$ligne" in
        ""|"#"*) continue ;;
    esac
    expr="${ligne%%=*}"
    attendu="${ligne##*=}"
    # Retire les espaces en début/fin.
    expr=$(printf '%s' "$expr" | sed 's/^ *//;s/ *$//')
    attendu=$(printf '%s' "$attendu" | sed 's/^ *//;s/ *$//')

    sortie=$("$BIN" "$expr" 2>/dev/null)
    code=$?

    if [ "$attendu" = "ERROR" ]; then
        if [ "$code" -ne 0 ]; then
            ok=$((ok+1)); echo "PASS  $expr  -> erreur attendue"
        else
            ko=$((ko+1)); echo "FAIL  $expr  -> erreur attendue, obtenu $sortie"
        fi
        continue
    fi

    if [ "$code" -ne 0 ]; then
        ko=$((ko+1)); echo "FAIL  $expr  -> erreur inattendue"
        continue
    fi

    # Comparaison numérique avec tolérance 1e-9.
    if awk -v a="$sortie" -v b="$attendu" 'BEGIN {
        d = a - b; if (d < 0) d = -d;
        tol = 1e-9; if (b < 0) b = -b; if (b > 1) tol = b * 1e-9;
        exit (d <= tol) ? 0 : 1
    }'; then
        ok=$((ok+1)); echo "PASS  $expr = $sortie"
    else
        ko=$((ko+1)); echo "FAIL  $expr = $sortie (attendu $attendu)"
    fi
done < "$FICHIER"

echo "----------------------------------------"
echo "Tests réussis : $ok, échoués : $ko"
[ "$ko" -eq 0 ]
