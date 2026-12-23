#include <stdio.h>
#include <stdint.h>
#include "hal_system.h"

#define PUTCHAR_PROTOTYPE int fputc(int ch, FILE *f)

PUTCHAR_PROTOTYPE
{
return SER_PutChar(ch);
}
