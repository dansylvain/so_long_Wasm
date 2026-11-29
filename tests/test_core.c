/* Tests du cœur de so_long. Lancement depuis la racine : make test */
#include <stdio.h>
#include <string.h>
#include "../core/so_long_core.h"

static int	g_checks;
static int	g_failures;

#define CHECK(cond) check((cond), #cond, __LINE__)

static void	check(int ok, const char *text, int line)
{
	g_checks++;
	if (!ok && ++g_failures <= 20)
		printf("ÉCHEC ligne %d : %s\n", line, text);
}

static t_sl_error	load(t_sl_game *game, const char *text, int traps)
{
	return (sl_load_map(game, text, traps, 42));
}

/*
** Les cas relevés sur la validation d'origine, avec trois écarts voulus :
** saut de ligne final accepté, carte sans cristal et carte trop grande
** refusées.
*/
static void	test_validation(void)
{
	static t_sl_game	g;

	CHECK(load(&g, "11111\n1PCE1\n11111", 1) == SL_OK);
	CHECK(load(&g, "11111\n1PCE1\n11111\n", 1) == SL_OK);
	CHECK(load(&g, "11111\n1PCE1\n11111\n\n", 1) == SL_ERR_NOT_RECTANGULAR);
	CHECK(load(&g, "", 1) == SL_ERR_EMPTY);
	CHECK(load(&g, "\n", 1) == SL_ERR_EMPTY);
	CHECK(load(&g, "11111\n1P0E1\n11111", 1) == SL_ERR_NO_CRYSTAL);
	CHECK(load(&g, "1111\n1PC1\n1111", 1) == SL_ERR_EXIT);
	CHECK(load(&g, "1111\n1CE1\n1111", 1) == SL_ERR_PLAYER);
	CHECK(load(&g, "111111\n1PPCE1\n111111", 1) == SL_ERR_PLAYER);
	CHECK(load(&g, "111111\n1PCEE1\n111111", 1) == SL_ERR_EXIT);
	CHECK(load(&g, "11111\n1PXE1\n11111", 1) == SL_ERR_BAD_CHAR);
	CHECK(load(&g, "11111\n1PCE01\n11111", 1) == SL_ERR_NOT_RECTANGULAR);
	CHECK(load(&g, "11111\n1PCE0\n11111", 1) == SL_ERR_OPEN_WALL);
	CHECK(load(&g, "1", 1) == SL_ERR_OPEN_WALL);
	CHECK(load(&g, "1111111\n1PE1C11\n1111111", 1) == SL_ERR_UNREACHABLE);
	CHECK(load(&g, "1111111\n1PC1E11\n1111111", 1) == SL_ERR_UNREACHABLE);
	CHECK(load(&g, "111111\n1PECC1\n111111", 1) == SL_OK);
}

/* Couloir valide de width colonnes. */
static void	corridor(char *text, int width)
{
	memset(text, '1', 3 * width + 2);
	text[width] = '\n';
	text[2 * width + 1] = '\n';
	memset(text + width + 2, '0', width - 3);
	memcpy(text + width + 2, "PCE", 3);
	text[3 * width + 2] = '\0';
}

static void	test_limits(void)
{
	static t_sl_game	g;
	char				text[512];

	corridor(text, SL_MAX_SIZE);
	CHECK(load(&g, text, 1) == SL_OK);
	corridor(text, SL_MAX_SIZE + 1);
	CHECK(load(&g, text, 1) == SL_ERR_TOO_LARGE);
	corridor(text, 120);
	CHECK(load(&g, text, 1) == SL_ERR_TOO_LARGE);
}

static void	test_rules(void)
{
	static t_sl_game	g;

	/* Sans piège : on ramasse, la sortie s'ouvre, on gagne. */
	CHECK(load(&g, "111111\n1PCCE1\n111111", 0) == SL_OK);
	CHECK(sl_step(&g, SL_UP) == 0 && g.moves == 0);
	CHECK(sl_step(&g, SL_RIGHT) == (SL_EV_MOVED | SL_EV_COLLECTED));
	CHECK(!sl_exit_is_open(&g));
	CHECK(sl_step(&g, SL_RIGHT)
		== (SL_EV_MOVED | SL_EV_COLLECTED | SL_EV_EXIT_OPENED));
	CHECK(sl_step(&g, SL_RIGHT) == (SL_EV_MOVED | SL_EV_WON));
	CHECK(g.status == SL_WON && g.moves == 3 && g.hp == SL_START_HP);
	CHECK(sl_step(&g, SL_LEFT) == 0 && g.moves == 3);

	/* La sortie fermée se traverse comme du sol. */
	CHECK(load(&g, "111111\n1PECC1\n111111", 0) == SL_OK);
	CHECK(sl_step(&g, SL_RIGHT) == SL_EV_MOVED && g.status == SL_PLAYING);

	/* Un piège coûte un point de vie, puis la partie. */
	CHECK(load(&g, "111111\n1PCCE1\n111111", 0) == SL_OK);
	g.trapped_mask = 1u << g.types[g.player + 1];
	g.hp = 1;
	CHECK(sl_step(&g, SL_RIGHT)
		== (SL_EV_MOVED | SL_EV_EXPLODED | SL_EV_LOST));
	CHECK(g.status == SL_LOST && g.hp == 0 && g.known_trapped != 0);
}

