# **************************************************************************** #
#                                                                              #
#                                                         :::      ::::::::    #
#    Makefile                                           :+:      :+:    :+:    #
#                                                     +:+ +:+         +:+      #
#    By: dsylvain <dsylvain@student.42.fr>          +#+  +:+       +#+         #
#                                                 +#+#+#+#+#+   +#+            #
#    Created: 2024/01/06 05:50:42 by dsylvain          #+#    #+#              #
#    Updated: 2024/01/16 05:43:18 by dsylvain         ###   ########.fr        #
#                                                                              #
# **************************************************************************** #

NAME = so_long

CC = cc

CFLAGS = -Wall -Wextra -Werror -O2

MLX = mlx_linux/libmlx_Linux.a

MLXFLAGS = -Lmlx_linux -lmlx_Linux -lXext -lX11 -lm -lz

LIBFT = libft/libft.a

FT_PRINTF = ft_printf/libftprintf.a

# Cœur du jeu : sans MiniLibX, partagé avec la version web et les tests
CORE_SRC =	core/random.c \
			core/flood.c \
			core/map.c \
			core/traps.c \
			core/generate.c \
			core/rules.c \
			core/errors.c

# Version native
SRC =	src/main.c \
		src/options.c \
		src/assets.c \
		src/render.c \
		src/draw.c \
		src/font.c \
		src/input.c

OBJ = $(SRC:.c=.o) $(CORE_SRC:.c=.o)

HEADERS = src/app.h core/so_long_core.h core/internal.h

all: $(NAME)

$(NAME): $(OBJ) $(LIBFT) $(FT_PRINTF) $(MLX)
	@$(CC) $(OBJ) -o $(NAME) $(FT_PRINTF) $(LIBFT) $(MLXFLAGS)
	@echo "\033[0;32mCompilation successful\033[0m"

$(LIBFT):
	@make -s -C libft

$(FT_PRINTF):
	@make -s -C ft_printf

$(MLX):
	@make -s -C mlx_linux

%.o: %.c $(HEADERS)
	@printf "%-80s" $<
	@{ $(CC) $(CFLAGS) -Imlx_linux -c $< -o $@; } 2>&1 || \
		(echo ""; echo "\033[0;31mCompilation of $< failed\033[0m"; exit 1)
	@echo "\033[0;32mcompiled\033[0m"

clean:
	@rm	-f	$(OBJ)
	@rm	-rf	tests/build
	@make -s -C libft clean
	@make -s -C ft_printf clean

fclean: clean
	@rm	-f	$(NAME)
	@make -s -C libft fclean
	@make -s -C ft_printf fclean

re:	fclean	all

TEST_FLAGS = -std=c99 -Wall -Wextra -Werror -pedantic -g \
			-fsanitize=address,undefined -fno-sanitize-recover=all

test: tests/test_core.c $(CORE_SRC) core/so_long_core.h core/internal.h
	@mkdir -p tests/build
	@$(CC) $(TEST_FLAGS) tests/test_core.c $(CORE_SRC) -o tests/build/test_core
	@./tests/build/test_core

.PHONY: all clean fclean re test
