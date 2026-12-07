#include "preferences.h"
#include <string.h>
#include <ctype.h>
bool network_credentials_valid(const network_credentials_t *c) {
    if (c->version != PREFERENCES_VERSION || c->enabled > 1 ||
        !memchr(c->ssid, 0, sizeof(c->ssid)) || !memchr(c->password, 0, sizeof(c->password)))
        return false;
    size_t n = strlen(c->password);
    if (c->enabled && !c->ssid[0])
        return false;
    if (n == 64) {
        for (size_t i = 0; i < n; i++)
            if (!isxdigit((unsigned char)c->password[i]))
                return false;
        return true;
    }
    if (n && (n < 8 || n > 63))
        return false;
    for (size_t i = 0; i < n; i++)
        if ((unsigned char)c->password[i] < 32 || (unsigned char)c->password[i] > 126)
            return false;
    return true;
}
const char *network_phase_text(network_phase_t p) {
    static const char *names[] = {"Wi-Fi desligado",   "Conectando...",   "Obtendo hora...",
                                  "Hora sincronizada", "Reconectando...", "Falha de conexão"};
    return (unsigned)p < sizeof(names) / sizeof(names[0]) ? names[p] : "Wi-Fi indisponível";
}
