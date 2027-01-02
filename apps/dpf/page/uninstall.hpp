// SPDX-License-Identifier: GPL-3.0-only
// what the popup says after OPTION > Settings > Uninstall was confirmed, in each language
#ifndef APPS_DPF_PAGE_UNINSTALL_HPP
#define APPS_DPF_PAGE_UNINSTALL_HPP
#include "apps/dpf/page/language.hpp"
#include "platform/sport-page/screen.hpp"

namespace dpf_page {
// marked: the request was saved. xdrive: the car has the switch, which goes away with the app.
// s and t with a cedilla, as in the page's other words
inline const sport_page::Message& uninstall_message(unsigned language, bool marked, bool xdrive) {
    static const sport_page::Message plain[language_count] = {
        {"Dezinstalare NBTmonitor", {"Se şterge la următoarea repornire", "a unităţii, de exemplu cu Reboot."}, "OK"},
        {"Uninstall NBTmonitor", {"It is removed at the next restart", "of the head unit, e.g. with Reboot."}, "OK"},
        {"Désinstaller NBTmonitor", {"Supprimé au prochain redémarrage", "de l'unité, par exemple avec Reboot."}, "OK"},
        {"NBTmonitor deinstallieren", {"Entfernt beim nächsten Neustart der", "Headunit, z. B. mit Reboot."}, "OK"}};
    static const sport_page::Message switched[language_count] = {
        {"Dezinstalare NBTmonitor", {"Se şterge la următoarea repornire.", "Dacă xDrive e OFF, pune-l întâi ON."},
         "OK"},
        {"Uninstall NBTmonitor", {"It is removed at the next restart.", "If xDrive is OFF, switch it ON first."}, "OK"},
        {"Désinstaller NBTmonitor", {"Supprimé au prochain redémarrage.", "Si xDrive est sur OFF, remettez ON."}, "OK"},
        {"NBTmonitor deinstallieren", {"Entfernt beim nächsten Neustart.", "Steht xDrive auf OFF, erst auf ON."},
         "OK"}};
    static const sport_page::Message failed[language_count] = {
        {"Dezinstalare NBTmonitor", {"Cererea nu a putut fi salvată.", "Încearcă din nou sau de pe PC."}, "OK"},
        {"Uninstall NBTmonitor", {"The request could not be saved.", "Try again, or use the setup on the PC."}, "OK"},
        {"Désinstaller NBTmonitor", {"La demande n'a pas été enregistrée.", "Réessayez ou utilisez le PC."}, "OK"},
        {"NBTmonitor deinstallieren", {"Die Anfrage wurde nicht gespeichert.", "Erneut versuchen oder am PC."},
         "OK"}};
    const unsigned spoken = language < language_count ? language : unsigned(english);
    return !marked ? failed[spoken] : xdrive ? switched[spoken] : plain[spoken];
}
}
#endif
