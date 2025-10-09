#include "ecg_io.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

static void normalize_decimal(char *s)
{
    for (char *p = s; *p; ++p)
    {
        if (*p == ',')
            *p = '.'; // ersätt decimalkomma med punkt
    }
}

size_t load_csv(const char *path, double *buffer, size_t max_n)
{
    if (!path || !buffer || max_n == 0) return 0; // ← rätt

  FILE* f = fopen(path, "r");
if (!f) {
    perror(path);
    return 0;
}


    size_t n = 0;
    char line[1024];

    while (fgets(line, sizeof(line), f))
    {
        char *p = line;

        // trimma inledande whitespace
        while (*p && isspace((unsigned char)*p))
            p++;

        // hoppa över tomma rader / kommentarer
        if (*p == '\0' || *p == '\n' || *p == '\r' || *p == '#' || *p == ';')
            continue;

        // ta bort radslut
        size_t L = strlen(p);
        while (L && (p[L - 1] == '\n' || p[L - 1] == '\r'))
            p[--L] = '\0';

        normalize_decimal(p);

        char *end = NULL;
        double v = strtod(p, &end);
        if (end != p)
        { // lyckades parsa något
            if (n < max_n)
                buffer[n++] = v;
            else
                break; // buffern är full
        }
        // ogiltig rad -> ignoreras
    }

    fclose(f);
    return n;
}
