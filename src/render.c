/*
** Chaque image est composée en mémoire puis affichée d'un seul coup : les
** sprites se superposent et la fenêtre ne scintille pas.
*/
#include <stdio.h>
#include "app.h"

#define HUD_COLOR 0x1E1A17u
#define TEXT_COLOR 0xF0E6D8u
#define HIT_COLOR 0xFF5A4Au
#define WIN_COLOR 0xFFD24Au

/* Temps écoulé depuis la dernière explosion, -1 s'il n'y en a pas. */
static long	hit_elapsed(const t_app *app)
{
	if (!app->explosion.active)
		return (-1);
	return (now_ms() - app->explosion.start);
}

/*
** Clignotement à la manière des jeux d'arcade après une vie perdue ; après
** la dernière, l'avatar disparaît pour de bon.
*/
static bool	is_player_visible(const t_app *app)
{
	long	elapsed;

	elapsed = hit_elapsed(app);
	if (elapsed < 0)
		return (app->game.status != SL_LOST);
	return (elapsed / BLINK_MS % 2 == 1);
}

static void	cell_position(const t_app *app, int cell, int at[2])
{
	int	margin;

	margin = (app->width - app->game.width * app->tile) / 2;
	at[0] = margin + (cell % app->game.width) * app->tile;
	at[1] = (cell / app->game.width) * app->tile;
}

static void	draw_cell(t_app *app, int cell)
{
	const t_sl_game	*game = &app->game;
	int				at[2];
	unsigned int	variant;

	cell_position(app, cell, at);
	blit(app, &app->sprites.ground, at, app->tile);
	if (game->cells[cell] == SL_WALL)
	{
		/* Variante de rocher stable, tirée de la position. */
		variant = ((unsigned int)cell * 2654435761u >> 24) % ROCK_VARIANTS;
		blit(app, &app->sprites.rocks[variant], at, app->tile);
	}
	else if (game->cells[cell] == SL_CRYSTAL)
		blit(app, &app->sprites.crystals[game->types[cell]], at, app->tile);
	else if (cell == game->exit && sl_exit_is_open(game)
		&& cell != game->player)
		blit(app, &app->sprites.exit, at, app->tile);
	if (cell == game->player && is_player_visible(app))
		blit(app, &app->sprites.player, at, app->tile);
}

/* L'explosion déborde de sa case pour bien se voir. */
static void	draw_explosion(t_app *app)
{
	int		at[2];
	long	frame;

	if (!app->explosion.active)
		return ;
	frame = hit_elapsed(app) / EXPLOSION_MS;
	if (frame >= EXPLOSION_FRAMES)
		return ;
	cell_position(app, app->explosion.cell, at);
	at[0] -= app->tile * (EXPLOSION_SCALE - 1) / 2;
	at[1] -= app->tile * (EXPLOSION_SCALE - 1) / 2;
	blit(app, &app->sprites.explosions[app->explosion.type][frame],
		at, app->tile * EXPLOSION_SCALE);
}

/* Icônes des types dont le joueur connaît la nature. */
static void	draw_known(t_app *app, unsigned int mask, int x)
{
	int	at[2];
	int	type;

	at[0] = x;
	at[1] = app->height - 34;
	for (type = 0; type < SL_CRYSTAL_TYPES; type++)
	{
		if (!(mask >> type & 1))
			continue ;
		/* Le sol sous chaque icône : certains sprites l'incluent déjà. */
		blit(app, &app->sprites.ground, at, 32);
		blit(app, &app->sprites.crystals[type], at, 32);
		at[0] += 34;
	}
}

static void	draw_hud(t_app *app)
{
	const t_sl_game	*game = &app->game;
	char			text[64];
	int				top;
	t_style			style;

	top = app->height - HUD_HEIGHT;
	fill_rect(app, (t_rect){0, top, app->width, HUD_HEIGHT}, HUD_COLOR);
	style = (t_style){2, TEXT_COLOR};
	snprintf(text, sizeof(text), "MOVES %d   LEFT %d",
		game->moves, game->safe_left);
	draw_text(app, text, (int [2]){128, top + 6}, style);
	draw_text(app, "SAFE", (int [2]){8, top + 34}, style);
	draw_text(app, "TRAPPED", (int [2]){240, top + 34}, style);
	/* Les points de vie rougissent quand on vient d'en perdre un. */
	if (app->explosion.active)
		style.color = HIT_COLOR;
	snprintf(text, sizeof(text), "HP %d/%d", game->hp, SL_START_HP);
	draw_text(app, text, (int [2]){8, top + 6}, style);
	draw_known(app, game->known_safe, 62);
	draw_known(app, game->known_trapped, 330);
}

static void	draw_centered(t_app *app, const char *text, int y, t_style style)
{
	int	at[2];

	at[0] = (app->width - text_width(text, style.scale)) / 2;
	at[1] = y;
	draw_text(app, text, at, style);
}

/*
** Écran de fin, par-dessus la carte assombrie. En cas de défaite, il attend
** la fin de l'explosion et du clignotement.
*/
static void	draw_end_screen(t_app *app)
{
	const t_sl_game	*game = &app->game;
	char			text[64];
	int				middle;
	bool			won;

	won = (game->status == SL_WON);
	if (game->status == SL_PLAYING || (!won && app->explosion.active))
		return ;
	middle = (app->height - HUD_HEIGHT) / 2;
	dim_rect(app, (t_rect){0, 0, app->width, app->height - HUD_HEIGHT});
	fill_rect(app, (t_rect){(app->width - 420) / 2, middle - 70, 420, 140},
		HUD_COLOR);
	snprintf(text, sizeof(text), "%d MOVES", game->moves);
	draw_centered(app, won ? "YOU WIN!" : "GAME OVER", middle - 52,
		(t_style){6, won ? WIN_COLOR : HIT_COLOR});
	draw_centered(app, text, middle + 6, (t_style){2, TEXT_COLOR});
	draw_centered(app, "N: NEXT   R: REPLAY   ESC: QUIT", middle + 40,
		(t_style){2, TEXT_COLOR});
}

/* Renvoie à la fenêtre la dernière image composée. */
void	present(t_app *app)
{
	mlx_put_image_to_window(app->mlx, app->win, app->frame.ptr, 0, 0);
	app->last_present = now_ms();
}

void	render(t_app *app)
{
	int	cell;

	fill_rect(app, (t_rect){0, 0, app->width, app->height}, HUD_COLOR);
	for (cell = 0; cell < app->game.width * app->game.height; cell++)
		draw_cell(app, cell);
	draw_explosion(app);
	draw_hud(app);
	draw_end_screen(app);
	present(app);
}
