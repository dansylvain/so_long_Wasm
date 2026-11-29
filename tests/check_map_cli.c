/*
** Petit programme de test : appelle la validation d'origine sans ouvrir
** de fenêtre. Code de retour : 0 si la carte est acceptée, 1 sinon.
*/
#include <stdio.h>

int	check_map_is_valid(char *map_path);

int	main(int argc, char **argv)
{
	int	is_valid;

	if (argc != 2)
		return (2);
	is_valid = check_map_is_valid(argv[1]);
	puts(is_valid ? "acceptée" : "refusée");
	return (!is_valid);
}
