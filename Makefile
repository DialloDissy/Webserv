NAME		:= webserv
NAME_DEBUG	:= $(NAME)_debug

#--------------------------------------------------------------------------------#
#   INGREDIENTS                                                                  #
#--------------------------------------------------------------------------------#

SRC_DIR		:= ./
INC_DIR		:= ./

OBJ		:= obj
OBJ_DEBUG	:= obj_debug

DEBUG           ?= 0
# Conditional settings based on DEBUG value
ifeq ($(DEBUG), 1)
    PROG        := $(NAME_DEBUG)
    OBJ_DIR     := $(OBJ_DEBUG)
    CPPFLAGS    += -g
else
    PROG	:= $(NAME)
    OBJ_DIR     := $(OBJ)
endif


SRCS		:= \
	main.cpp \
	ServerConf.cpp\
	Client.cpp \
	Request.cpp \
	Response.cpp \
	utils.cpp \
	CommandParser.cpp \
	Logger.cpp \
	LogStream.cpp \
	HandlerCgi.cpp \
	Server.cpp \
	ClientManager.cpp \

SRCS            := $(SRCS:%=$(SRC_DIR)/%)
OBJS            := $(SRCS:$(SRC_DIR)/%.cpp=$(OBJ_DIR)/%.o)
DEPS		:= $(OBJS:.o=.d)


CPP		:= c++
CPPFLAGS	+= -Wall -Wextra -Werror -std=c++98 -I$(INC_DIR) -MMD -MP

#--------------------------------------------------------------------------------#
#   UTENSILS                                                                     #
#--------------------------------------------------------------------------------#
RM				:= rm -f
MAKEFLAGS		+= --no-print-directory
DIR_DUP			= mkdir -p $(@D)

#--------------------------------------------------------------------------------#
#   RECIPES                                                                      #
#--------------------------------------------------------------------------------#
all: $(PROG)

$(PROG): $(OBJS)
	$(CPP) $(CPPFLAGS) $(OBJS) -o $(PROG) 
	$(info CREATED $(PROG))

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp
	$(DIR_DUP)
	$(CPP) $(CPPFLAGS) -c $< -o $@
	$(info CREATED $@)

debug:
	$(MAKE) DEBUG=1

www:
	git clone https://github.com/s-t-e-v/webserv_demo www
	mkdir -p www/website1/uploads

# Valgrind runs
v: debug
	valgrind --leak-check=full ./$(NAME_DEBUG) $(ARGS)

vv: debug
	valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./$(NAME_DEBUG) $(ARGS)

# Clean object files
clean:
	$(RM) -r $(OBJ) $(OBJ_DEBUG)

# Clean binaries and object files
fclean: clean
	$(RM) $(NAME) $(NAME_DEBUG)

# Rebuild everything
re: fclean all

# Include dependency files (for header files changes)
-include $(DEPS)

#--------------------------------------------------------------------------------#
#   SPEC                                                                         #
#--------------------------------------------------------------------------------#

.PHONY: all debug v vv clean fclean re
.SILENT:
