NAME		:= libftprintf.a

CC			:= cc
CFLAGS		:= -Wall -Wextra -Werror
CPPFLAGS	:= -I headers -MMD -MP
AR			:= ar rcs
RM			:= rm -rf

SRC_DIR		:= src
OBJ_DIR		:= obj

SRCS		:= \
	printf.c \
	format.c \
	flags.c \
	tag.c \
	value.c \
	types/common.c \
	types/signed.c \
	types/unsigned.c \
	types/pointer.c \
	types/double.c \
	types/char.c \
	types/string.c \
	libft/ft_isdigit.c \
	libft/ft_max.c \
	libft/ft_min.c \
	libft/ft_memcpy.c \
	libft/ft_memset.c \
	libft/ft_strlen.c

OBJS		:= $(addprefix $(OBJ_DIR)/, $(SRCS:.c=.o))
DEPS		:= $(OBJS:.o=.d)

TESTER		:= tester
TESTER_SRC	:= tests/tester.c

# ---------------------------------------------------------------------------- #

.DEFAULT_GOAL := all

all: $(NAME)

$(NAME): $(OBJS)
	@$(AR) $@ $^
	@printf "\033[32m✔ built %s\033[0m\n" "$@"

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c Makefile
	@mkdir -p $(@D)
	@printf "\033[36m  CC\033[0m %s\n" "$<"
	@$(CC) $(CFLAGS) $(CPPFLAGS) -c $< -o $@

bonus: all

test: $(TESTER)
	@./$(TESTER) $(ARGS)

$(TESTER): $(TESTER_SRC) $(NAME)
	@$(CC) -Wall -Wextra -Wno-format -g -I headers $< $(NAME) -lm -o $@

debug: CFLAGS += -g3 -fsanitize=address,undefined
debug: re

clean:
	@$(RM) $(OBJ_DIR)
	@printf "\033[33m✘ removed objects\033[0m\n"

fclean: clean
	@$(RM) $(NAME) $(TESTER)
	@printf "\033[33m✘ removed %s\033[0m\n" "$(NAME)"

re: fclean
	@$(MAKE) --no-print-directory all

-include $(DEPS)

.PHONY: all bonus test debug clean fclean re
