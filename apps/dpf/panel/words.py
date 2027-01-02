# SPDX-License-Identifier: GPL-3.0-only
# the words drawn into the images: English as the drawing code writes them, the other languages from their tables
from draw import font
import words_de
import words_fr
import words_ro

LANGUAGES = ("en", "ro", "fr", "de")
TABLES = {"ro": words_ro.WORDS, "fr": words_fr.WORDS, "de": words_de.WORDS}
# the head unit's own menus, in its font: Welcome, Animations, On, Off, Settings, Reboot and its Yes
MENUS = {"en": ("Welcome", "Animations", "On", "Off", "Settings", "Reboot", "Yes, reboot"),
         "ro": ("Bun venit", "Animaţii", "Pornite", "Oprite", "Setări", "Reboot", "Da, reboot"),
         "fr": ("Accueil", "Animations", "Activées", "Désactivées", "Paramètres", "Reboot", "Oui, reboot"),
         "de": ("Willkommen", "Animationen", "An", "Aus", "Einstellungen", "Reboot", "Ja, reboot")}
# the menu of the regeneration popup, On and Off
ALERTS = {"en": ("Regeneration alert", "On", "Off"), "ro": ("Alertă de regenerare", "Pornită", "Oprită"),
          "fr": ("Alerte de régénération", "Activée", "Désactivée"), "de": ("Hinweis bei Regeneration", "An", "Aus")}
# the menu that keeps the reader ready for five minutes, On and Off
RETURNS = {"en": ("Quick return (5 min)", "On", "Off"), "ro": ("Revenire rapidă (5 min)", "Pornită", "Oprită"),
           "fr": ("Retour rapide (5 min)", "Activé", "Désactivé"), "de": ("Schnelle Rückkehr (5 min)", "An", "Aus")}
# the button that takes the app off the head unit, and its Yes
UNINSTALLS = {"en": ("Uninstall", "Yes, uninstall"), "ro": ("Dezinstalare", "Da, dezinstalează"),
              "fr": ("Désinstaller", "Oui, désinstaller"), "de": ("Deinstallieren", "Ja, deinstallieren")}
current = ["en"]


# the lines of a texts archive for the description's text ids
def menu_lines(language):
    welcome, animations, on, off, settings, reboot, yes = MENUS[language]
    rows = [(1, "NBTmonitor"), (2, welcome), (90, animations), (91, on), (92, off), (93, settings),
            *enumerate(ALERTS[language], 94), (99, reboot), (100, yes), *enumerate(RETURNS[language], 101),
            *enumerate(UNINSTALLS[language], 104)]
    return "".join(f"{number}={text}\n" for number, text in rows)


def use(language):
    assert language in LANGUAGES, language
    current[0] = language


# a word without a translation stops the build
def of(english):
    return english if current[0] == "en" else TABLES[current[0]][english]


# the size at which the words fit the room: the one asked for, or the next smaller one that does
def fit(words, size, room, weight="Medium"):
    while size > 12 and font(size, weight).getlength(words) > room:
        size -= 1
    assert font(size, weight).getlength(words) <= room, (words, size, room)
    return size
