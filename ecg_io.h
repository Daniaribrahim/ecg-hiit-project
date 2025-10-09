#pragma once
#include <stddef.h>

/* Laddar en CSV/ASCII-fil med en siffra per rad (µV).
   - Accepterar decimalpunkt eller komma.
   - Hoppar över tomma/ogiltiga rader och kommentarer (#, ;).
   - Skriver till `buffer` upp till `max_n` värden.
   - Returnerar antal samples som faktiskt laddats. */
size_t load_csv(const char* path, double* buffer, size_t max_n);
