/* Fonctions partagées entre les fichiers du cœur, hors API publique. */
#ifndef SO_LONG_INTERNAL_H
# define SO_LONG_INTERNAL_H

# include "so_long_core.h"

/*
** Les grands tampons de travail du cœur sont statiques : la pile ne fait que
** 64 Ko par défaut en WebAssembly. Le cœur n'est donc pas réentrant, ce qui
** convient à un jeu sans threads.
*/

/*
** Marque dans seen les cases atteignables depuis le joueur. blocked, s'il
** n'est pas NULL, désigne des cases à traiter comme des murs.
*/
void		sl_flood(const t_sl_game *game, const bool *blocked, bool *seen);
void		sl_reset(t_sl_game *game);
/* Attribue types et pièges, sans jamais rendre la partie ingagnable. */
void		sl_place_traps(t_sl_game *game, int trap_types, uint32_t *rng);

/* Générateur pseudo-aléatoire propre : identique en natif et en Wasm. */
uint32_t	sl_random(uint32_t *state);
void		sl_shuffle(int *values, int count, uint32_t *rng);

#endif
