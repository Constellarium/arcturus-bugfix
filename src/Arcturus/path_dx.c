/* path.c and dx_check.c are one translation unit in the original build:
   they are adjacent in the code and in the string data. This file only
   pulls the two together, and the pair helps account for the seven
   compiler objects recorded in the executable's Rich header. */
#include "path.c"
#include "dx_check.c"
