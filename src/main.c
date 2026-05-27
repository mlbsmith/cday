#include "app.h"
#include "command.h"

int main(int argc, char **argv)
{
    return cday_run(argc, argv);
}

int cday_run(int argc, char **argv)
{
    return command_execute(argc, argv);
}

int app_safe_copy(char *dest, size_t dest_size, const char *src)
{
    size_t i;

    if (dest == 0 || dest_size == 0 || src == 0) {
        return -1;
    }

    for (i = 0; i + 1 < dest_size && src[i] != '\0'; i++) {
        dest[i] = src[i];
    }
    dest[i] = '\0';

    return src[i] == '\0' ? 0 : -1;
}

int app_starts_with(const char *text, const char *prefix)
{
    size_t i;

    if (text == 0 || prefix == 0) {
        return 0;
    }

    for (i = 0; prefix[i] != '\0'; i++) {
        if (text[i] != prefix[i]) {
            return 0;
        }
    }

    return 1;
}
