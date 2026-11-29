/* Génération d'une carte aléatoire, reproductible à partir de sa graine. */
#include "internal.h"

static void	draw_walls(t_sl_game *game, uint32_t *rng)
{
	int	x;
	int	y;
	int	border;

	for (y = 0; y < game->height; y++)
	{
		for (x = 0; x < game->width; x++)
		{
			border = (x == 0 || y == 0 || x == game->width - 1
					|| y == game->height - 1);
			game->cells[y * game->width + x] = SL_FLOOR;
			if (border || sl_random(rng) % 100 < SL_WALL_PERCENT)
				game->cells[y * game->width + x] = SL_WALL;
		}
	}
}

/*
** Place le joueur, relève la zone qu'il peut atteindre et mure le reste.
** Renvoie le nombre de cases libres, rangées dans open (joueur en tête).
*/
static int	carve_area(t_sl_game *game, int *open, uint32_t *rng)
{
	static bool	seen[SL_MAX_CELLS];
	int		count;
	int		i;

	count = 0;
	for (i = 0; i < game->width * game->height; i++)
		if (game->cells[i] == SL_FLOOR)
			open[count++] = i;
	if (count == 0)
		return (0);
	game->player = open[sl_random(rng) % (uint32_t)count];
	sl_flood(game, NULL, seen);
	count = 1;
	open[0] = game->player;
	for (i = 0; i < game->width * game->height; i++)
	{
		if (!seen[i])
			game->cells[i] = SL_WALL;
		else if (i != game->player)
			open[count++] = i;
	}
	return (count);
}

/* Une carte complète, à partir de l'état courant du tirage. */
static void	build(t_sl_game *game, const int size[2],
				int trap_types, uint32_t *rng)
{
	static int	open[SL_MAX_CELLS];
	int	inner;
	int	crystals;
	int	count;
	int	i;

	sl_reset(game);
	game->width = size[0];
	game->height = size[1];
	inner = (size[0] - 2) * (size[1] - 2);
	crystals = inner / SL_CELLS_PER_CRYSTAL;
	if (crystals < SL_MIN_CRYSTALS)
		crystals = SL_MIN_CRYSTALS;
	/* Nouveau tirage tant que la zone jouable couvre moins de la moitié. */
	count = 0;
	while (count < inner / 2 || count < crystals + 2)
	{
		draw_walls(game, rng);
		count = carve_area(game, open, rng);
	}
	sl_shuffle(open + 1, count - 1, rng);
	game->exit = open[1];
	for (i = 0; i < crystals; i++)
		game->cells[open[2 + i]] = SL_CRYSTAL;
	sl_place_traps(game, trap_types, rng);
}

static int	trapped_types(const t_sl_game *game)
{
	int	count;
	int	i;

	count = 0;
	for (i = 0; i < SL_CRYSTAL_TYPES; i++)
		count += (game->trapped_mask >> i) & 1;
	return (count);
}

t_sl_error	sl_generate(t_sl_game *game, const int size[2],
				int trap_types, uint32_t seed)
{
	if (size[0] < SL_MIN_GENERATED_SIZE || size[0] > SL_MAX_SIZE
		|| size[1] < SL_MIN_GENERATED_SIZE || size[1] > SL_MAX_SIZE)
		return (SL_ERR_SIZE);
	if (trap_types < 0)
		trap_types = 0;
	if (trap_types > SL_MAX_TRAP_TYPES)
		trap_types = SL_MAX_TRAP_TYPES;
	/*
	** Sur une petite carte, les passages étroits peuvent empêcher de poser
	** tous les pièges : on retire alors une autre carte.
	*/
	build(game, size, trap_types, &seed);
	while (trapped_types(game) != trap_types)
		build(game, size, trap_types, &seed);
	return (SL_OK);
}
