/* ini.c and ui.c are one translation unit in the original build: the ini
   parser sits immediately before the button and wallpaper code. This file
   only pulls the two together, and the pair helps account for the seven
   compiler objects recorded in the executable's Rich header. */
#include "ini.c"
#include "ui.c"
