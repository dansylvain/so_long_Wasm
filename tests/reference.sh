#!/usr/bin/env bash
# Relève le comportement de la validation des cartes d'origine.
# Usage : tests/reference.sh   (valgrind requis ; tout est construit hors du dépôt)
set -eu
root=$(cd "$(dirname "$0")/.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

# Archives séparées, comme dans le Makefile : libft, ft_printf et
# get_next_line définissent des fonctions de même nom.
lib() {
	local name=$1 src
	shift
	mkdir "$tmp/$name"
	for src in "$@"; do
		cc -g -w -I"$root/libft" -c "$src" -o "$tmp/$name/$(basename "$src" .c).o"
	done
	ar rcs "$tmp/$name.a" "$tmp/$name"/*.o
}

lib ft "$root"/libft/*.c
lib printf "$root"/ft_printf/source_files/*.c
cc -g -w -I"$root/libft" -I"$root/mlx_linux" -o "$tmp/check_map" "$root/tests/check_map_cli.c" \
	"$root"/src/map_validation/*.c \
	"$root/get_next_line/get_next_line.c" \
	"$root/get_next_line/get_next_line_utils.c" \
	"$tmp/ft.a" "$tmp/printf.a"

# run <libellé> <fichier>
run() {
	local rc=0 verdict memory=ok
	valgrind -q --error-exitcode=99 --leak-check=full --log-file="$tmp/vg" \
		"$tmp/check_map" "$2" >/dev/null 2>&1 || rc=$?
	[ -s "$tmp/vg" ] && memory="erreurs valgrind"
	"$tmp/check_map" "$2" >/dev/null 2>&1 && rc=0 || rc=$?
	case $rc in
		0) verdict=acceptée ;;
		1) verdict=refusée ;;
		*) verdict="plantage ($rc)" ;;
	esac
	printf '%s | %s | %s\n' "$1" "$verdict" "$memory"
}

# map <libellé> <contenu au format printf>
map() {
	printf "$2" > "$tmp/case.ber"
	run "$1" "$tmp/case.ber"
}

# wide <largeur> : couloir valide de la largeur demandée
wide() {
	local wall inner
	wall=$(printf '%*s' "$1" '' | tr ' ' 1)
	inner=$(printf '%*s' "$(($1 - 5))" '' | tr ' ' 0)
	map "largeur $1" "$wall\n1PCE${inner}1\n$wall"
}

for f in "$root"/maps/*; do run "maps/$(basename "$f")" "$f"; done
map "carte minimale"                    '11111\n1PCE1\n11111'
map "saut de ligne final"               '11111\n1PCE1\n11111\n'
map "aucun collectible"                 '11111\n1P0E1\n11111'
map "aucune sortie"                     '1111\n1PC1\n1111'
map "aucun joueur"                      '1111\n1CE1\n1111'
map "deux joueurs"                      '111111\n1PPCE1\n111111'
map "deux sorties"                      '111111\n1PCEE1\n111111'
map "caractère inconnu"                 '11111\n1PXE1\n11111'
map "non rectangulaire"                 '11111\n1PCE01\n11111'
map "mur ouvert"                        '11111\n1PCE0\n11111'
map "collectible inaccessible"          '1111111\n1PE1C11\n1111111'
map "sortie inaccessible"               '1111111\n1PC1E11\n1111111'
map "collectible derrière la sortie"    '111111\n1PECC1\n111111'
wide 100
wide 120
