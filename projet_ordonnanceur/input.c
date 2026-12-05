#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include "input.h"

int read_line(const char *prompt, char *buf, size_t size)
{
    if (prompt) {
        printf("%s", prompt);
        fflush(stdout);
    }
    if (!fgets(buf, (int)size, stdin))
        return -1;

    size_t len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[len - 1] = '\0';
    } else {
        /* ligne trop longue : on vide le reste du tampon d'entree */
        int c;
        while ((c = getchar()) != '\n' && c != EOF)
            ;
    }
    return 0;
}

int read_int(const char *prompt, int min, int max, int *out)
{
    char buf[64];

    for (;;) {
        if (read_line(prompt, buf, sizeof buf) != 0)
            return -1;

        char *end;
        errno = 0;
        long v = strtol(buf, &end, 10);

        if (end == buf || errno == ERANGE) {
            puts("  Saisie invalide : entrez un nombre entier.");
            continue;
        }
        while (isspace((unsigned char)*end))
            end++;
        if (*end != '\0') {
            puts("  Saisie invalide : entrez un nombre entier.");
            continue;
        }
        if (v < min || v > max) {
            printf("  Valeur hors limites (%d a %d).\n", min, max);
            continue;
        }
        *out = (int)v;
        return 0;
    }
}

int read_name(const char *prompt, char *buf, size_t size)
{
    for (;;) {
        if (read_line(prompt, buf, size) != 0)
            return -1;
        if (buf[0] == '\0') {
            puts("  Le nom ne peut pas etre vide.");
            continue;
        }
        if (strchr(buf, ';')) {
            puts("  Le caractere ';' est interdit dans le nom.");
            continue;
        }
        return 0;
    }
}
