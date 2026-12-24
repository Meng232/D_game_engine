file(GLOB_RECURSE GG ./  *.cpp  *.c)

add_library(gg_lib  ${GG} "gameBase.h")