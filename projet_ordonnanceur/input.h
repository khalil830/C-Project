#ifndef INPUT_H
#define INPUT_H

#include <stddef.h>

/* Lit une ligne (sans le '\n'). Retourne 0 si OK, -1 en cas de fin de flux (EOF). */
int read_line(const char *prompt, char *buf, size_t size);

/* Lit un entier dans [min, max] en redemandant tant que la saisie est invalide.
   Retourne 0 si OK, -1 en cas d'EOF. */
int read_int(const char *prompt, int min, int max, int *out);

/* Lit une chaine non vide, sans le caractere ';' (separateur du fichier de donnees). */
int read_name(const char *prompt, char *buf, size_t size);

#endif
