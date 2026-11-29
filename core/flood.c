#include <string.h>
#include "internal.h"

/*
** Parcours itératif avec une pile explicite : pas de récursion, donc pas de
** risque de débordement de la petite pile par défaut en WebAssembly.
** Les murs d'enceinte garantissent que les voisins restent dans la grille.
*/
void	sl_flood(const t_sl_game *game, const bool *blocked, bool *seen)
{
	const int	offsets[4] = {-game->width, 1, game->width, -1};
	static int	stack[SL_MAX_CELLS];
	int			top;
	int			cell;
	int			next;
	int			i;

	memset(seen, 0, SL_MAX_CELLS * sizeof(*seen));
	seen[game->player] = true;
	stack[0] = game->player;
	top = 1;
	while (top > 0)
	{
		cell = stack[--top];
		for (i = 0; i < 4; i++)
		{
			next = cell + offsets[i];
			if (!seen[next] && game->cells[next] != SL_WALL
				&& !(blocked && blocked[next]))
			{
				seen[next] = true;
				stack[top++] = next;
			}
		}
	}
}
