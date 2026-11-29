#include <stdlib.h>
#include <X11/XKBlib.h>
#include "mlx_int.h"
#include "app.h"
#include "../ft_printf/ft_printf.h"

static int	fail(const char *message)
{
	if (write(2, "Error\n", 6) > 0 && message)
	{
		ft_putstr_fd((char *)message, 2);
		ft_putstr_fd("\n", 2);
	}
	return (1);
}

/* Réduit les cases de moitié tant que la carte dépasse de l'écran. */
static void	choose_layout(t_app *app)
{
	int	screen_width;
	int	screen_height;

	mlx_get_screen_size(app->mlx, &screen_width, &screen_height);
	app->tile = SPRITE_SIZE;
	while (app->tile > 16 && (app->game.width * app->tile > screen_width
			|| app->game.height * app->tile + HUD_HEIGHT
			> screen_height - 80))
		app->tile /= 2;
	app->width = app->game.width * app->tile;
	if (app->width < MIN_WIDTH)
		app->width = MIN_WIDTH;
	app->height = app->game.height * app->tile + HUD_HEIGHT;
}

static bool	open_window(t_app *app)
{
	int	bpp;
	int	line;
	int	endian;

	choose_layout(app);
	app->win = mlx_new_window(app->mlx, app->width, app->height, "so_long");
	app->frame.ptr = mlx_new_image(app->mlx, app->width, app->height);
	if (!app->win || !app->frame.ptr)
		return (false);
	app->frame.pixels = (unsigned int *)mlx_get_data_addr(app->frame.ptr,
			&bpp, &line, &endian);
	app->frame.stride = line / 4;
	return (bpp == 32);
}

static int	on_close(t_app *app)
{
	mlx_loop_end(app->mlx);
	return (0);
}

static int	on_expose(t_app *app)
{
	app->dirty = true;
	return (0);
}

static void	run(t_app *app)
{
	Bool	supported;

	/*
	** Sans cela, X11 intercale de faux relâchements quand une touche reste
	** enfoncée, et la cadence dépendrait des réglages du clavier.
	*/
	XkbSetDetectableAutoRepeat(((t_xvar *)app->mlx)->display, True,
		&supported);
	mlx_hook(app->win, DestroyNotify, 0L, on_close, app);
	mlx_hook(app->win, KeyPress, KeyPressMask, on_key_press, app);
	mlx_hook(app->win, KeyRelease, KeyReleaseMask, on_key_release, app);
	mlx_hook(app->win, FocusOut, FocusChangeMask, on_focus_out, app);
	mlx_expose_hook(app->win, on_expose, app);
	mlx_loop_hook(app->mlx, on_tick, app);
	app->dirty = true;
	mlx_loop(app->mlx);
}

static void	cleanup(t_app *app)
{
	free_sprites(app);
	if (app->mlx)
	{
		if (app->frame.ptr)
			mlx_destroy_image(app->mlx, app->frame.ptr);
		if (app->win)
			mlx_destroy_window(app->mlx, app->win);
		mlx_destroy_display(app->mlx);
		free(app->mlx);
	}
	free(app->options.map_text);
}

int	main(int argc, char **argv)
{
	static t_app	app;
	const char		*message;

	if (!parse_options(&app.options, argc, argv))
		return (fail("usage: ./so_long <map.ber | --random> "
				"[--size WxH] [--hard] [--seed N]"));
	message = start_game(&app);
	if (message)
		return (cleanup(&app), fail(message));
	app.mlx = mlx_init();
	if (!app.mlx)
		message = "cannot open the display";
	else if (!load_sprites(&app))
		message = "cannot load the sprites (run from the project folder)";
	else if (!open_window(&app))
		message = "cannot create the window";
	else
		run(&app);
	cleanup(&app);
	if (message)
		return (fail(message));
	return (0);
}
