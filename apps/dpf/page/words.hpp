// SPDX-License-Identifier: GPL-3.0-only
// the words the page writes itself, in each language: page titles, the fault table and the statistics
#ifndef APPS_DPF_PAGE_WORDS_HPP
#define APPS_DPF_PAGE_WORDS_HPP
#include "apps/dpf/page/language.hpp"
#include "apps/dpf/page/values.hpp"

namespace dpf_page {
struct Words {
    const char* pages[page_count];
    const char *reading, *active, *stored, *pending, *none;
    const char *one, *many, *paged;  // one code, several, several over more screens: %u as in English
    const char *yes, *no, *unnamed;
    const char* life;  // the filter's km left and km done, in this order
    const char* left;  // the km left alone, for an engine control unit that does not count the km done
};

// s and t with a cedilla: the head unit's own font may lack the ones with a comma below
inline const Words& words_of(unsigned language) {
    static const Words all[language_count] = {
        {{"Bun venit", "DPF", "Motor", "Turbo", "Injecţie", "Baterie", "Cutie de viteze", "Coduri de eroare"},
         "Se citesc codurile de eroare...", "Activ", "Salvat", "În curs", "Nicio eroare în calculatorul motorului",
         "%u eroare în calculatorul motorului", "%u erori în calculatorul motorului",
         "%u erori, pagina %u din %u: apasă iar butonul", "da", "nu", "Fără descriere pentru acest cod",
         "Filtru: rămaşi %s km  |  parcurşi %s km", "Filtru: rămaşi %s km"},
        {{"Welcome", "DPF Monitor", "Engine", "Turbo", "Injection", "Battery", "Gearbox", "Fault Codes"},
         "Reading the fault codes...", "Active", "Stored", "Pending", "No fault codes in the engine control unit",
         "%u fault code in the engine control unit", "%u fault codes in the engine control unit",
         "%u fault codes, page %u of %u: press again", "yes", "no", "No short text for this code",
         "Filter: %s km left  |  %s km done", "Filter: %s km left"},
        {{"Accueil", "FAP", "Moteur", "Turbo", "Injection", "Batterie", "Boîte de vitesses", "Codes défaut"},
         "Lecture des codes défaut...", "Actif", "Passif", "Attente", "Aucun code défaut dans le moteur",
         "%u code défaut dans le calculateur moteur", "%u codes défaut dans le calculateur moteur",
         "%u codes défaut, page %u sur %u : appuyez encore", "oui", "non", "Pas de texte court pour ce code",
         "Filtre : reste %s km  |  parcourus %s km", "Filtre : reste %s km"},
        {{"Willkommen", "DPF", "Motor", "Turbo", "Einspritzung", "Batterie", "Getriebe", "Fehlercodes"},
         "Fehlercodes werden gelesen...", "Aktiv", "Passiv", "Offen", "Keine Fehlercodes im Motorsteuergerät",
         "%u Fehlercode im Motorsteuergerät", "%u Fehlercodes im Motorsteuergerät",
         "%u Fehlercodes, Seite %u von %u: Taste erneut", "ja", "nein", "Kein Kurztext zu diesem Code",
         "Filter: noch %s km  |  gefahren %s km", "Filter: noch %s km"}};
    return all[language < language_count ? language : unsigned(english)];
}
}
#endif
