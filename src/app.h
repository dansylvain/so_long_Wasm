/* Version native de so_long : fenêtre MiniLibX autour du cœur (core/). */
#ifndef APP_H
# define APP_H

# include <stdbool.h>
# include "mlx.h"
# include "../core/so_long_core.h"

# define SPRITE_SIZE 64
# define HUD_HEIGHT 60
# define MIN_WIDTH 480

/* Cadences, en millisecondes : à ajuster selon le ressenti. */
# define STEP_FIRST_MS 220	/* délai avant la répétition */
# define STEP_MS 150		/* un pas toutes les n ms, touche maintenue */
# define EXPLOSION_MS 80	/* durée d'une image d'explosion */
# define EXPLOSION_FRAMES 10
# define EXPLOSION_SCALE 2	/* taille de l'explosion, en cases */
# define BLINK_MS 100		/* demi-période du clignotement */
# define HIT_MS 1400		/* durée totale du signal de vie perdue */
# define REFRESH_MS 100		/* réaffichage au repos, voir on_tick */

# define ROCK_VARIANTS 3

typedef struct s_image
{
	void			*ptr;
	unsigned int	*pixels;
	int				stride;		/* pixels par ligne */
}	t_image;

typedef struct s_sprites
{
	t_image	ground;
	t_image	rocks[ROCK_VARIANTS];
	t_image	crystals[SL_CRYSTAL_TYPES];
	t_image	exit;
	t_image	player;
	t_image	explosions[SL_CRYSTAL_TYPES][EXPLOSION_FRAMES];
}	t_sprites;

typedef struct s_options
{
	const char	*map_path;	/* NULL : carte aléatoire */
	char		*map_text;
	int			size[2];
	int			trap_types;
	uint32_t	seed;
}	t_options;

/* Touches directionnelles enfoncées, la plus récente en dernier. */
typedef struct s_keys
{
	t_sl_dir	held[4];
	int			count;
	bool		halted;		/* arrêt jusqu'à un nouvel appui */
	long		next_step;
}	t_keys;

typedef struct s_explosion
{
	bool	active;
	int		cell;
	int		type;
	long	start;
}	t_explosion;

typedef struct s_rect
{
	int	x;
	int	y;
	int	width;
	int	height;
}	t_rect;

typedef struct s_style
{
	int				scale;
	unsigned int	color;
}	t_style;

typedef struct s_app
{
	void		*mlx;
	void		*win;
	t_image		frame;
	int			width;
	int			height;
	int			tile;		/* taille d'une case à l'écran */
	t_sprites	sprites;
	t_options	options;
	t_sl_game	game;
	t_keys		keys;
	t_explosion	explosion;
	bool		dirty;		/* l'image doit être redessinée */
	long		last_present;
}	t_app;

/* options.c */
bool		parse_options(t_options *options, int argc, char **argv);
/* Renvoie NULL, ou le message d'erreur à afficher. */
const char	*start_game(t_app *app);

/* assets.c */
bool		load_sprites(t_app *app);
void		free_sprites(t_app *app);

/* render.c */
void		render(t_app *app);
void		present(t_app *app);

/* draw.c */
void		fill_rect(t_app *app, t_rect rect, unsigned int color);
void		dim_rect(t_app *app, t_rect rect);
void		blit(t_app *app, const t_image *sprite, const int at[2], int size);

/* font.c */
int			text_width(const char *text, int scale);
void		draw_text(t_app *app, const char *text, const int at[2],
				t_style style);

/* input.c */
int			on_key_press(int keycode, t_app *app);
int			on_key_release(int keycode, t_app *app);
int			on_focus_out(t_app *app);
int			on_tick(t_app *app);
long		now_ms(void);

#endif
