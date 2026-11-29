/*
** Cœur de so_long : règles, validation et génération des cartes.
** Aucune dépendance graphique, aucun accès aux fichiers, aucune allocation :
** le même code sert à la version MiniLibX et à la version WebAssembly.
*/
#ifndef SO_LONG_CORE_H
# define SO_LONG_CORE_H

# include <stdbool.h>
# include <stddef.h>
# include <stdint.h>

/* Dimensions admises, murs d'enceinte compris. */
# define SL_MIN_SIZE 3
# define SL_MIN_GENERATED_SIZE 5
# define SL_MAX_SIZE 64
# define SL_MAX_CELLS (SL_MAX_SIZE * SL_MAX_SIZE)

/* Réglages de jeu : à ajuster selon le ressenti. */
# define SL_START_HP 3
# define SL_WALL_PERCENT 22		/* murs intérieurs d'une carte générée */
# define SL_CELLS_PER_CRYSTAL 9	/* un cristal pour n cases intérieures */
# define SL_MIN_CRYSTALS 4

# define SL_CRYSTAL_TYPES 4		/* l'or est réservé à la sortie */
# define SL_MAX_TRAP_TYPES 3

typedef enum e_sl_error
{
	SL_OK,
	SL_ERR_EMPTY,
	SL_ERR_TOO_LARGE,
	SL_ERR_NOT_RECTANGULAR,
	SL_ERR_BAD_CHAR,
	SL_ERR_OPEN_WALL,
	SL_ERR_PLAYER,
	SL_ERR_EXIT,
	SL_ERR_NO_CRYSTAL,
	SL_ERR_UNREACHABLE,
	SL_ERR_SIZE
}	t_sl_error;

typedef enum e_sl_dir
{
	SL_UP,
	SL_RIGHT,
	SL_DOWN,
	SL_LEFT
}	t_sl_dir;

typedef enum e_sl_status
{
	SL_PLAYING,
	SL_WON,
	SL_LOST
}	t_sl_status;

/* Ce qu'un pas a provoqué (combinaison de bits ; 0 = rien n'a bougé). */
typedef enum e_sl_event
{
	SL_EV_MOVED = 1,
	SL_EV_COLLECTED = 2,
	SL_EV_EXPLODED = 4,
	SL_EV_EXIT_OPENED = 8,
	SL_EV_WON = 16,
	SL_EV_LOST = 32
}	t_sl_event;

typedef enum e_sl_cell
{
	SL_FLOOR,
	SL_WALL,
	SL_CRYSTAL
}	t_sl_cell;

/*
** État complet d'une partie. Les cases sont rangées ligne par ligne :
** index = y * width + x.
*/
typedef struct s_sl_game
{
	int			width;
	int			height;
	uint8_t		cells[SL_MAX_CELLS];	/* t_sl_cell */
	uint8_t		types[SL_MAX_CELLS];	/* type du cristal, 0 à 3 */
	int			player;
	int			exit;
	int			hp;
	int			moves;
	int			safe_left;		/* cristaux sûrs restant à ramasser */
	uint8_t		trapped_mask;	/* types piégés : secret pour le joueur */
	uint8_t		known_trapped;	/* types révélés par une explosion */
	uint8_t		known_safe;		/* types ramassés sans dommage */
	uint8_t		last_type;		/* type du dernier cristal touché */
	t_sl_status	status;
}	t_sl_game;

/*
** Charge une carte au format .ber (0 1 C E P). Le contenu de game n'est
** valable que si le retour est SL_OK. La graine fixe le type des cristaux.
*/
t_sl_error	sl_load_map(t_sl_game *game, const char *text,
				int trap_types, uint32_t seed);
/* Génère une carte jouable : mêmes paramètres, même carte. */
t_sl_error	sl_generate(t_sl_game *game, const int size[2],
				int trap_types, uint32_t seed);
/* Avance d'une case et renvoie les événements (t_sl_event). */
int			sl_step(t_sl_game *game, t_sl_dir dir);
bool		sl_exit_is_open(const t_sl_game *game);
bool		sl_is_trapped(const t_sl_game *game, int index);
const char	*sl_error_message(t_sl_error error);

#endif
