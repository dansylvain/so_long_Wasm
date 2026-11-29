/* Arguments de la ligne de commande et lancement d'une partie. */
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include "app.h"
#include "../ft_printf/ft_printf.h"

/* Assez grand pour toute carte valide ; au-delà, elle est trop grande. */
#define MAP_TEXT_MAX (SL_MAX_CELLS + SL_MAX_SIZE + 2)

static bool	is_ber_file(const char *path)
{
	size_t	length;

	length = strlen(path);
	return (length > 4 && strcmp(path + length - 4, ".ber") == 0);
}

/* Renvoie le contenu du fichier, ou NULL s'il est illisible. */
static char	*read_map(const char *path)
{
	char	*text;
	ssize_t	read_size;
	size_t	total;
	int		fd;

	fd = open(path, O_RDONLY);
	if (fd == -1)
		return (NULL);
	text = calloc(MAP_TEXT_MAX + 1, 1);
	total = 0;
	read_size = 1;
	while (text && read_size > 0 && total < MAP_TEXT_MAX)
	{
		read_size = read(fd, text + total, MAP_TEXT_MAX - total);
		if (read_size > 0)
			total += read_size;
	}
	close(fd);
	/* Un octet nul tronquerait la carte sans que le cœur le voie. */
	if (text && (read_size < 0 || strlen(text) != total))
		return (free(text), NULL);
	return (text);
}

static bool	parse_number(const char *text, char end, unsigned long *value)
{
	char	*rest;

	if (*text < '0' || *text > '9')
		return (false);
	*value = strtoul(text, &rest, 10);
	return (*rest == end);
}

static bool	parse_size(const char *text, int size[2])
{
	unsigned long	width;
	unsigned long	height;
	const char		*cross;

	cross = strchr(text, 'x');
	if (!cross || !parse_number(text, 'x', &width)
		|| !parse_number(cross + 1, '\0', &height)
		|| width > 1000 || height > 1000)
		return (false);
	size[0] = (int)width;
	size[1] = (int)height;
	return (true);
}

static bool	parse_flag(t_options *options, char **argv, int *i, bool *random)
{
	unsigned long	seed;

	if (strcmp(argv[*i], "--hard") == 0)
		options->trap_types = 2;
	else if (strcmp(argv[*i], "--random") == 0)
		*random = true;
	else if (strcmp(argv[*i], "--size") == 0 && argv[*i + 1])
		return (parse_size(argv[++*i], options->size));
	else if (strcmp(argv[*i], "--seed") == 0 && argv[*i + 1]
		&& parse_number(argv[*i + 1], '\0', &seed))
	{
		options->seed = (uint32_t)seed;
		(*i)++;
	}
	else if (argv[*i][0] != '-' && !options->map_path)
		options->map_path = argv[*i];
	else
		return (false);
	return (true);
}

/* Il faut soit une carte .ber, soit --random. */
bool	parse_options(t_options *options, int argc, char **argv)
{
	bool	random;
	int		i;

	options->size[0] = 15;
	options->size[1] = 11;
	options->trap_types = 1;
	options->seed = (uint32_t)time(NULL);
	random = false;
	for (i = 1; i < argc; i++)
		if (!parse_flag(options, argv, &i, &random))
			return (false);
	return (random != (options->map_path != NULL));
}

static t_sl_error	build_game(t_app *app)
{
	t_options	*options;

	options = &app->options;
	if (options->map_path)
		return (sl_load_map(&app->game, options->map_text,
				options->trap_types, options->seed));
	return (sl_generate(&app->game, options->size,
			options->trap_types, options->seed));
}

/* Charge ou génère la carte correspondant à la graine courante. */
const char	*start_game(t_app *app)
{
	t_options	*options;
	t_sl_error	error;

	options = &app->options;
	memset(&app->keys, 0, sizeof(app->keys));
	app->explosion.active = false;
	app->dirty = true;
	if (options->map_path && !options->map_text)
	{
		if (!is_ber_file(options->map_path))
			return ("the map file must have a .ber extension");
		options->map_text = read_map(options->map_path);
		if (!options->map_text)
			return ("cannot read the map file");
	}
	error = build_game(app);
	if (error != SL_OK)
		return (sl_error_message(error));
	ft_printf("seed: %u\n", options->seed);
	return (NULL);
}
