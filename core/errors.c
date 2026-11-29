#include "so_long_core.h"

/* Messages en anglais : ils sont affichés au joueur. */
const char	*sl_error_message(t_sl_error error)
{
	static const char	*messages[] = {
		"valid map",
		"the map is empty",
		"the map is larger than 64 x 64",
		"the map is not rectangular",
		"the map contains a character other than 0, 1, C, E or P",
		"the map is not closed by walls",
		"the map needs exactly one player (P)",
		"the map needs exactly one exit (E)",
		"the map needs at least one crystal (C)",
		"a crystal or the exit cannot be reached",
		"the requested map size is out of range"
	};

	if ((unsigned int)error > SL_ERR_SIZE)
		return ("unknown error");
	return (messages[error]);
}
