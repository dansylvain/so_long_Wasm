/* Chargement des sprites XPM (chemins relatifs au dossier du projet). */
#include <stdio.h>
#include <string.h>
#include "app.h"

/* Numéros des fichiers dans assets/. */
#define GROUND_FILE 0
#define EXIT_FILE 20		/* cristal doré */
#define PLAYER_FILE 72
#define EXPLOSION_FILE 22	/* 5 séries de 10 images */

static bool	load(t_app *app, t_image *image, int number)
{
	char	path[32];
	int		width;
	int		height;
	int		bpp;
	int		line;
	int		endian;

	snprintf(path, sizeof(path), "assets/%d.xpm", number);
	image->ptr = mlx_xpm_file_to_image(app->mlx, path, &width, &height);
	if (!image->ptr || width != SPRITE_SIZE || height != SPRITE_SIZE)
		return (false);
	image->pixels = (unsigned int *)mlx_get_data_addr(image->ptr,
			&bpp, &line, &endian);
	image->stride = line / 4;
	return (bpp == 32);
}

bool	load_sprites(t_app *app)
{
	/* Vert, orange, violet, glace. */
	const int	crystals[SL_CRYSTAL_TYPES] = {13, 14, 16, 18};
	/* Série d'explosion assortie à la couleur de chaque cristal. */
	const int	series[SL_CRYSTAL_TYPES] = {2, 4, 1, 3};
	const int	rocks[ROCK_VARIANTS] = {2, 9, 7};
	t_sprites	*sprites;
	bool		ok;
	int			i;
	int			frame;

	sprites = &app->sprites;
	ok = load(app, &sprites->ground, GROUND_FILE)
		&& load(app, &sprites->exit, EXIT_FILE)
		&& load(app, &sprites->player, PLAYER_FILE);
	for (i = 0; ok && i < ROCK_VARIANTS; i++)
		ok = load(app, &sprites->rocks[i], rocks[i]);
	for (i = 0; ok && i < SL_CRYSTAL_TYPES; i++)
	{
		ok = load(app, &sprites->crystals[i], crystals[i]);
		for (frame = 0; ok && frame < EXPLOSION_FRAMES; frame++)
			ok = load(app, &sprites->explosions[i][frame],
					EXPLOSION_FILE + series[i] * EXPLOSION_FRAMES + frame);
	}
	return (ok);
}

/* t_sprites ne contient que des t_image : on les parcourt comme un tableau. */
void	free_sprites(t_app *app)
{
	t_image	*images;
	size_t	i;

	images = (t_image *)&app->sprites;
	for (i = 0; i < sizeof(app->sprites) / sizeof(t_image); i++)
		if (images[i].ptr)
			mlx_destroy_image(app->mlx, images[i].ptr);
	memset(&app->sprites, 0, sizeof(app->sprites));
}
