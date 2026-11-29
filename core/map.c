/* Lecture et validation d'une carte au format .ber. */
#include <string.h>
#include "internal.h"

/*
** Mesure la carte. Un unique saut de ligne final est toléré ; toute ligne
** vide ailleurs rend la carte non rectangulaire.
*/
static t_sl_error	measure(const char *text, int *width, int *height)
{
	size_t	length;

	*width = 0;
	*height = 0;
	while (*text)
	{
		length = strcspn(text, "\n");
		if (length > SL_MAX_SIZE || *height == SL_MAX_SIZE)
			return (SL_ERR_TOO_LARGE);
		if (*height == 0)
			*width = (int)length;
		else if ((int)length != *width)
			return (SL_ERR_NOT_RECTANGULAR);
		(*height)++;
		text += length;
		if (*text == '\n')
			text++;
	}
	if (*width == 0)
		return (SL_ERR_EMPTY);
	return (SL_OK);
}

static t_sl_error	fill(t_sl_game *game, const char *text)
{
	int	players;
	int	exits;
	int	i;

	players = 0;
	exits = 0;
	for (i = 0; i < game->width * game->height; i++, text++)
	{
		if (*text == '\n')
			text++;
		if (!strchr("01CEP", *text))
			return (SL_ERR_BAD_CHAR);
		game->cells[i] = SL_FLOOR;
		if (*text == '1')
			game->cells[i] = SL_WALL;
		else if (*text == 'C')
			game->cells[i] = SL_CRYSTAL;
		else if (*text == 'P' && ++players)
			game->player = i;
		else if (*text == 'E' && ++exits)
			game->exit = i;
	}
	if (players != 1)
		return (SL_ERR_PLAYER);
	if (exits != 1)
		return (SL_ERR_EXIT);
	return (SL_OK);
}

static bool	is_closed(const t_sl_game *game)
{
	int	x;
	int	y;

	for (y = 0; y < game->height; y++)
		for (x = 0; x < game->width; x++)
			if ((x == 0 || y == 0 || x == game->width - 1
					|| y == game->height - 1)
				&& game->cells[y * game->width + x] != SL_WALL)
				return (false);
	return (true);
}

/* La sortie est franchissable : elle reste cachée jusqu'à son ouverture. */
static t_sl_error	check_content(const t_sl_game *game)
{
	static bool	seen[SL_MAX_CELLS];
	int		crystals;
	int		i;

	sl_flood(game, NULL, seen);
	crystals = 0;
	for (i = 0; i < game->width * game->height; i++)
	{
		if (game->cells[i] != SL_CRYSTAL)
			continue ;
		if (!seen[i])
			return (SL_ERR_UNREACHABLE);
		crystals++;
	}
	if (crystals == 0)
		return (SL_ERR_NO_CRYSTAL);
	if (!seen[game->exit])
		return (SL_ERR_UNREACHABLE);
	return (SL_OK);
}

t_sl_error	sl_load_map(t_sl_game *game, const char *text,
				int trap_types, uint32_t seed)
{
	t_sl_error	error;

	sl_reset(game);
	error = measure(text, &game->width, &game->height);
	if (error == SL_OK && (game->width < SL_MIN_SIZE
			|| game->height < SL_MIN_SIZE))
		error = SL_ERR_OPEN_WALL;
	if (error == SL_OK)
		error = fill(game, text);
	if (error == SL_OK && !is_closed(game))
		error = SL_ERR_OPEN_WALL;
	if (error == SL_OK)
		error = check_content(game);
	if (error == SL_OK)
		sl_place_traps(game, trap_types, &seed);
	return (error);
}