/* Largeur d'abord depuis le joueur, sans traverser murs ni pièges. */
static int	first_step_to(const t_sl_game *g, int target)
{
	const int	offsets[4] = {-g->width, 1, g->width, -1};
	static int	queue[SL_MAX_CELLS];
	static int	first[SL_MAX_CELLS];
	int			head;
	int			tail;
	int			next;
	int			i;

	memset(first, -1, sizeof(first));
	first[g->player] = 4;
	queue[0] = g->player;
	tail = 1;
	for (head = 0; head < tail; head++)
	{
		for (i = 0; i < 4; i++)
		{
			next = queue[head] + offsets[i];
			if (first[next] != -1 || g->cells[next] == SL_WALL
				|| sl_is_trapped(g, next))
				continue ;
			first[next] = (queue[head] == g->player) ? i : first[queue[head]];
			if (next == target)
				return (first[next]);
			queue[tail++] = next;
		}
	}
	return (-1);
}

/* Joue la partie en évitant les pièges : elle doit toujours être gagnable. */
static int	autoplay(t_sl_game *g)
{
	int	target;
	int	dir;
	int	i;

	while (g->status == SL_PLAYING)
	{
		target = g->exit;
		for (i = 0; i < g->width * g->height && g->safe_left > 0; i++)
			if (g->cells[i] == SL_CRYSTAL && !sl_is_trapped(g, i))
				target = i;
		while (g->player != target && g->status == SL_PLAYING)
		{
			dir = first_step_to(g, target);
			if (dir < 0)
				return (0);
			sl_step(g, (t_sl_dir)dir);
		}
		if (target == g->exit && g->status == SL_PLAYING)
			return (0);
	}
	return (g->status == SL_WON && g->hp == SL_START_HP);
}

static int	count_bits(unsigned int mask)
{
	return ((mask & 1) + ((mask >> 1) & 1) + ((mask >> 2) & 1)
		+ ((mask >> 3) & 1));
}

static void	test_generation(void)
{
	static t_sl_game	g;
	static t_sl_game	twin;
	int					sizes[4][2] = {{5, 5}, {11, 9}, {21, 13}, {64, 64}};
	int					s;
	int					traps;
	uint32_t			seed;

	for (s = 0; s < 4; s++)
		for (traps = 0; traps <= SL_MAX_TRAP_TYPES; traps++)
			for (seed = 0; seed < (s == 3 ? 20u : 1000u); seed++)
			{
				CHECK(sl_generate(&g, sizes[s], traps, seed) == SL_OK);
				CHECK(sl_generate(&twin, sizes[s], traps, seed) == SL_OK);
				CHECK(memcmp(&g, &twin, sizeof(g)) == 0);
				CHECK(g.safe_left >= 1);
				CHECK(count_bits(g.trapped_mask) == traps);
				CHECK(autoplay(&g));
			}
	sizes[0][0] = 4;
	CHECK(sl_generate(&g, sizes[0], 1, 0) == SL_ERR_SIZE);
}

/* Les cartes du dépôt restent jouables, avec ou sans pièges. */
static void	test_repository_maps(void)
{
	static const char	*paths[] = {"maps/map1.ber", "maps/map2.ber",
		"maps/map4.ber"};
	static t_sl_game	g;
	static char			text[SL_MAX_CELLS + SL_MAX_SIZE + 1];
	FILE				*file;
	uint32_t			seed;
	int					i;

	for (i = 0; i < 3; i++)
	{
		file = fopen(paths[i], "r");
		CHECK(file != NULL);
		if (!file)
			continue ;
		text[fread(text, 1, sizeof(text) - 1, file)] = '\0';
		fclose(file);
		for (seed = 0; seed < 300; seed++)
		{
			CHECK(sl_load_map(&g, text, 1 + seed % 2, seed) == SL_OK);
			CHECK(g.safe_left >= 1 && g.trapped_mask != 0);
			CHECK(autoplay(&g));
		}
	}
}

int	main(void)
{
	test_validation();
	test_limits();
	test_rules();
	test_generation();
	test_repository_maps();
	printf("%d vérifications, %d échec(s)\n", g_checks, g_failures);
	return (g_failures != 0);
}
