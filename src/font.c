/*
** Police pixel 5 x 7, agrandie à volonté : celle de MiniLibX est minuscule.
** Chaque glyphe tient en 7 lignes de 5 bits, bit de poids fort à gauche.
** Les minuscules sont affichées en capitales.
*/
#include <ctype.h>
#include <string.h>
#include "app.h"

static const char			g_chars[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
	"0123456789!:/.";

static const unsigned char	g_glyphs[][7] = {
{14, 17, 17, 31, 17, 17, 17}, {30, 17, 17, 30, 17, 17, 30},
{14, 17, 16, 16, 16, 17, 14}, {30, 17, 17, 17, 17, 17, 30},
{31, 16, 16, 30, 16, 16, 31}, {31, 16, 16, 30, 16, 16, 16},
{14, 17, 16, 23, 17, 17, 15}, {17, 17, 17, 31, 17, 17, 17},
{14, 4, 4, 4, 4, 4, 14}, {7, 2, 2, 2, 2, 18, 12},
{17, 18, 20, 24, 20, 18, 17}, {16, 16, 16, 16, 16, 16, 31},
{17, 27, 21, 21, 17, 17, 17}, {17, 17, 25, 21, 19, 17, 17},
{14, 17, 17, 17, 17, 17, 14}, {30, 17, 17, 30, 16, 16, 16},
{14, 17, 17, 17, 21, 18, 13}, {30, 17, 17, 30, 20, 18, 17},
{15, 16, 16, 14, 1, 1, 30}, {31, 4, 4, 4, 4, 4, 4},
{17, 17, 17, 17, 17, 17, 14}, {17, 17, 17, 17, 17, 10, 4},
{17, 17, 17, 21, 21, 21, 10}, {17, 17, 10, 4, 10, 17, 17},
{17, 17, 17, 10, 4, 4, 4}, {31, 1, 2, 4, 8, 16, 31},
{14, 17, 19, 21, 25, 17, 14}, {4, 12, 4, 4, 4, 4, 14},
{14, 17, 1, 2, 4, 8, 31}, {31, 2, 4, 2, 1, 17, 14},
{2, 6, 10, 18, 31, 2, 2}, {31, 16, 30, 1, 1, 17, 14},
{6, 8, 16, 30, 17, 17, 14}, {31, 1, 2, 4, 8, 8, 8},
{14, 17, 17, 14, 17, 17, 14}, {14, 17, 17, 15, 1, 2, 12},
{4, 4, 4, 4, 4, 0, 4}, {0, 12, 12, 0, 12, 12, 0},
{0, 1, 2, 4, 8, 16, 0}, {0, 0, 0, 0, 0, 12, 12}
};

/* Largeur en pixels : 6 colonnes par caractère, sans l'espace final. */
int	text_width(const char *text, int scale)
{
	return (((int)strlen(text) * 6 - 1) * scale);
}

static void	draw_glyph(t_app *app, const unsigned char *rows,
				const int at[2], const t_style *style)
{
	int	row;
	int	column;

	for (row = 0; row < 7; row++)
		for (column = 0; column < 5; column++)
			if (rows[row] >> (4 - column) & 1)
				fill_rect(app, (t_rect){at[0] + column * style->scale,
					at[1] + row * style->scale,
					style->scale, style->scale}, style->color);
}

/* Les caractères absents de la police laissent un blanc. */
void	draw_text(t_app *app, const char *text, const int at[2], t_style style)
{
	const char	*found;
	int			position[2];

	position[0] = at[0];
	position[1] = at[1];
	for (; *text; text++)
	{
		found = strchr(g_chars, toupper((unsigned char)*text));
		if (found)
			draw_glyph(app, g_glyphs[found - g_chars], position, &style);
		position[0] += 6 * style.scale;
	}
}
