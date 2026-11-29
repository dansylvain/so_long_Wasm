/* Dessin élémentaire dans l'image en mémoire, découpé à ses bords. */
#include "app.h"

/* Pixel transparent d'une image XPM chargée par MiniLibX. */
#define TRANSPARENT 0xFF000000u

static void	put_pixel(t_app *app, int x, int y, unsigned int color)
{
	if (x >= 0 && x < app->width && y >= 0 && y < app->height)
		app->frame.pixels[y * app->frame.stride + x] = color;
}

void	fill_rect(t_app *app, t_rect rect, unsigned int color)
{
	int	x;
	int	y;

	for (y = rect.y; y < rect.y + rect.height; y++)
		for (x = rect.x; x < rect.x + rect.width; x++)
			put_pixel(app, x, y, color);
}

/* Assombrit une zone de moitié, pour détacher ce qui sera dessiné dessus. */
void	dim_rect(t_app *app, t_rect rect)
{
	unsigned int	*pixel;
	int				x;
	int				y;

	for (y = rect.y; y < rect.y + rect.height; y++)
	{
		for (x = rect.x; x < rect.x + rect.width; x++)
		{
			pixel = &app->frame.pixels[y * app->frame.stride + x];
			*pixel = (*pixel >> 1) & 0x7F7F7Fu;
		}
	}
}

/* Dessine un sprite agrandi ou réduit à size pixels de côté. */
void	blit(t_app *app, const t_image *sprite, const int at[2], int size)
{
	unsigned int	color;
	int				x;
	int				y;

	for (y = 0; y < size; y++)
	{
		for (x = 0; x < size; x++)
		{
			color = sprite->pixels[y * SPRITE_SIZE / size * sprite->stride
				+ x * SPRITE_SIZE / size];
			if (color != TRANSPARENT)
				put_pixel(app, at[0] + x, at[1] + y, color);
		}
	}
}
