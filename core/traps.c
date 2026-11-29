/* Répartition des types de cristaux et choix des pièges. */
#include <string.h>
#include "internal.h"

/*
** Vérifie qu'en évitant les cases de blocked, on atteint encore la sortie et
** tous les autres cristaux.
*/
static bool	is_winnable(const t_sl_game *game, const bool *blocked)
{
	static bool	seen[SL_MAX_CELLS];
	int		i;

	sl_flood(game, blocked, seen);
	for (i = 0; i < game->width * game->height; i++)
		if (game->cells[i] == SL_CRYSTAL && !blocked[i] && !seen[i])
			return (false);
	return (seen[game->exit]);
}

/*
** Piège les cristaux un par un, dans un ordre aléatoire, en écartant ceux
** qui couperaient un passage obligé. Au moins un cristal reste sûr.
*/
static int	choose_positions(const t_sl_game *game, const int *crystals,
				int count, int wanted, bool *trapped)
{
	int	chosen;
	int	i;

	chosen = 0;
	for (i = 0; i < count && chosen < wanted && chosen < count - 1; i++)
	{
		trapped[crystals[i]] = true;
		if (is_winnable(game, trapped))
			chosen++;
		else
			trapped[crystals[i]] = false;
	}
	return (chosen);
}

/*
** order contient les types mélangés : les trap_types premiers sont piégés.
** Chaque groupe est parcouru à tour de rôle pour varier les couleurs.
*/
static void	assign_types(t_sl_game *game, const int *crystals, int count,
				const bool *trapped, const int *order, int trap_types)
{
	int	next_trap;
	int	next_safe;
	int	i;

	next_trap = 0;
	next_safe = 0;
	for (i = 0; i < count; i++)
	{
		if (trapped[crystals[i]])
			game->types[crystals[i]] = order[next_trap++ % trap_types];
		else
		{
			game->types[crystals[i]] = order[trap_types
				+ next_safe++ % (SL_CRYSTAL_TYPES - trap_types)];
			game->safe_left++;
		}
	}
}

void	sl_place_traps(t_sl_game *game, int trap_types, uint32_t *rng)
{
	static int	crystals[SL_MAX_CELLS];
	static bool	trapped[SL_MAX_CELLS];
	int		order[SL_CRYSTAL_TYPES] = {0, 1, 2, 3};
	int		count;
	int		wanted;
	int		chosen;
	int		i;

	if (trap_types < 0)
		trap_types = 0;
	if (trap_types > SL_MAX_TRAP_TYPES)
		trap_types = SL_MAX_TRAP_TYPES;
	count = 0;
	for (i = 0; i < game->width * game->height; i++)
		if (game->cells[i] == SL_CRYSTAL)
			crystals[count++] = i;
	sl_shuffle(crystals, count, rng);
	sl_shuffle(order, SL_CRYSTAL_TYPES, rng);
	/* La part de cristaux piégés suit la part de types piégés. */
	wanted = (count * trap_types + SL_CRYSTAL_TYPES / 2) / SL_CRYSTAL_TYPES;
	if (wanted < trap_types)
		wanted = trap_types;
	memset(trapped, 0, sizeof(trapped));
	chosen = choose_positions(game, crystals, count, wanted, trapped);
	/* Carte trop contrainte : moins de pièges que demandé. */
	if (chosen < trap_types)
		trap_types = chosen;
	for (i = 0; i < trap_types; i++)
		game->trapped_mask |= 1u << order[i];
	assign_types(game, crystals, count, trapped, order, trap_types);
}
