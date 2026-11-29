/* Règles du jeu : un pas à la fois, la répétition revient à l'affichage. */
#include <string.h>
#include "internal.h"

void	sl_reset(t_sl_game *game)
{
	memset(game, 0, sizeof(*game));
	game->hp = SL_START_HP;
	game->status = SL_PLAYING;
}

bool	sl_exit_is_open(const t_sl_game *game)
{
	return (game->safe_left == 0);
}

bool	sl_is_trapped(const t_sl_game *game, int index)
{
	return (game->cells[index] == SL_CRYSTAL
		&& (game->trapped_mask >> game->types[index]) & 1);
}

/* Le cristal disparaît, qu'il soit sûr ou piégé. */
static int	touch_crystal(t_sl_game *game, int index)
{
	uint8_t	bit;
	bool	trapped;

	game->last_type = game->types[index];
	bit = 1u << game->last_type;
	trapped = sl_is_trapped(game, index);
	game->cells[index] = SL_FLOOR;
	if (trapped)
	{
		game->known_trapped |= bit;
		if (--game->hp > 0)
			return (SL_EV_EXPLODED);
		game->status = SL_LOST;
		return (SL_EV_EXPLODED | SL_EV_LOST);
	}
	game->known_safe |= bit;
	if (--game->safe_left > 0)
		return (SL_EV_COLLECTED);
	return (SL_EV_COLLECTED | SL_EV_EXIT_OPENED);
}

int	sl_step(t_sl_game *game, t_sl_dir dir)
{
	const int	offsets[4] = {-game->width, 1, game->width, -1};
	int			next;
	int			events;

	if (game->status != SL_PLAYING || (unsigned int)dir > SL_LEFT)
		return (0);
	next = game->player + offsets[dir];
	if (game->cells[next] == SL_WALL)
		return (0);
	game->player = next;
	game->moves++;
	events = SL_EV_MOVED;
	if (game->cells[next] == SL_CRYSTAL)
		events |= touch_crystal(game, next);
	if (next == game->exit && sl_exit_is_open(game))
	{
		game->status = SL_WON;
		events |= SL_EV_WON;
	}
	return (events);
}
