/*
** Clavier et cadence : un premier pas à l'appui, puis un pas à intervalle
** fixe tant que la touche reste enfoncée. La dernière enfoncée l'emporte.
*/
#include <string.h>
#include <sys/time.h>
#include <unistd.h>
#include <X11/keysym.h>
#include "app.h"
#include "../ft_printf/ft_printf.h"

long	now_ms(void)
{
	struct timeval	time;

	gettimeofday(&time, NULL);
	return (time.tv_sec * 1000L + time.tv_usec / 1000);
}

static void	step(t_app *app, t_sl_dir dir)
{
	int	events;

	events = sl_step(&app->game, dir);
	if (!events)
		return ;
	app->dirty = true;
	ft_printf("%i\n", app->game.moves);
	if (events & SL_EV_EXPLODED)
	{
		app->explosion.active = true;
		app->explosion.cell = app->game.player;
		app->explosion.type = app->game.last_type;
		app->explosion.start = now_ms();
		/* On s'arrête : pas question de foncer dans le piège suivant. */
		app->keys.halted = true;
	}
}

static int	find_held(const t_keys *keys, t_sl_dir dir)
{
	int	i;

	for (i = 0; i < keys->count; i++)
		if (keys->held[i] == dir)
			return (i);
	return (-1);
}

static bool	to_direction(int keycode, t_sl_dir *dir)
{
	if (keycode == XK_Up)
		*dir = SL_UP;
	else if (keycode == XK_Right)
		*dir = SL_RIGHT;
	else if (keycode == XK_Down)
		*dir = SL_DOWN;
	else if (keycode == XK_Left)
		*dir = SL_LEFT;
	else
		return (false);
	return (true);
}

/* R rejoue la même carte, N passe à la graine suivante. */
static void	restart(t_app *app, bool next)
{
	if (next)
		app->options.seed++;
	/* La carte a déjà été acceptée une fois : l'échec n'est pas attendu. */
	if (start_game(app))
		mlx_loop_end(app->mlx);
}

int	on_key_press(int keycode, t_app *app)
{
	t_sl_dir	dir;

	if (keycode == XK_Escape)
		mlx_loop_end(app->mlx);
	else if (keycode == XK_r || keycode == XK_n)
		restart(app, keycode == XK_n);
	/* Les répétitions d'une touche déjà enfoncée sont ignorées. */
	else if (to_direction(keycode, &dir) && find_held(&app->keys, dir) < 0)
	{
		app->keys.held[app->keys.count++] = dir;
		app->keys.halted = false;
		app->keys.next_step = now_ms() + STEP_FIRST_MS;
		step(app, dir);
	}
	return (0);
}

int	on_key_release(int keycode, t_app *app)
{
	t_keys		*keys;
	t_sl_dir	dir;
	int			i;

	keys = &app->keys;
	if (!to_direction(keycode, &dir))
		return (0);
	i = find_held(keys, dir);
	if (i < 0)
		return (0);
	memmove(&keys->held[i], &keys->held[i + 1],
		(keys->count - i - 1) * sizeof(keys->held[0]));
	keys->count--;
	/* Retour à la touche précédente après un intervalle complet. */
	if (i == keys->count)
		keys->next_step = now_ms() + STEP_MS;
	return (0);
}

/* Les relâchements ne parviennent plus à une fenêtre sans le focus. */
int	on_focus_out(t_app *app)
{
	app->keys.count = 0;
	return (0);
}

/* Appelée en continu par la boucle MiniLibX. */
int	on_tick(t_app *app)
{
	t_keys	*keys;
	long	now;

	keys = &app->keys;
	now = now_ms();
	if (keys->count > 0 && !keys->halted && now >= keys->next_step)
	{
		keys->next_step = now + STEP_MS;
		step(app, keys->held[keys->count - 1]);
	}
	if (app->explosion.active)
	{
		app->dirty = true;
		if (now - app->explosion.start >= HIT_MS)
			app->explosion.active = false;
	}
	if (app->dirty)
	{
		app->dirty = false;
		render(app);
	}
	/*
	** Une image envoyée avant que la fenêtre soit réellement affichée peut
	** se perdre sans événement Expose (fenêtre noire sous WSLg) : on la
	** renvoie régulièrement.
	*/
	else if (now - app->last_present >= REFRESH_MS)
		present(app);
	/* La boucle ne dort jamais d'elle-même : on épargne le processeur. */
	usleep(10000);
	return (0);
}
