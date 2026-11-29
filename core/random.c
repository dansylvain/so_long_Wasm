#include "internal.h"

/* splitmix32 : court, déterministe, suffisant pour un jeu. */
uint32_t	sl_random(uint32_t *state)
{
	uint32_t	value;

	*state += 0x9e3779b9u;
	value = *state;
	value = (value ^ (value >> 16)) * 0x21f0aaadu;
	value = (value ^ (value >> 15)) * 0x735a2d97u;
	return (value ^ (value >> 15));
}

/* Mélange de Fisher-Yates. */
void	sl_shuffle(int *values, int count, uint32_t *rng)
{
	int	i;
	int	j;
	int	tmp;

	for (i = count - 1; i > 0; i--)
	{
		j = (int)(sl_random(rng) % (uint32_t)(i + 1));
		tmp = values[i];
		values[i] = values[j];
		values[j] = tmp;
	}
}
