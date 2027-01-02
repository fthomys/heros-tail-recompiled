#ifndef HEROS_TAIL_LAUNCHER_TEXTS_H
#define HEROS_TAIL_LAUNCHER_TEXTS_H

#include "../settings.h"

/* What the launcher says beside the texts of the menu in the game (menu_texts.h), in the game's six languages:
 * English, German, French, Spanish, Italian, Dutch. */
#define LAUNCHER_TEXTS(X) \
    X(PLAY, "Play", "Spielen", "Jouer", "Jugar", "Gioca", "Spelen") \
    X(DISCS, "Discs", "Discs", "Disques", "Discos", "Dischi", "Discs") \
    X(SAVES, "Saved games", "Spielstände", "Sauvegardes", "Partidas", "Salvataggi", "Opgeslagen spellen") \
    X(SETTINGS, "Settings", "Einstellungen", "Réglages", "Ajustes", "Impostazioni", "Instellingen") \
    X(TEXTURES, "Textures", "Texturen", "Textures", "Texturas", "Texture", "Texturen") \
    X(TOOLS, "Tools", "Werkzeuge", "Outils", "Herramientas", "Strumenti", "Gereedschap") \
    X(QUIT, "Quit", "Beenden", "Quitter", "Salir", "Esci", "Afsluiten") \
    X(SELECT, "Select", "Wählen", "Choisir", "Elegir", "Scegli", "Kiezen") \
    X(BACK, "Back", "Zurück", "Retour", "Atrás", "Indietro", "Terug") \
    X(CHANGE, "Change", "Ändern", "Modifier", "Cambiar", "Cambia", "Wijzigen") \
    X(CLOSE, "Close", "Schließen", "Fermer", "Cerrar", "Chiudi", "Sluiten") \
    X(CANCEL, "Cancel", "Abbrechen", "Annuler", "Cancelar", "Annulla", "Annuleren") \
    X(UPDATE, "New version", "Neue Version", "Nouvelle version", "Nueva versión", "Nuova versione", "Nieuwe versie") \
    X(INSTALL, "Install", "Installieren", "Installer", "Instalar", "Installa", "Installeren") \
    X(LATER, "Later", "Später", "Plus tard", "Más tarde", "Più tardi", "Later") \
    X(OPEN_PAGE, "Open the page", "Seite öffnen", "Ouvrir la page", "Abrir la página", "Apri la pagina", "Pagina openen") \
    X(INSTALLING, "Installing", "Wird installiert", "Installation", "Instalando", "Installazione", "Wordt geïnstalleerd") \
    X(ABOUT_UPDATE, "It is downloaded from GitHub and put in the place of this one. Then the launcher starts again. Discs, saved " \
      "games and settings stay.", \
      "Sie wird von GitHub geladen und ersetzt diese hier. Danach startet der Launcher neu. Discs, Spielstände und " \
      "Einstellungen bleiben.", \
      "Elle est téléchargée depuis GitHub et remplace celle-ci. Le lanceur redémarre ensuite. Disques, sauvegardes et " \
      "réglages restent.", \
      "Se descarga de GitHub y sustituye a esta. Después el lanzador se reinicia. Los discos, las partidas y los " \
      "ajustes se conservan.", \
      "Viene scaricata da GitHub e prende il posto di questa. Poi il launcher si riavvia. Dischi, salvataggi e " \
      "impostazioni restano.", \
      "Ze wordt van GitHub gehaald en komt in de plaats van deze. Daarna start de launcher opnieuw. Discs, opgeslagen " \
      "spellen en instellingen blijven.") \
    X(UPDATE_BY_HAND, "This one cannot replace itself where it is. The page on GitHub has the new one to download.", \
      "An diesem Ort kann sich das Programm nicht selbst ersetzen. Auf der Seite bei GitHub gibt es die neue Version.", \
      "À cet endroit, le programme ne peut pas se remplacer lui-même. La nouvelle version est sur la page GitHub.", \
      "En este lugar el programa no puede sustituirse a sí mismo. La nueva versión está en la página de GitHub.", \
      "In questa posizione il programma non può sostituirsi da solo. La nuova versione è sulla pagina di GitHub.", \
      "Op deze plek kan het programma zichzelf niet vervangen. De nieuwe versie staat op de pagina bij GitHub.") \
    X(NOT_UPDATED, "The update failed. Your version is unchanged.", \
      "Das Update hat nicht geklappt. Deine Version ist unverändert.", \
      "La mise à jour a échoué. Votre version est inchangée.", \
      "La actualización ha fallado. Tu versión no ha cambiado.", \
      "L'aggiornamento non è riuscito. La tua versione è invariata.", \
      "De update is mislukt. Je versie is niet veranderd.") \
    X(CHOOSE_IMAGE, "Choose a disc image", "Disc-Image auswählen", "Choisir une image disque", \
      "Elegir una imagen de disco", "Scegli un'immagine disco", "Disc-image kiezen") \
    X(PROGRESS, "Show progress", "Fortschritt zeigen", "Voir la progression", "Ver el progreso", "Mostra i progressi", \
      "Voortgang tonen") \
    X(EUROPE, "Europe", "Europa", "Europe", "Europa", "Europa", "Europa") \
    X(USA, "USA", "USA", "USA", "EE. UU.", "USA", "VS") \
    X(ABOUT_EUROPE, "Six languages, 50 pictures a second", "Sechs Sprachen, 50 Bilder pro Sekunde", \
      "Six langues, 50 images par seconde", "Seis idiomas, 50 imágenes por segundo", \
      "Sei lingue, 50 immagini al secondo", "Zes talen, 50 beelden per seconde") \
    X(ABOUT_USA, "In English, 60 pictures a second", "Auf Englisch, 60 Bilder pro Sekunde", \
      "En anglais, 60 images par seconde", "En inglés, 60 imágenes por segundo", \
      "In inglese, 60 immagini al secondo", "In het Engels, 60 beelden per seconde") \
    X(READY, "Ready to play", "Bereit zum Spielen", "Prêt à jouer", "Listo para jugar", "Pronto per giocare", \
      "Klaar om te spelen") \
    X(HOW, "Choose the image of your own Xbox disc. The launcher recognises the version and translates the game on " \
      "this computer. The image is not needed any more afterwards.", \
      "Wähle das Image deiner eigenen Xbox-Disc. Der Launcher erkennt die Version und übersetzt das Spiel auf " \
      "diesem Computer. Das Image wird danach nicht mehr gebraucht.", \
      "Choisissez l'image de votre propre disque Xbox. Le lanceur reconnaît la version et traduit le jeu sur cet " \
      "ordinateur. Ensuite, l'image n'est plus nécessaire.", \
      "Elige la imagen de tu propio disco de Xbox. El lanzador reconoce la versión y traduce el juego en este " \
      "ordenador. Después la imagen ya no hace falta.", \
      "Scegli l'immagine del tuo disco Xbox. Il launcher riconosce la versione e traduce il gioco su questo " \
      "computer. Dopo, l'immagine non serve più.", \
      "Kies de image van je eigen Xbox-disc. De launcher herkent de versie en vertaalt het spel op deze computer. " \
      "Daarna is de image niet meer nodig.") \
    X(ADD_DISC, "Add a disc", "Disc hinzufügen", "Ajouter un disque", "Añadir un disco", "Aggiungi un disco", \
      "Disc toevoegen") \
    X(NEW_DISC, "New disc", "Neue Disc", "Nouveau disque", "Disco nuevo", "Nuovo disco", "Nieuwe disc") \
    X(AGAIN, "Translate again", "Neu übersetzen", "Traduire à nouveau", "Traducir de nuevo", "Traduci di nuovo", \
      "Opnieuw vertalen") \
    X(UNREADY, "The translation of this disc was not finished.", "Die Übersetzung dieser Disc wurde nicht fertig.", \
      "La traduction de ce disque n'est pas terminée.", "La traducción de este disco no se terminó.", \
      "La traduzione di questo disco non è stata completata.", "De vertaling van deze disc is niet voltooid.") \
    X(TOO_OLD, "After the update the disc has to be translated again.", \
      "Nach dem Update muss die Disc neu übersetzt werden.", \
      "Après la mise à jour, le disque doit être retraduit.", \
      "Tras actualizar hay que traducir el disco de nuevo.", \
      "Dopo l'aggiornamento il disco va tradotto di nuovo.", \
      "Na de update moet de disc opnieuw worden vertaald.") \
    X(READ, "Reading the disc", "Disc wird gelesen", "Lecture du disque", "Leyendo el disco", "Lettura del disco", \
      "Disc wordt gelezen") \
    X(UNPACK, "Unpacking the disc", "Disc wird entpackt", "Extraction du disque", "Extrayendo el disco", \
      "Estrazione del disco", "Disc wordt uitgepakt") \
    X(ANALYSE, "Taking the game apart", "Spiel wird zerlegt", "Analyse du jeu", "Analizando el juego", \
      "Analisi del gioco", "Spel wordt ontleed") \
    X(TRANSLATE, "Translating the game", "Spiel wird übersetzt", "Traduction du jeu", "Traduciendo el juego", \
      "Traduzione del gioco", "Spel wordt vertaald") \
    X(COMPILE, "Building it for this computer", "Wird für diesen Computer gebaut", "Compilation pour cet ordinateur", \
      "Compilando para este ordenador", "Compilazione per questo computer", "Wordt voor deze computer gebouwd") \
    X(MINUTES, "%d min left", "noch %d min", "encore %d min", "quedan %d min", "ancora %d min", "nog %d min") \
    X(SECONDS, "%d s left", "noch %d s", "encore %d s", "quedan %d s", "ancora %d s", "nog %d s") \
    X(IN_USE, "Another disc is being translated.", "Gerade wird eine andere Disc übersetzt.", \
      "Un autre disque est en cours de traduction.", "Se está traduciendo otro disco.", \
      "Un altro disco è in traduzione.", "Er wordt al een andere disc vertaald.") \
    X(FAULT, "That did not work", "Das hat nicht geklappt", "Cela n'a pas marché", "No ha funcionado", \
      "Non ha funzionato", "Dat is niet gelukt") \
    X(NO_FILE, "The file cannot be opened.", "Die Datei lässt sich nicht öffnen.", "Impossible d'ouvrir le fichier.", \
      "No se puede abrir el archivo.", "Impossibile aprire il file.", "Het bestand kan niet worden geopend.") \
    X(NOT_A_DISC, "This is no image of an Xbox disc.", "Das ist kein Image einer Xbox-Disc.", \
      "Ce n'est pas l'image d'un disque Xbox.", "No es la imagen de un disco de Xbox.", \
      "Non è l'immagine di un disco Xbox.", "Dit is geen image van een Xbox-disc.") \
    X(OTHER_GAME, "This disc is not Spyro: A Hero's Tail.", "Diese Disc ist nicht Spyro: A Hero's Tail.", \
      "Ce disque n'est pas Spyro: A Hero's Tail.", "Este disco no es Spyro: A Hero's Tail.", \
      "Questo disco non è Spyro: A Hero's Tail.", "Deze disc is niet Spyro: A Hero's Tail.") \
    X(NEW_VERSION, "This is Spyro: A Hero's Tail in a version that is still missing here. Report it with the line " \
      "below, then it can be added.", \
      "Das ist Spyro: A Hero's Tail in einer Version, die hier noch fehlt. Melde sie mit der Zeile unten, dann kann " \
      "sie dazukommen.", \
      "C'est Spyro: A Hero's Tail dans une version qui manque encore ici. Signalez-la avec la ligne ci-dessous pour " \
      "qu'elle soit ajoutée.", \
      "Es Spyro: A Hero's Tail en una versión que aún falta aquí. Avísanos con la línea de abajo para poder añadirla.", \
      "È Spyro: A Hero's Tail in una versione che qui manca ancora. Segnalala con la riga qui sotto, così potrà essere " \
      "aggiunta.", \
      "Dit is Spyro: A Hero's Tail in een versie die hier nog ontbreekt. Meld die met de regel hieronder, dan kan hij " \
      "erbij komen.") \
    X(REPORT, "Report it", "Melden", "Signaler", "Avisar", "Segnala", "Melden") \
    X(NO_SPACE, "There is not enough free space. A disc needs about 2 GB.", \
      "Es ist nicht genug Platz frei. Eine Disc braucht etwa 2 GB.", \
      "Espace libre insuffisant. Un disque prend environ 2 Go.", \
      "No hay espacio suficiente. Un disco necesita unos 2 GB.", \
      "Spazio libero insufficiente. Un disco richiede circa 2 GB.", \
      "Er is niet genoeg vrije ruimte. Een disc heeft ongeveer 2 GB nodig.") \
    X(NO_TRANSLATOR, "A part of the program is missing.", "Ein Teil des Programms fehlt.", \
      "Il manque une partie du programme.", "Falta una parte del programa.", "Manca una parte del programma.", \
      "Er ontbreekt een deel van het programma.") \
    X(PREPARE_FAILED, "The disc could not be translated.", "Die Disc konnte nicht übersetzt werden.", \
      "Le disque n'a pas pu être traduit.", "No se ha podido traducir el disco.", "Impossibile tradurre il disco.", \
      "De disc kon niet worden vertaald.") \
    X(GAME_FAILED, "The game ended with an error (%d).", "Das Spiel endete mit einem Fehler (%d).", \
      "Le jeu s'est terminé sur une erreur (%d).", "El juego terminó con un error (%d).", \
      "Il gioco è terminato con un errore (%d).", "Het spel eindigde met een fout (%d).") \
    X(OPEN_LOG, "Open the log", "Log öffnen", "Ouvrir le journal", "Abrir el registro", "Apri il registro", \
      "Logboek openen") \
    X(ABOUT_LOG, "What launcher, translator and game wrote since the start. It helps with every question.", \
      "Was Launcher, Übersetzer und Spiel seit dem Start geschrieben haben. Das hilft bei jeder Frage.", \
      "Ce que le lanceur, le traducteur et le jeu ont écrit depuis le démarrage. Utile pour toute question.", \
      "Lo que el lanzador, el traductor y el juego han escrito desde el inicio. Ayuda con cualquier duda.", \
      "Ciò che launcher, traduttore e gioco hanno scritto dall'avvio. Aiuta per ogni domanda.", \
      "Wat launcher, vertaler en spel sinds de start hebben geschreven. Dat helpt bij elke vraag.") \
    X(USER_FOLDER, "Open the user folder", "Benutzerordner öffnen", "Ouvrir le dossier utilisateur", \
      "Abrir la carpeta de usuario", "Apri la cartella utente", "Gebruikersmap openen") \
    X(ABOUT_FOLDER, "Settings, saved games, texture packs and the log.", \
      "Einstellungen, Spielstände, Texturpakete und das Log.", \
      "Réglages, sauvegardes, packs de textures et journal.", \
      "Ajustes, partidas, paquetes de texturas y el registro.", \
      "Impostazioni, salvataggi, pacchetti di texture e registro.", \
      "Instellingen, opgeslagen spellen, textuurpakketten en het logboek.") \
    X(PROJECT_PAGE, "Project page", "Projektseite", "Page du projet", "Página del proyecto", "Pagina del progetto", \
      "Projectpagina") \
    X(ABOUT_PROJECT, "News, help and the source code on GitHub.", "Neuigkeiten, Hilfe und der Quellcode auf GitHub.", \
      "Nouveautés, aide et code source sur GitHub.", "Novedades, ayuda y el código fuente en GitHub.", \
      "Novità, aiuto e codice sorgente su GitHub.", "Nieuws, hulp en de broncode op GitHub.") \
    X(REMOVE, "Remove", "Entfernen", "Retirer", "Quitar", "Rimuovi", "Verwijderen") \
    X(DELETE_KEY, "Del", "Entf", "Suppr", "Supr", "Canc", "Del") \
    X(CHEATS, "Cheats", \
      "Cheats", \
      "Triches", \
      "Trucos", \
      "Trucchi", \
      "Cheats") \
    X(COLLECT_GEMS, "Gems come to you", \
      "Edelsteine kommen zu dir", \
      "Les gemmes viennent à vous", \
      "Las gemas vienen a ti", \
      "Le gemme vengono da te", \
      "Edelstenen komen naar je toe") \
    X(ABOUT_COLLECT_GEMS, "All gems around you fly to you by themselves, about as far as you can see them.", \
      "Alle Edelsteine um dich herum fliegen von selbst zu dir, etwa so weit, wie du sie siehst.", \
      "Toutes les gemmes autour de vous volent vers vous, à peu près aussi loin que vous les voyez.", \
      "Todas las gemas a tu alrededor vuelan hacia ti, más o menos hasta donde las ves.", \
      "Tutte le gemme intorno a te volano da te, più o meno fin dove le vedi.", \
      "Alle edelstenen om je heen vliegen vanzelf naar je toe, ongeveer zo ver als je ze ziet.") \
    X(SYSTEM, "System", "System", "Système", "Sistema", "Sistema", "Systeem") \
    X(LANGUAGE, "Language", "Sprache", "Langue", "Idioma", "Lingua", "Taal") \
    X(UPDATES, "Updates", "Updates", "Mises à jour", "Actualizaciones", "Aggiornamenti", "Updates") \
    X(STABLE, "Stable", "Stabil", "Stable", "Estable", "Stabile", "Stabiel") \
    X(NIGHTLY, "Nightly", "Nightly", "Nightly", "Nightly", "Nightly", "Nightly") \
    X(ABOUT_UPDATES, "Asks GitHub for a newer version at every start. Nightly gets every change at once and may break things.", \
      "Fragt bei jedem Start bei GitHub nach einer neueren Version. Nightly bekommt jede Änderung sofort und kann Fehler haben.", \
      "Demande à GitHub une version plus récente à chaque démarrage. Nightly reçoit tout de suite chaque changement, erreurs comprises.", \
      "Pregunta a GitHub por una versión nueva en cada inicio. Nightly recibe cada cambio al momento y puede tener fallos.", \
      "Chiede a GitHub una versione più recente a ogni avvio. Nightly riceve subito ogni modifica e può avere errori.", \
      "Vraagt bij elke start aan GitHub om een nieuwere versie. Nightly krijgt elke wijziging meteen en kan fouten hebben.") \
    X(PORTABLE, "Portable", "Portabel", "Mode portable", "Modo portátil", "Modalità portatile", "Portable") \
    X(ABOUT_PORTABLE, "Keeps discs, saved games and settings in a folder beside the program, so that you can take everything along.", \
      "Discs, Spielstände und Einstellungen liegen in einem Ordner neben dem Programm, so kannst du alles mitnehmen.", \
      "Disques, sauvegardes et réglages sont dans un dossier à côté du programme, pour tout emporter ensemble.", \
      "Los discos, las partidas y los ajustes están en una carpeta junto al programa, para llevarlo todo junto.", \
      "Dischi, salvataggi e impostazioni stanno in una cartella accanto al programma, così si porta via tutto insieme.", \
      "Discs, opgeslagen spellen en instellingen staan in een map naast het programma, zodat je alles kunt meenemen.") \
    X(ABOUT_MOVE, "Discs, saved games, settings and texture packs move into a folder beside the program. Then the launcher starts again.", \
      "Discs, Spielstände, Einstellungen und Texturpakete ziehen in einen Ordner neben dem Programm um. Danach startet der Launcher neu.", \
      "Disques, sauvegardes, réglages et packs de textures vont dans un dossier à côté du programme. Le lanceur redémarre ensuite.", \
      "Los discos, las partidas, los ajustes y los paquetes de texturas pasan a una carpeta junto al programa. Después el lanzador se reinicia.", \
      "Dischi, salvataggi, impostazioni e pacchetti di texture vanno in una cartella accanto al programma. Poi il launcher si riavvia.", \
      "Discs, opgeslagen spellen, instellingen en textuurpakketten gaan naar een map naast het programma. Daarna start de launcher opnieuw.") \
    X(ABOUT_BACK, "Discs, saved games, settings and texture packs move back to the user folder of this computer. Then the launcher starts again.", \
      "Discs, Spielstände, Einstellungen und Texturpakete ziehen zurück in den Benutzerordner dieses Computers. Danach startet der Launcher neu.", \
      "Disques, sauvegardes, réglages et packs de textures retournent dans le dossier utilisateur de cet ordinateur. Le lanceur redémarre ensuite.", \
      "Los discos, las partidas, los ajustes y los paquetes de texturas vuelven a la carpeta de usuario de este ordenador. Después el lanzador se reinicia.", \
      "Dischi, salvataggi, impostazioni e pacchetti di texture tornano nella cartella utente di questo computer. Poi il launcher si riavvia.", \
      "Discs, opgeslagen spellen, instellingen en textuurpakketten gaan terug naar de gebruikersmap van deze computer. Daarna start de launcher opnieuw.") \
    X(MOVE, "Move", "Verschieben", "Déplacer", "Mover", "Sposta", "Verplaatsen") \
    X(CANNOT_WRITE, "Nothing can be written beside the program. Move the program to a folder of your own first.", \
      "Neben dem Programm lässt sich nichts speichern. Lege es zuerst in einen eigenen Ordner.", \
      "Impossible d'écrire à côté du programme. Placez-le d'abord dans un dossier à vous.", \
      "No se puede escribir junto al programa. Muévelo primero a una carpeta tuya.", \
      "Accanto al programma non si può scrivere. Spostalo prima in una cartella tua.", \
      "Naast het programma kan niets worden opgeslagen. Zet het eerst in een eigen map.") \
    X(IS_TAKEN, "There are files in this folder already. Nothing was moved.", \
      "In diesem Ordner liegen schon Dateien. Es wurde nichts verschoben.", \
      "Il y a déjà des fichiers dans ce dossier. Rien n'a été déplacé.", \
      "Ya hay archivos en esta carpeta. No se ha movido nada.", \
      "In questa cartella ci sono già dei file. Non è stato spostato nulla.", \
      "In deze map staan al bestanden. Er is niets verplaatst.") \
    X(NOT_MOVED, "That did not work. All your files are still where they were.", \
      "Das hat nicht geklappt. Alle deine Dateien sind noch da, wo sie waren.", \
      "Cela n'a pas marché. Tous vos fichiers sont toujours à leur place.", \
      "No ha funcionado. Todos tus archivos siguen donde estaban.", \
      "Non ha funzionato. Tutti i tuoi file sono ancora dov'erano.", \
      "Dat is niet gelukt. Al je bestanden staan nog waar ze stonden.") \
    X(NO_ROOM, "There is not enough free space. %d MB are needed.", "Es ist nicht genug Platz frei. Nötig sind %d MB.", \
      "Espace libre insuffisant. Il faut %d Mo.", "No hay espacio suficiente. Se necesitan %d MB.", \
      "Spazio libero insufficiente. Servono %d MB.", "Er is niet genoeg vrije ruimte. Er is %d MB nodig.") \
    X(DISCORD, "Discord Presence", \
      "Discord Presence", \
      "Discord Presence", \
      "Discord Presence", \
      "Discord Presence", \
      "Discord Presence") \
    X(ABOUT_DISCORD, "Your Discord profile shows where you are in the game and how much you have done.", \
      "Dein Discord-Profil zeigt, wo du im Spiel bist und wie viel du geschafft hast.", \
      "Votre profil Discord montre où vous êtes dans le jeu et ce que vous avez accompli.", \
      "Tu perfil de Discord muestra dónde estás en el juego y cuánto has completado.", \
      "Il tuo profilo Discord mostra dove sei nel gioco e quanto hai completato.", \
      "Je Discord-profiel laat zien waar je bent in het spel en hoeveel je hebt voltooid.") \
    X(LOG, "Log", "Log", "Journal", "Registro", "Registro", "Logboek") \
    X(LOG_ERRORS, "Errors only", "Nur Fehler", "Erreurs seules", "Solo errores", "Solo errori", "Alleen fouten") \
    X(LOG_WARNINGS, "And warnings", "Und Warnungen", "Et avertissements", "Y avisos", "E avvisi", "En waarschuwingen") \
    X(LOG_DETAILED, "Detailed", "Ausführlich", "Détaillé", "Detallado", "Dettagliato", "Uitgebreid") \
    X(LOG_ALL, "Everything", "Alles", "Tout", "Todo", "Tutto", "Alles") \
    X(NO_PAD, "Connect a controller to change its buttons.", "Schließe einen Controller an, um seine Knöpfe zu ändern.", \
      "Branchez une manette pour changer ses boutons.", "Conecta un mando para cambiar sus botones.", \
      "Collega un controller per cambiarne i pulsanti.", "Sluit een controller aan om de knoppen te wijzigen.") \
    X(ABOUT_KEY, "Choose a key, then press the new one. If that was taken, the two change places.", \
      "Wähle eine Taste und drücke dann die neue. War die schon vergeben, tauschen beide.", \
      "Choisissez une touche, puis appuyez sur la nouvelle. Si elle était prise, les deux s'échangent.", \
      "Elige una tecla y pulsa la nueva. Si ya estaba en uso, las dos se intercambian.", \
      "Scegli un tasto, poi premi quello nuovo. Se era già in uso, i due si scambiano.", \
      "Kies een toets en druk dan op de nieuwe. Was die al in gebruik, dan ruilen ze.") \
    X(ABOUT_PAD, "Choose a line, then press the new button. If that was taken, the two change places.", \
      "Wähle eine Zeile und drücke dann den neuen Knopf. War der schon vergeben, tauschen beide.", \
      "Choisissez une ligne, puis appuyez sur le nouveau bouton. S'il était pris, les deux s'échangent.", \
      "Elige una línea y pulsa el botón nuevo. Si ya estaba en uso, los dos se intercambian.", \
      "Scegli una riga, poi premi il pulsante nuovo. Se era già in uso, i due si scambiano.", \
      "Kies een regel en druk dan op de nieuwe knop. Was die al in gebruik, dan ruilen ze.") \
    X(ABOUT_DEFAULTS, "Everything on this page as it was at the beginning.", "Alles auf dieser Seite so wie am Anfang.", \
      "Tout sur cette page comme au début.", "Todo en esta página como al principio.", \
      "Tutto in questa pagina com'era all'inizio.", "Alles op deze pagina zoals in het begin.") \
    X(ABOUT_DEFAULTS_BELOW, "Everything here as it was at the beginning, also on the pages behind it.", \
      "Alles hier so wie am Anfang, auch auf den Seiten dahinter.", \
      "Tout ici comme au début, y compris sur les pages suivantes.", \
      "Todo aquí como al principio, también en las páginas de detrás.", \
      "Tutto qui com'era all'inizio, anche nelle pagine successive.", \
      "Alles hier zoals in het begin, ook op de pagina's erachter.") \
    X(ABOUT_DEFAULTS_SYSTEM, "Language, updates and log as they were at the beginning. Everything stays in its folder.", \
      "Sprache, Updates und Log so wie am Anfang. Alles bleibt in seinem Ordner.", \
      "Langue, mises à jour et journal comme au début. Tout reste dans son dossier.", \
      "Idioma, actualizaciones y registro como al principio. Todo sigue en su carpeta.", \
      "Lingua, aggiornamenti e registro com'erano all'inizio. Tutto resta nella sua cartella.", \
      "Taal, updates en logboek zoals in het begin. Alles blijft in zijn map.") \
    X(ABOUT_MODE, "In a window, as a window that fills the screen, or with the screen for itself.", \
      "Im Fenster, als Fenster über den ganzen Bildschirm oder mit dem Bildschirm für sich allein.", \
      "Dans une fenêtre, dans une fenêtre qui remplit l'écran, ou avec l'écran pour lui seul.", \
      "En una ventana, en una ventana que llena la pantalla o con la pantalla para él solo.", \
      "In una finestra, in una finestra che riempie lo schermo o con lo schermo tutto per sé.", \
      "In een venster, in een venster dat het scherm vult, of met het scherm voor zichzelf.") \
    X(ABOUT_WINDOW_SIZE, "How large the window of the game is when it opens.", \
      "Wie groß das Fenster des Spiels beim Öffnen ist.", "La taille de la fenêtre du jeu à l'ouverture.", \
      "El tamaño de la ventana del juego al abrirse.", "La grandezza della finestra del gioco all'apertura.", \
      "Hoe groot het venster van het spel is als het opent.") \
    X(ABOUT_WIDESCREEN, "Fills a wide window and shows more of the world to the left and right. Films stay 4:3.", \
      "Füllt ein breites Fenster und zeigt links und rechts mehr von der Welt. Filme bleiben 4:3.", \
      "Remplit une fenêtre large et montre plus du monde à gauche et à droite. Les films restent en 4:3.", \
      "Llena una ventana ancha y muestra más del mundo a izquierda y derecha. Los vídeos siguen en 4:3.", \
      "Riempie una finestra larga e mostra più mondo a sinistra e a destra. I filmati restano in 4:3.", \
      "Vult een breed venster en toont links en rechts meer van de wereld. Filmpjes blijven 4:3.") \
    X(GRAPHICS_TEST, "Graphics test", "Grafiktest", "Test graphique", "Prueba gráfica", "Test grafico", "Grafische test") \
    X(ABOUT_MEASURE, "Finds the sharpest picture that runs smoothly on this computer. It takes less than a minute, with the game itself.", \
      "Findet das schärfste Bild, das auf diesem Computer flüssig läuft. Dauert unter einer Minute, mit dem Spiel selbst.", \
      "Trouve l'image la plus nette qui reste fluide sur cet ordinateur. Moins d'une minute, avec le jeu lui-même.", \
      "Busca la imagen más nítida que va fluida en este ordenador. Tarda menos de un minuto, con el propio juego.", \
      "Trova l'immagine più nitida che resta fluida su questo computer. Meno di un minuto, con il gioco stesso.", \
      "Zoekt het scherpste beeld dat op deze computer vloeiend loopt. Duurt nog geen minuut, met het spel zelf.") \
    X(MEASURING, "Testing the graphics", "Grafik wird getestet", "Test des graphismes", "Probando los gráficos", \
      "Prova della grafica", "Beeld wordt getest") \
    X(NOT_MEASURED, "This computer could not be tested. The log says why.", \
      "Dieser Computer ließ sich nicht testen. Im Log steht, warum.", \
      "Cet ordinateur n'a pas pu être testé. Le journal dit pourquoi.", \
      "No se pudo probar este ordenador. El registro dice por qué.", \
      "Non è stato possibile provare questo computer. Il registro dice perché.", \
      "Deze computer kon niet worden getest. In het logboek staat waarom.") \
    X(STYLE_TITLE, "How should the game look?", \
      "Wie soll das Spiel aussehen?", \
      "Quelle allure pour le jeu ?", \
      "¿Qué aspecto tendrá el juego?", \
      "Che aspetto avrà il gioco?", \
      "Hoe moet het spel eruitzien?") \
    X(LEVEL_COMES, "The level is being loaded", \
      "Das Level wird geladen", \
      "Le niveau se charge", \
      "Se está cargando el nivel", \
      "Il livello si sta caricando", \
      "Het level wordt geladen") \
    X(TOO_CLOSE, "too close", \
      "zu knapp", \
      "trop juste", \
      "muy justo", \
      "al limite", \
      "te krap") \
    X(RUNS, "Spyro tries out what this computer can do. Then you choose how the game looks.", \
      "Spyro probiert aus, was dieser Computer schafft. Danach wählst du, wie das Spiel aussieht.", \
      "Spyro essaie ce que peut cet ordinateur. Vous choisissez ensuite l'allure du jeu.", \
      "Spyro prueba lo que puede este ordenador. Después eliges el aspecto del juego.", \
      "Spyro prova che cosa regge questo computer. Poi scegli l'aspetto del gioco.", \
      "Spyro probeert uit wat deze computer kan. Daarna kies je hoe het spel eruitziet.") \
    X(FITS_BOTH, "Both run smoothly on this computer. F10 switches while you play.", \
      "Beides läuft auf diesem Computer flüssig. F10 wechselt beim Spielen.", \
      "Les deux sont fluides sur cet ordinateur. F10 change en jeu.", \
      "Ambos van fluidos en este ordenador. F10 cambia al jugar.", \
      "Entrambi sono fluidi su questo computer. F10 cambia in gioco.", \
      "Allebei draaien vloeiend op deze computer. F10 wisselt tijdens het spelen.") \
    X(FITS_LITTLE, "Awakened runs smoothly here with a little less light and grass.", \
      "Awakened läuft hier flüssig, mit etwas weniger Licht und Gras.", \
      "Awakened est fluide ici, avec un peu moins de lumière et d'herbe.", \
      "Awakened va fluido aquí, con algo menos de luz y hierba.", \
      "Awakened è fluido qui, con un po' meno luce ed erba.", \
      "Awakened draait hier vloeiend, met iets minder licht en gras.") \
    X(FITS_NOT, "Awakened is too much for this computer. We recommend the original.", \
      "Awakened ist für diesen Computer zu viel. Wir empfehlen das Original.", \
      "Awakened est trop lourd pour cet ordinateur. Nous conseillons l'original.", \
      "Awakened es demasiado para este ordenador. Recomendamos el original.", \
      "Awakened è troppo per questo computer. Consigliamo l'originale.", \
      "Awakened is te veel voor deze computer. We raden het origineel aan.") \
    X(TAKE_PLAIN, "Take the original", \
      "Original nehmen", \
      "Prendre l'original", \
      "Elegir el original", \
      "Scegli l'originale", \
      "Neem het origineel") \
    X(TAKE_OURS, "Take Awakened", \
      "Awakened nehmen", \
      "Prendre Awakened", \
      "Elegir Awakened", \
      "Scegli Awakened", \
      "Neem Awakened") \
    X(TAKE_ANYWAY, "Awakened anyway", \
      "Trotzdem Awakened", \
      "Awakened quand même", \
      "Aun así, Awakened", \
      "Awakened comunque", \
      "Toch Awakened") \
    X(ABOUT_PROFILE, "How sharp the picture is, in one step. Automatic is the sharpest that runs smoothly on this computer.", \
      "Wie scharf das Bild ist, in einem Schritt. Automatisch ist das schärfste, das auf diesem Computer flüssig läuft.", \
      "La netteté de l'image, en une fois. Automatique est la plus nette qui reste fluide sur cet ordinateur.", \
      "La nitidez de la imagen, de una vez. Automático es la más nítida que va fluida en este ordenador.", \
      "Quanto è nitida l'immagine, in un solo passo. Automatico è la più nitida che resta fluida su questo computer.", \
      "Hoe scherp het beeld is, in één stap. Automatisch is het scherpste dat op deze computer vloeiend loopt.") \
    X(ABOUT_RATE_DISPLAY, "At the upper left of the game: the frame rate, or how long the last frames took too. F3 switches while you play.", \
      "Oben links im Spiel: die Bildrate, oder auch wie lange die letzten Bilder gebraucht haben. F3 wechselt beim Spielen.", \
      "En haut à gauche du jeu : les images par seconde, ou aussi la durée des dernières. F3 change en jeu.", \
      "Arriba a la izquierda del juego: los fotogramas por segundo, o también lo que tardaron los últimos. F3 cambia al jugar.", \
      "In alto a sinistra nel gioco: le immagini al secondo, o anche quanto sono durate le ultime. F3 cambia in gioco.", \
      "Linksboven in het spel: de beeldsnelheid, of ook hoe lang de laatste beelden duurden. F3 wisselt tijdens het spelen.") \
    X(ABOUT_AWAKENED, "The look of the game: Original as on the disc, Awakened with everything there is, or your own mix. F10 switches while you play.", \
      "Wie das Spiel aussieht: Original wie auf der Disc, Awakened mit allem, was es gibt, oder deine eigene Mischung. F10 wechselt beim Spielen.", \
      "L'allure du jeu : D'origine comme sur le disque, Awakened avec tout ce qu'il y a, ou votre propre mélange. F10 change en jeu.", \
      "El aspecto del juego: Original como en el disco, Awakened con todo lo que hay, o tu propia mezcla. F10 cambia al jugar.", \
      "L'aspetto del gioco: Originale come sul disco, Awakened con tutto ciò che c'è, o la tua combinazione. F10 cambia in gioco.", \
      "Hoe het spel eruitziet: Origineel zoals op de disc, Awakened met alles wat er is, of je eigen mix. F10 wisselt tijdens het spelen.") \
    X(ABOUT_STYLE_SUN, "Sunlight on land and houses, and the shadows of everything that stands on it.", \
      "Sonnenlicht auf Land und Häusern, und die Schatten von allem, was darauf steht.", \
      "La lumière du soleil sur le décor et les maisons, et les ombres de tout ce qui s'y trouve.", \
      "Luz del sol sobre el terreno y las casas, y las sombras de todo lo que hay en ellos.", \
      "La luce del sole su terreno e case, e le ombre di tutto ciò che vi si trova.", \
      "Zonlicht op land en huizen, en de schaduwen van alles wat erop staat.") \
    X(ABOUT_STYLE_LIGHT, "Fire, magic, lava and sparks light up what is around them, and corners get depth.", \
      "Feuer, Magie, Lava und Funken beleuchten ihre Umgebung, und Ecken bekommen Tiefe.", \
      "Le feu, la magie, la lave et les étincelles éclairent ce qui les entoure, et les coins gagnent en profondeur.", \
      "El fuego, la magia, la lava y las chispas iluminan lo que los rodea, y los rincones ganan profundidad.", \
      "Fuoco, magia, lava e scintille illuminano ciò che li circonda, e gli angoli acquistano profondità.", \
      "Vuur, magie, lava en vonken verlichten hun omgeving, en hoeken krijgen diepte.") \
    X(ABOUT_STYLE_GRASS, "Grass on the meadows, which moves in the wind and gives way to whoever walks through it.", \
      "Gras auf den Wiesen, das sich im Wind bewegt und nachgibt, wenn jemand hindurchläuft.", \
      "De l'herbe sur les prés, qui bouge au vent et s'écarte sous les pas.", \
      "Hierba en los prados, que se mueve con el viento y se aparta al pasar.", \
      "Erba sui prati, che si muove al vento e si piega al passaggio.", \
      "Gras op de weiden, dat beweegt in de wind en meegeeft als er iemand doorheen loopt.") \
    X(ABOUT_STYLE_WATER, "Clear water with waves, foam at the shore and mirror images.", \
      "Klares Wasser mit Wellen, Schaum am Ufer und Spiegelbildern.", \
      "Une eau claire avec des vagues, de l'écume au bord et des reflets.", \
      "Agua clara con olas, espuma en la orilla y reflejos.", \
      "Acqua limpida con onde, schiuma a riva e riflessi.", \
      "Helder water met golven, schuim langs de kant en spiegelbeelden.") \
    X(ABOUT_STEADY, "When the game stutters for several seconds, the picture gets a little less sharp. Only with the profile Automatic.", \
      "Wenn das Spiel mehrere Sekunden ruckelt, wird das Bild etwas weniger scharf. Nur mit dem Profil Automatisch.", \
      "Si le jeu saccade pendant plusieurs secondes, l'image devient un peu moins nette. Seulement avec le profil Automatique.", \
      "Si el juego va a tirones varios segundos, la imagen pierde algo de nitidez. Solo con el perfil Automático.", \
      "Se il gioco va a scatti per alcuni secondi, l'immagine diventa un po' meno nitida. Solo con il profilo Automatico.", \
      "Als het spel een paar seconden hapert, wordt het beeld iets minder scherp. Alleen met het profiel Automatisch.") \
    X(ABOUT_VSYNC, "On: a calm picture. Off: the game answers a little faster, but the picture may tear.", \
      "Ein: ein ruhiges Bild. Aus: Das Spiel reagiert etwas schneller, aber das Bild kann zerreißen.", \
      "On : une image stable. Off : le jeu réagit un peu plus vite, mais l'image peut se déchirer.", \
      "Sí: una imagen estable. No: el juego responde algo más rápido, pero la imagen puede cortarse.", \
      "On: un'immagine stabile. Off: il gioco risponde un po' prima, ma l'immagine può spezzarsi.", \
      "Aan: een rustig beeld. Uit: het spel reageert iets sneller, maar het beeld kan scheuren.") \
    X(ABOUT_RESOLUTION, "How large the game draws its picture, not the resolution of your monitor. More is sharper, but needs a faster graphics card.", \
      "Wie groß das Spiel sein Bild zeichnet, nicht die Auflösung deines Monitors. Mehr ist schärfer, braucht aber eine schnellere Grafikkarte.", \
      "La taille à laquelle le jeu dessine son image, pas la résolution de l'écran. Plus, c'est plus net, mais il faut une carte graphique plus rapide.", \
      "El tamaño con el que el juego dibuja su imagen, no la resolución del monitor. Más es más nítido, pero necesita una tarjeta gráfica más rápida.", \
      "Quanto è grande l'immagine che il gioco disegna, non la risoluzione del monitor. Di più è più nitido, ma richiede una scheda grafica più veloce.", \
      "Hoe groot het spel zijn beeld tekent, niet de resolutie van de monitor. Meer is scherper, maar vraagt een snellere grafische kaart.") \
    X(ABOUT_EDGES, "Takes the stair steps out of slanted edges.", "Nimmt schrägen Kanten die Treppenstufen.", \
      "Supprime l'effet d'escalier des bords obliques.", "Quita los escalones de los bordes inclinados.", \
      "Toglie le scalette dai bordi obliqui.", "Haalt de traptreden uit schuine randen.") \
    X(ABOUT_SHARP, "Keeps the ground and walls sharp in the distance.", \
      "Hält Boden und Wände auch in der Ferne scharf.", \
      "Garde le sol et les murs nets au loin.", \
      "Mantiene nítidos el suelo y las paredes a lo lejos.", \
      "Mantiene nitidi il terreno e i muri in lontananza.", \
      "Houdt de grond en muren ook in de verte scherp.") \
    X(ABOUT_PACK, "Other textures in place of the game's own. They are chosen on the page Textures.", \
      "Andere Texturen statt der eigenen des Spiels. Gewählt werden sie auf der Seite Texturen.", \
      "D'autres textures à la place de celles du jeu. Elles se choisissent sur la page Textures.", \
      "Otras texturas en lugar de las del juego. Se eligen en la página Texturas.", \
      "Altre texture al posto di quelle del gioco. Si scelgono nella pagina Texture.", \
      "Andere texturen in plaats van die van het spel. Je kiest ze op de pagina Texturen.") \
    X(ABOUT_RENDERER, "Automatic suits nearly every computer. Try another one when the picture is wrong. It counts from the next start on.", \
      "Automatisch passt fast immer. Probiere einen anderen, wenn das Bild nicht stimmt. Gilt ab dem nächsten Start.", \
      "Automatique convient presque toujours. Essayez-en un autre si l'image est fausse. Compte dès le prochain démarrage.", \
      "Automático vale casi siempre. Prueba otro si la imagen sale mal. Cuenta desde el próximo inicio.", \
      "Automatico va bene quasi sempre. Provane un altro se l'immagine è sbagliata. Vale dal prossimo avvio.", \
      "Automatisch past bijna altijd. Probeer een andere als het beeld niet klopt. Geldt vanaf de volgende start.") \
    X(ABOUT_MUSIC, "How loud the music of the game is.", \
      "Wie laut die Musik im Spiel ist.", \
      "Le volume de la musique du jeu.", \
      "El volumen de la música del juego.", \
      "Il volume della musica del gioco.", \
      "Hoe luid de muziek van het spel is.") \
    X(ABOUT_EFFECTS, "How loud the sounds of the game are.", \
      "Wie laut die Geräusche im Spiel sind.", \
      "Le volume des bruits du jeu.", \
      "El volumen de los sonidos del juego.", \
      "Il volume dei suoni del gioco.", \
      "Hoe luid de geluiden van het spel zijn.") \
    X(ABOUT_SPEAKERS, "Automatic follows your sound device. Pro Logic is for older receivers.", \
      "Automatisch richtet sich nach deinem Audiogerät. Pro Logic ist für ältere Receiver.", \
      "Automatique suit votre appareil audio. Pro Logic est fait pour les anciens amplis.", \
      "Automático sigue a tu dispositivo de audio. Pro Logic es para receptores antiguos.", \
      "Automatico segue il tuo dispositivo audio. Pro Logic è per i ricevitori meno recenti.", \
      "Automatisch volgt je geluidsapparaat. Pro Logic is voor oudere receivers.") \
    X(SOUNDS, "Sounds of the launcher", "Töne im Launcher", "Sons du lanceur", "Sonidos del lanzador", \
      "Suoni del launcher", "Geluiden van de launcher") \
    X(ABOUT_SOUNDS, "How loud a click is in the launcher.", \
      "Wie laut ein Klick im Launcher ist.", \
      "Le volume des clics dans le lanceur.", \
      "El volumen de los clics en el lanzador.", \
      "Il volume dei clic nel launcher.", \
      "Hoe luid een klik in de launcher is.") \
    X(ABOUT_MOUSE_CAMERA, "The mouse turns the camera.", "Die Maus dreht die Kamera.", "La souris tourne la caméra.", \
      "El ratón gira la cámara.", "Il mouse gira la telecamera.", "De muis draait de camera.") \
    X(ABOUT_MOUSE_SPEED, "How far the camera turns when the mouse moves.", \
      "Wie weit sich die Kamera dreht, wenn sich die Maus bewegt.", "De combien la caméra tourne quand la souris bouge.", \
      "Cuánto gira la cámara al mover el ratón.", "Quanto gira la telecamera quando il mouse si muove.", \
      "Hoe ver de camera draait als de muis beweegt.") \
    X(ABOUT_MOUSE_Y, "Normal: the mouse forwards looks up. Inverted: it looks down.", \
      "Normal: Maus nach vorn schaut nach oben. Invertiert: nach unten.", \
      "Normal : la souris vers l'avant regarde en haut. Inversé : en bas.", \
      "Normal: el ratón hacia delante mira arriba. Invertido: abajo.", \
      "Normale: il mouse in avanti guarda in alto. Invertito: in basso.", \
      "Normaal: de muis naar voren kijkt omhoog. Omgekeerd: omlaag.") \
    X(ABOUT_CAMERA, "Passive: the camera only goes behind you once you stand still. Active: it also follows while you walk.", \
      "Passiv: Die Kamera geht erst hinter dich, wenn du stehst. Aktiv: Sie folgt dir auch beim Laufen.", \
      "Passive : la caméra ne passe derrière vous qu'à l'arrêt. Active : elle vous suit aussi en marchant.", \
      "Pasiva: la cámara solo se pone detrás cuando te paras. Activa: también te sigue al andar.", \
      "Passiva: la telecamera va dietro di te solo da fermo. Attiva: ti segue anche mentre cammini.", \
      "Passief: de camera gaat pas achter je staan als je stilstaat. Actief: hij volgt je ook tijdens het lopen.") \
    X(ABOUT_STICK_X, "Normal, as in the original: the stick to the right looks to the left. Inverted: to the right.", \
      "Normal, wie im Original: Stick nach rechts schaut nach links. Invertiert: nach rechts.", \
      "Normal, comme dans l'original : le stick à droite regarde à gauche. Inversé : à droite.", \
      "Normal, como en el original: el stick a la derecha mira a la izquierda. Invertido: a la derecha.", \
      "Normale, come nell'originale: la levetta a destra guarda a sinistra. Invertito: a destra.", \
      "Normaal, zoals in het origineel: de stick naar rechts kijkt naar links. Omgekeerd: naar rechts.") \
    X(ABOUT_FIRST_PERSON_Y, "Through a figure's eyes, such as to aim. Normal: the stick up looks up. Inverted: it looks down.", \
      "Durch die Augen einer Figur, etwa zum Zielen. Normal: Stick hoch schaut nach oben. Invertiert: nach unten.", \
      "Par les yeux d'un personnage, par exemple pour viser. Normal : le stick en haut regarde en haut. Inversé : en bas.", \
      "Por los ojos de un personaje, por ejemplo al apuntar. Normal: el stick arriba mira arriba. Invertido: abajo.", \
      "Con gli occhi di un personaggio, per esempio per mirare. Normale: la levetta su guarda in alto. Invertito: in basso.", \
      "Door de ogen van een figuur, zoals om te richten. Normaal: de stick omhoog kijkt omhoog. Omgekeerd: omlaag.") \
    X(ABOUT_BYRD_Y, "When you fly as Sgt. Byrd. Normal: the stick up makes him dive, like a plane. Inverted: climb.", \
      "Wenn du als Sgt. Byrd fliegst. Normal: Stick hoch lässt ihn sinken, wie ein Flugzeug. Invertiert: steigen.", \
      "Quand vous volez avec le Sgt. Byrd. Normal : le stick en haut le fait descendre, comme un avion. Inversé : monter.", \
      "Al volar con el Sgto. Byrd. Normal: el stick arriba lo hace bajar, como un avión. Invertido: subir.", \
      "Quando voli con il Serg. Byrd. Normale: la levetta su lo fa scendere, come un aereo. Invertito: salire.", \
      "Als je als Sgt. Vooghel vliegt. Normaal: de stick omhoog laat hem dalen, als een vliegtuig. Omgekeerd: stijgen.") \
    X(ABOUT_SPARX_Y, "When you fly as Sparx. Normal: the stick up makes him climb. Inverted: dive.", \
      "Wenn du als Sparx fliegst. Normal: Stick hoch lässt ihn steigen. Invertiert: sinken.", \
      "Quand vous volez avec Sparx. Normal : le stick en haut le fait monter. Inversé : descendre.", \
      "Al volar con Sparx. Normal: el stick arriba lo hace subir. Invertido: bajar.", \
      "Quando voli con Sparx. Normale: la levetta su lo fa salire. Invertito: scendere.", \
      "Als je als Sparx vliegt. Normaal: de stick omhoog laat hem stijgen. Omgekeerd: dalen.") \
    X(ABOUT_VIBRATION, "The controller shakes along in the game.", \
      "Der Controller rüttelt im Spiel mit.", \
      "La manette vibre pendant le jeu.", \
      "El mando vibra durante el juego.", \
      "Il controller vibra durante il gioco.", \
      "De controller trilt mee tijdens het spel.") \
    X(ABOUT_RETURN, "How long after the last move of the mouse the game turns the camera by itself again.", \
      "Wie lange nach der letzten Mausbewegung das Spiel die Kamera wieder selbst dreht.", \
      "Combien de temps après le dernier mouvement de la souris le jeu reprend la caméra.", \
      "Cuánto tarda el juego en volver a mover la cámara tras el último movimiento del ratón.", \
      "Dopo quanto dall'ultimo movimento del mouse il gioco riprende la telecamera.", \
      "Hoelang na de laatste muisbeweging het spel de camera weer zelf draait.") \
    X(ABOUT_POINTER, "In menus a dragon's paw in place of the system's mouse pointer.", \
      "In Menüs eine Drachenpfote statt des Mauszeigers vom System.", \
      "Dans les menus, une patte de dragon à la place du pointeur du système.", \
      "En los menús, una pata de dragón en lugar del puntero del sistema.", \
      "Nei menu, una zampa di drago al posto del puntatore di sistema.", \
      "In menu's een drakenpoot in plaats van de muisaanwijzer van het systeem.") \
    X(ABOUT_SHOULDERS, "Where aiming and the strong attack are. On the Xbox they were on the triggers.", \
      "Wo Zielen und der starke Angriff liegen. Auf der Xbox waren sie auf den Triggern.", \
      "Où sont la visée et l'attaque forte. Sur Xbox, elles étaient sur les gâchettes.", \
      "Dónde están apuntar y el ataque fuerte. En la Xbox estaban en los gatillos.", \
      "Dove sono la mira e l'attacco forte. Sulla Xbox erano sui grilletti.", \
      "Waar richten en de sterke aanval zitten. Op de Xbox zaten ze op de triggers.") \
    X(ABOUT_TOUCHPAD, "It turns the camera like a mouse, or is a D-pad where you press it. The left one also aims, as the left stick does.", \
      "Es dreht die Kamera wie eine Maus oder ist ein Steuerkreuz, wo du es drückst. Mit dem linken zielst du auch, wie mit dem linken Stick.", \
      "Il tourne la caméra comme une souris, ou sert de croix là où vous appuyez. Le gauche vise aussi, comme le stick gauche.", \
      "Gira la cámara como un ratón, o es una cruceta donde lo pulsas. El izquierdo también apunta, como el stick izquierdo.", \
      "Gira la telecamera come un mouse, o fa da croce direzionale dove lo premi. Il sinistro mira anche, come la levetta sinistra.", \
      "Hij draait de camera als een muis, of is een D-pad waar je hem indrukt. De linker richt ook, zoals de linkerstick.") \
    X(ABOUT_TOUCHPAD_SPEED, "How far the camera turns when your thumb moves on the touchpad.", \
      "Wie weit sich die Kamera dreht, wenn dein Daumen über das Touchpad streicht.", \
      "De combien la caméra tourne quand votre pouce glisse sur le pavé tactile.", \
      "Cuánto gira la cámara al mover el pulgar por el panel táctil.", \
      "Quanto gira la telecamera quando il pollice scorre sul touchpad.", \
      "Hoe ver de camera draait als je duim over de touchpad beweegt.") \
    X(ABOUT_TOUCHPAD_AIM, "How far you aim when your thumb moves on the left touchpad.", \
      "Wie weit sich das Ziel bewegt, wenn dein Daumen über das linke Touchpad streicht.", \
      "De combien la visée bouge quand votre pouce glisse sur le pavé tactile gauche.", \
      "Cuánto se mueve la mira al pasar el pulgar por el panel táctil izquierdo.", \
      "Di quanto si sposta la mira quando il pollice scorre sul touchpad sinistro.", \
      "Hoe ver je richt als je duim over de linker touchpad beweegt.") \
    X(ABOUT_TOUCHPAD_X, "Normal: the camera turns as with the right stick, also when that is inverted. Inverted: the other way. Aiming follows the thumb.", \
      "Normal: Die Kamera dreht wie mit dem rechten Stick, auch wenn der invertiert ist. Invertiert: andersherum. Zielen folgt dem Daumen.", \
      "Normal : la caméra tourne comme avec le stick droit, même inversé. Inversé : dans l'autre sens. La visée suit le pouce.", \
      "Normal: la cámara gira como con el stick derecho, también si está invertido. Invertido: al revés. Apuntar sigue al pulgar.", \
      "Normale: la telecamera gira come con la levetta destra, anche se invertita. Invertito: al contrario. La mira segue il pollice.", \
      "Normaal: de camera draait als met de rechterstick, ook als die omgekeerd is. Omgekeerd: andersom. Richten volgt de duim.") \
    X(ABOUT_TOUCHPAD_Y, "Normal: the thumb upwards looks up. Inverted: it looks down.", \
      "Normal: Daumen nach oben schaut nach oben. Invertiert: nach unten.", \
      "Normal : le pouce vers le haut regarde en haut. Inversé : en bas.", \
      "Normal: el pulgar hacia arriba mira arriba. Invertido: abajo.", \
      "Normale: il pollice verso l'alto guarda in alto. Invertito: in basso.", \
      "Normaal: de duim omhoog kijkt omhoog. Omgekeerd: omlaag.") \
    X(ABOUT_PICTURES, "Which buttons the game's texts show. Automatic follows what you play with.", \
      "Welche Knöpfe in den Texten des Spiels stehen. Automatisch richtet sich danach, womit du spielst.", \
      "Les boutons montrés dans les textes du jeu. Automatique suit ce que vous utilisez.", \
      "Qué botones muestran los textos del juego. Automático sigue a lo que uses.", \
      "Quali pulsanti mostrano i testi del gioco. Automatico segue ciò con cui giochi.", \
      "Welke knoppen de teksten van het spel tonen. Automatisch volgt waarmee je speelt.") \
    X(ABOUT_STYLE, "How buttons and keys are drawn: as plain signs, or as on the disc.", \
      "Wie Knöpfe und Tasten gezeichnet sind: als klare Zeichen oder wie auf der Disc.", \
      "Le dessin des boutons et des touches : des signes simples, ou comme sur le disque.", \
      "Cómo se dibujan botones y teclas: como signos claros o como en el disco.", \
      "Come sono disegnati pulsanti e tasti: segni semplici o come sul disco.", \
      "Hoe knoppen en toetsen getekend zijn: als heldere tekens of zoals op de disc.") \
    X(ABOUT_CHARGE, "The mouse turns the camera while charging too, which the original does not allow.", \
      "Die Maus dreht die Kamera auch beim Rammen, was das Original nicht erlaubt.", \
      "La souris tourne la caméra aussi pendant la charge, ce que l'original ne permet pas.", \
      "El ratón gira la cámara también al embestir, algo que el original no permite.", \
      "Il mouse gira la telecamera anche durante la carica, cosa che l'originale non permette.", \
      "De muis draait de camera ook tijdens het rammen, wat het origineel niet toestaat.") \
    X(ABOUT_SCENES, "Holding B, Space or E skips films and whole cutscenes. In dialogue A, Space, E or a click shows the whole line first, then moves on.", \
      "B, Leertaste oder E halten überspringt Filme und ganze Szenen. In Dialogen zeigen A, Leertaste, E oder ein Klick erst den ganzen Text und gehen dann weiter.", \
      "Maintenir B, Espace ou E passe les films et les scènes entières. Dans les dialogues, A, Espace, E ou un clic affiche d'abord tout le texte, puis continue.", \
      "Mantener B, Espacio o E omite vídeos y escenas enteras. En los diálogos, A, Espacio, E o un clic muestra primero todo el texto y luego continúa.", \
      "Tenere premuto B, Spazio o E salta filmati e scene intere. Nei dialoghi A, Spazio, E o un clic mostra prima tutto il testo, poi va avanti.", \
      "B, spatie of E vasthouden slaat films en hele scènes over. In gesprekken toont A, spatie, E of een klik eerst de hele tekst en gaat dan verder.") \
    X(ABOUT_BREATH, "Spyro breathes on for as long as the button is held. In the original he stops to inhale.", \
      "Spyro speit weiter, solange die Taste gehalten wird. Im Original holt er zwischendurch Luft.", \
      "Spyro souffle tant que le bouton est maintenu. Dans l'original, il s'arrête pour inspirer.", \
      "Spyro sigue lanzando su aliento mientras se mantiene el botón. En el original para a tomar aire.", \
      "Spyro continua a soffiare finché si tiene premuto il pulsante. Nell'originale si ferma a inspirare.", \
      "Spyro blijft spuwen zolang de knop wordt vastgehouden. In het origineel stopt hij om adem te halen.") \
    X(ABOUT_WIDE_MENUS, "With widescreen: the atlas and the shop get wider, and the display goes closer to the edges. Still being tried out.", \
      "Mit Breitbild: Atlas und Shop werden breiter, und die Anzeigen rücken näher an den Rand. Noch in der Erprobung.", \
      "En écran large : l'atlas et la boutique s'élargissent, l'affichage se rapproche des bords. Encore à l'essai.", \
      "Con pantalla ancha: el atlas y la tienda se ensanchan y los indicadores se acercan a los bordes. Aún en pruebas.", \
      "Con schermo largo: atlante e negozio si allargano e gli indicatori si avvicinano ai bordi. Ancora in prova.", \
      "Met breedbeeld: de atlas en de winkel worden breder en de weergave schuift naar de randen. Nog een proef.") \
    X(ABOUT_INTRO, "Straight to the title, without logos and legal text.", "Direkt zum Titel, ohne Logos und Rechtstext.", \
      "Directement au titre, sans logos ni mentions légales.", "Directo al título, sin logotipos ni texto legal.", \
      "Subito al titolo, senza loghi e testi legali.", "Meteen naar de titel, zonder logo's en juridische tekst.") \
    X(ABOUT_RATE, "The original draws 50 or 60 pictures a second. More makes motion smoother, not the game faster.", \
      "Das Original zeigt 50 oder 60 Bilder pro Sekunde. Mehr macht Bewegungen flüssiger, nicht das Spiel schneller.", \
      "L'original affiche 50 ou 60 images par seconde. Plus rend le mouvement plus fluide, pas le jeu plus rapide.", \
      "El original muestra 50 o 60 imágenes por segundo. Más hace el movimiento más fluido, no el juego más rápido.", \
      "L'originale mostra 50 o 60 immagini al secondo. Di più rende fluidi i movimenti, non il gioco più veloce.", \
      "Het origineel toont 50 of 60 beelden per seconde. Meer maakt bewegingen vloeiender, niet het spel sneller.") \
    X(ABOUT_LANGUAGE, "For the launcher and the game. A disc that does not have it stays in its own.", \
      "Für den Launcher und das Spiel. Eine Disc, die sie nicht hat, bleibt bei ihrer eigenen.", \
      "Pour le lanceur et le jeu. Un disque qui ne l'a pas garde la sienne.", \
      "Para el lanzador y el juego. Un disco que no lo tenga sigue con el suyo.", \
      "Per il launcher e il gioco. Un disco che non ce l'ha resta nella sua.", \
      "Voor de launcher en het spel. Een disc die ze niet heeft, houdt zijn eigen taal.") \
    X(ABOUT_LOG_LEVEL, "How much the log keeps. More helps when a fault is looked for.", \
      "Wie viel im Log steht. Mehr hilft, wenn ein Fehler gesucht wird.", \
      "Ce que garde le journal. Plus aide à trouver une erreur.", \
      "Cuánto guarda el registro. Más ayuda a encontrar un fallo.", \
      "Quanto conserva il registro. Di più aiuta a trovare un errore.", \
      "Hoeveel het logboek bewaart. Meer helpt bij het zoeken naar een fout.") \
    X(EMPTY, "Empty", "Leer", "Vide", "Vacío", "Vuoto", "Leeg") \
    X(ABOUT_EMPTY, "Nothing is saved here yet. Start a new game, or bring one along.", \
      "Hier ist noch nichts gespeichert. Beginne ein neues Spiel oder bring eines mit.", \
      "Rien n'est encore sauvegardé ici. Commencez une partie ou apportez-en une.", \
      "Aquí aún no hay nada guardado. Empieza una partida o trae una.", \
      "Qui non c'è ancora nulla di salvato. Inizia una partita o portane una.", \
      "Hier is nog niets opgeslagen. Begin een nieuw spel of neem er een mee.") \
    X(IMPORTED, "Imported game", "Importiertes Spiel", "Partie importée", "Partida importada", "Partita importata", \
      "Geïmporteerd spel") \
    X(PLAYED, "Played", "Gespielt", "Temps de jeu", "Jugado", "Giocato", "Gespeeld") \
    X(SAVED, "Saved", "Gespeichert", "Sauvegardée", "Guardada", "Salvata", "Opgeslagen") \
    X(BEGUN, "Begun", "Begonnen", "Commencée", "Empezada", "Iniziata", "Begonnen") \
    X(HOURS, "%d h %d min", "%d h %d min", "%d h %d min", "%d h %d min", "%d h %d min", "%d u %d min") \
    X(IMPORT, "Import a game here", "Spielstand hierher importieren", "Importer une partie ici", \
      "Importar una partida aquí", "Importa qui una partita", "Spel hierheen importeren") \
    X(ABOUT_IMPORT, "A .sav of this program, Saved Games of an Xbox, or DATA0, a .psu or a memory card (.ps2) of a " \
      "PlayStation 2.", \
      "Eine .sav dieses Programms, Saved Games einer Xbox oder DATA0, eine .psu oder eine Memory Card (.ps2) einer " \
      "PlayStation 2.", \
      "Un .sav de ce programme, Saved Games d'une Xbox, ou DATA0, un .psu ou une carte mémoire (.ps2) d'une " \
      "PlayStation 2.", \
      "Un .sav de este programa, Saved Games de una Xbox, o DATA0, un .psu o una tarjeta de memoria (.ps2) de una " \
      "PlayStation 2.", \
      "Un .sav di questo programma, Saved Games di una Xbox, oppure DATA0, un .psu o una memory card (.ps2) di una " \
      "PlayStation 2.", \
      "Een .sav van dit programma, Saved Games van een Xbox, of DATA0, een .psu of een geheugenkaart (.ps2) van een " \
      "PlayStation 2.") \
    X(OPEN_FOLDER, "Open the folder", "Ordner öffnen", "Ouvrir le dossier", "Abrir la carpeta", "Apri la cartella", \
      "Map openen") \
    X(ABOUT_SAVES_FOLDER, "Each game is a file, which can be copied to another computer.", \
      "Jeder Spielstand ist eine Datei, die sich auf einen anderen Computer kopieren lässt.", \
      "Chaque partie est un fichier, que l'on peut copier sur un autre ordinateur.", \
      "Cada partida es un archivo que se puede copiar a otro ordenador.", \
      "Ogni partita è un file, che si può copiare su un altro computer.", \
      "Elk spel is een bestand, dat je naar een andere computer kunt kopiëren.") \
    X(EARLIER, "Earlier states", "Frühere Stände", "États précédents", "Estados anteriores", "Stati precedenti", \
      "Eerdere standen") \
    X(NO_EARLIER, "Nothing yet. What is saved over will be here.", \
      "Noch nichts. Was überschrieben wird, steht später hier.", \
      "Rien encore. Ce qui est remplacé se retrouvera ici.", "Nada aún. Lo que se sobrescriba aparecerá aquí.", \
      "Ancora niente. Ciò che viene sostituito finirà qui.", "Nog niets. Wat wordt vervangen, komt hier te staan.") \
    X(ABOUT_EARLIER, "Choose one to bring it back.", "Wähle einen aus, um ihn zurückzuholen.", \
      "Choisissez-en un pour le rétablir.", "Elige uno para recuperarlo.", "Scegline uno per ripristinarlo.", \
      "Kies er een om die terug te halen.") \
    X(BRING_BACK, "Bring back", "Zurückholen", "Rétablir", "Recuperar", "Ripristina", "Terughalen") \
    X(REPLACE, "Replace", "Ersetzen", "Remplacer", "Sustituir", "Sostituisci", "Vervangen") \
    X(PLACE_TAKEN, "The game that is here now goes to the earlier states.", \
      "Das Spiel, das jetzt hier liegt, kommt zu den früheren Ständen.", \
      "La partie qui est ici maintenant ira dans les états précédents.", \
      "La partida que está aquí ahora pasa a los estados anteriores.", \
      "La partita che è qui ora va tra gli stati precedenti.", \
      "Het spel dat hier nu staat, gaat naar de eerdere standen.") \
    X(WHICH_GAME, "Which game?", "Welches Spiel?", "Quelle partie ?", "¿Qué partida?", "Quale partita?", "Welk spel?") \
    X(NO_GAME_HERE, "There is no saved game of Spyro: A Hero's Tail in this file.", \
      "In dieser Datei ist kein Spielstand von Spyro: A Hero's Tail.", \
      "Ce fichier ne contient pas de partie de Spyro: A Hero's Tail.", \
      "En este archivo no hay ninguna partida de Spyro: A Hero's Tail.", \
      "In questo file non c'è nessuna partita di Spyro: A Hero's Tail.", \
      "In dit bestand staat geen spel van Spyro: A Hero's Tail.") \
    X(NOT_WRITTEN, "The file could not be written.", "Die Datei ließ sich nicht schreiben.", \
      "Le fichier n'a pas pu être écrit.", "No se ha podido escribir el archivo.", "Impossibile scrivere il file.", \
      "Het bestand kon niet worden geschreven.") \
    X(PACKS, "Texture packs", "Texturpakete", "Packs de textures", "Paquetes de texturas", "Pacchetti texture", \
      "Textuurpakketten") \
    X(REMASTER, "Remaster", "Remaster", "Remaster", "Remaster", "Remaster", "Remaster") \
    X(ORIGINALS, "The originals", "Die Originale", "Les originaux", "Los originales", "Gli originali", "De originelen") \
    X(PICTURES_MB, "%d pictures, %d MB", "%d Bilder, %d MB", "%d images, %d Mo", "%d imágenes, %d MB", \
      "%d immagini, %d MB", "%d beelden, %d MB") \
    X(PICTURES_GB, "%d pictures, %d.%d GB", "%d Bilder, %d,%d GB", "%d images, %d,%d Go", "%d imágenes, %d,%d GB", \
      "%d immagini, %d,%d GB", "%d beelden, %d,%d GB") \
    X(NO_PACK, "The game's own textures", "Die eigenen Texturen des Spiels", "Les textures du jeu", \
      "Las texturas del juego", "Le texture del gioco", "De texturen van het spel") \
    X(ABOUT_NO_PACK, "As on the disc.", "Wie auf der Disc.", "Comme sur le disque.", "Como en el disco.", \
      "Come sul disco.", "Zoals op de disc.") \
    X(ALL_PACKS, "All packs together", "Alle Pakete zusammen", "Tous les packs ensemble", "Todos los paquetes juntos", \
      "Tutti i pacchetti insieme", "Alle pakketten samen") \
    X(ABOUT_ALL_PACKS, "Where two have the same texture, the first by name counts.", \
      "Haben zwei dieselbe Textur, zählt das erste nach dem Namen.", \
      "Si deux packs ont la même texture, le premier par ordre de nom compte.", \
      "Si dos tienen la misma textura, cuenta el primero por nombre.", \
      "Se due hanno la stessa texture, conta il primo per nome.", \
      "Hebben twee dezelfde textuur, dan telt de eerste op naam.") \
    X(ABOUT_ONE_PACK, "Choose it to play with it. In the game, F9 switches between the packs.", \
      "Wähle es aus, um damit zu spielen. Im Spiel wechselt F9 zwischen den Paketen.", \
      "Choisissez-le pour jouer avec. Dans le jeu, F9 passe d'un pack à l'autre.", \
      "Elígelo para jugar con él. En el juego, F9 cambia de paquete.", \
      "Sceglilo per giocarci. Nel gioco, F9 passa da un pacchetto all'altro.", \
      "Kies het om ermee te spelen. In het spel wisselt F9 tussen de pakketten.") \
    X(ABOUT_PACK_MISSING, "%d textures are still missing in it. The page Remaster goes on with them.", \
      "%d Texturen fehlen darin noch. Auf der Seite Remaster geht es damit weiter.", \
      "Il y manque encore %d textures. La page Remaster les reprend.", \
      "Aún le faltan %d texturas. La página Remaster continúa con ellas.", \
      "Mancano ancora %d texture. La pagina Remaster va avanti con quelle.", \
      "Er ontbreken nog %d texturen. De pagina Remaster gaat ermee verder.") \
    X(NO_PACKS_YET, "There is no pack yet. The page Remaster makes one from your disc.", \
      "Es gibt noch kein Paket. Die Seite Remaster macht eines aus deiner Disc.", \
      "Il n'y a pas encore de pack. La page Remaster en fait un à partir de votre disque.", \
      "Aún no hay ningún paquete. La página Remaster hace uno con tu disco.", \
      "Non c'è ancora nessun pacchetto. La pagina Remaster ne crea uno dal tuo disco.", \
      "Er is nog geen pakket. De pagina Remaster maakt er een van je disc.") \
    X(ABOUT_PACKS_FOLDER, "Each folder in it is a pack, with a PNG file for each texture it changes.", \
      "Jeder Ordner darin ist ein Paket, mit einer PNG-Datei für jede Textur, die es ändert.", \
      "Chaque dossier est un pack, avec un fichier PNG pour chaque texture qu'il change.", \
      "Cada carpeta es un paquete, con un archivo PNG por cada textura que cambia.", \
      "Ogni cartella è un pacchetto, con un file PNG per ogni texture che cambia.", \
      "Elke map erin is een pakket, met een PNG-bestand voor elke textuur die het verandert.") \
    X(DELETE, "Delete", "Löschen", "Supprimer", "Eliminar", "Elimina", "Verwijderen") \
    X(FOR_GOOD, "The folder and everything in it are gone for good.", "Der Ordner und alles darin ist endgültig weg.", \
      "Le dossier et tout son contenu disparaissent pour de bon.", \
      "La carpeta y todo lo que contiene desaparecen para siempre.", \
      "La cartella e tutto il contenuto spariscono per sempre.", "De map en alles erin zijn dan voorgoed weg.") \
    X(NOT_DELETED, "Not all of the pack could be deleted.", "Nicht alles vom Paket ließ sich löschen.", \
      "Tout le pack n'a pas pu être supprimé.", "No se ha podido eliminar todo el paquete.", \
      "Non è stato possibile eliminare tutto il pacchetto.", "Niet alles van het pakket kon worden verwijderd.") \
    X(NEEDS_DISC, "The remaster is made from your own disc. Set one up first.", \
      "Der Remaster entsteht aus deiner eigenen Disc. Richte zuerst eine ein.", \
      "Le remaster est fait à partir de votre propre disque. Installez-en d'abord un.", \
      "El remaster se hace con tu propio disco. Primero configura uno.", \
      "Il remaster nasce dal tuo disco. Prima configurane uno.", \
      "De remaster wordt van je eigen disc gemaakt. Stel er eerst een in.") \
    X(MODEL, "Model", "Modell", "Modèle", "Modelo", "Modello", "Model") \
    X(MODEL_FROM, "%s by %s, %s.", "%s von %s, %s.", "%s de %s, %s.", "%s de %s, %s.", "%s di %s, %s.", \
      "%s van %s, %s.") \
    X(MODEL_NOT_SOLD, "%s by %s, %s: what it makes may not be sold.", \
      "%s von %s, %s: Was es macht, darf nicht verkauft werden.", \
      "%s de %s, %s : ce qu'il produit ne peut pas être vendu.", \
      "%s de %s, %s: lo que hace no se puede vender.", "%s di %s, %s: ciò che crea non può essere venduto.", \
      "%s van %s, %s: wat het maakt, mag niet worden verkocht.") \
    X(ABOUT_ULTRASHARP, "Sharp, invents little.", "Scharf, erfindet wenig.", "Net, invente peu.", \
      "Nítido, inventa poco.", "Nitido, inventa poco.", "Scherp, verzint weinig.") \
    X(ABOUT_HDCUBE, "Recommended for this game: smooth and clear, no traces of compression.", \
      "Für dieses Spiel empfohlen: glatt und klar, nimmt das Muster der Kompression heraus.", \
      "Recommandé pour ce jeu : lisse et clair, enlève les traces de compression.", \
      "Recomendado para este juego: liso y claro, quita el patrón de la compresión.", \
      "Consigliato per questo gioco: liscio e chiaro, toglie le tracce della compressione.", \
      "Aanbevolen voor dit spel: glad en helder, haalt het patroon van de compressie eruit.") \
    X(ABOUT_REMACRI, "The sharpest, invents the most.", "Am schärfsten, erfindet am meisten.", \
      "Le plus net, invente le plus.", "El más nítido, inventa más.", "Il più nitido, inventa di più.", \
      "Het scherpst, verzint het meest.") \
    X(ABOUT_NOMOS, "Soft and clean, closest to the original.", "Weich und sauber, am nächsten am Original.", \
      "Doux et propre, le plus proche de l'original.", "Suave y limpio, el más cercano al original.", \
      "Morbido e pulito, il più vicino all'originale.", "Zacht en schoon, het dichtst bij het origineel.") \
    X(REMASTER_HOW, "Your graphics card draws every texture of your disc again, four times as large. The result is a " \
      "texture pack and stays on this computer.", \
      "Deine Grafikkarte zeichnet jede Textur deiner Disc neu, viermal so groß. Heraus kommt ein Texturpaket, das auf " \
      "diesem Computer bleibt.", \
      "Votre carte graphique redessine chaque texture de votre disque, quatre fois plus grande. Il en résulte un pack " \
      "de textures qui reste sur cet ordinateur.", \
      "Tu tarjeta gráfica vuelve a dibujar cada textura de tu disco, cuatro veces más grande. El resultado es un " \
      "paquete de texturas que se queda en este ordenador.", \
      "La tua scheda grafica ridisegna ogni texture del tuo disco, quattro volte più grande. Ne nasce un pacchetto di " \
      "texture che resta su questo computer.", \
      "Je grafische kaart tekent elke textuur van je disc opnieuw, vier keer zo groot. Het resultaat is een " \
      "textuurpakket dat op deze computer blijft.") \
    X(WILL_LOAD, "Downloads %d MB first: the model, and Real-ESRGAN, which runs it.", \
      "Lädt zuerst %d MB herunter: das Modell und Real-ESRGAN, das es ausführt.", \
      "Télécharge d'abord %d Mo : le modèle et Real-ESRGAN, qui l'exécute.", \
      "Primero descarga %d MB: el modelo y Real-ESRGAN, que lo ejecuta.", \
      "Prima scarica %d MB: il modello e Real-ESRGAN, che lo esegue.", \
      "Downloadt eerst %d MB: het model en Real-ESRGAN, dat het uitvoert.") \
    X(ALL_LOADED, "Everything for it is downloaded.", "Alles dafür ist schon heruntergeladen.", \
      "Tout est déjà téléchargé.", "Todo está ya descargado.", "È già tutto scaricato.", "Alles ervoor is al gedownload.") \
    X(LOAD_AND_TEST, "Download and test", "Herunterladen und testen", "Télécharger et tester", "Descargar y probar", \
      "Scarica e prova", "Downloaden en testen") \
    X(TEST, "Test the graphics card", "Grafikkarte testen", "Tester la carte graphique", "Probar la tarjeta gráfica", \
      "Prova la scheda grafica", "Grafische kaart testen") \
    X(CARD, "Your graphics card", "Deine Grafikkarte", "Votre carte graphique", "Tu tarjeta gráfica", \
      "La tua scheda grafica", "Je grafische kaart") \
    X(CARD_WORKS, "Your graphics card can do it", "Deine Grafikkarte kann es", "Votre carte graphique y arrive", \
      "Tu tarjeta gráfica puede", "La tua scheda grafica ce la fa", "Je grafische kaart kan het") \
    X(WORK_AHEAD, "%d textures are to be drawn, %s. The computer can be used meanwhile, but the graphics card is busy.", \
      "%d Texturen sind zu zeichnen, %s. Der Computer bleibt dabei benutzbar, aber die Grafikkarte hat zu tun.", \
      "%d textures à dessiner, %s. L'ordinateur reste utilisable, mais la carte graphique est occupée.", \
      "Hay que dibujar %d texturas, %s. El ordenador se puede usar mientras tanto, pero la tarjeta gráfica está ocupada.", \
      "Ci sono %d texture da disegnare, %s. Il computer resta utilizzabile, ma la scheda grafica è occupata.", \
      "Er moeten %d texturen worden getekend, %s. De computer blijft bruikbaar, maar de grafische kaart is bezig.") \
    X(ABOUT_MINUTES, "about %d min", "etwa %d min", "environ %d min", "unos %d min", "circa %d min", "ongeveer %d min") \
    X(BEGIN, "Begin", "Anfangen", "Commencer", "Empezar", "Inizia", "Beginnen") \
    X(LOADING, "Downloading", "Wird heruntergeladen", "Téléchargement", "Descargando", "Download in corso", \
      "Wordt gedownload") \
    X(UNPACKING, "Unpacking", "Wird entpackt", "Décompression", "Extrayendo", "Estrazione", "Wordt uitgepakt") \
    X(TESTING, "Testing the graphics card", "Grafikkarte wird getestet", "Test de la carte graphique", \
      "Probando la tarjeta gráfica", "Prova della scheda grafica", "Grafische kaart wordt getest") \
    X(REMASTERING, "Drawing the textures again", "Texturen werden neu gezeichnet", "Les textures sont redessinées", \
      "Dibujando de nuevo las texturas", "Le texture vengono ridisegnate", "Texturen worden opnieuw getekend") \
    X(MEGABYTES, "%d of %d MB", "%d von %d MB", "%d sur %d Mo", "%d de %d MB", "%d di %d MB", "%d van %d MB") \
    X(TEXTURES_DONE, "%d of %d textures", "%d von %d Texturen", "%d textures sur %d", "%d de %d texturas", \
      "%d di %d texture", "%d van %d texturen") \
    X(GOES_ON, "When you cancel, what is done stays, and the next time goes on from there.", \
      "Wenn du abbrichst, bleibt das Fertige, und beim nächsten Mal geht es dort weiter.", \
      "Si vous annulez, ce qui est fait reste, et la prochaine fois reprend de là.", \
      "Si cancelas, lo hecho se queda y la próxima vez sigue desde ahí.", \
      "Se annulli, ciò che è fatto resta, e la prossima volta si riparte da lì.", \
      "Als je annuleert, blijft wat klaar is, en de volgende keer gaat het daar verder.") \
    X(PACK_DONE, "The remaster is ready", "Der Remaster ist fertig", "Le remaster est prêt", "El remaster está listo", \
      "Il remaster è pronto", "De remaster is klaar") \
    X(PACK_IS_ON, "The pack is called %s and is switched on. The next time you play, you see it.", \
      "Das Paket heißt %s und ist eingeschaltet. Beim nächsten Spielen siehst du es.", \
      "Le pack s'appelle %s et il est activé. Vous le verrez à la prochaine partie.", \
      "El paquete se llama %s y está activado. Lo verás la próxima vez que juegues.", \
      "Il pacchetto si chiama %s ed è attivo. Lo vedrai la prossima volta che giochi.", \
      "Het pakket heet %s en staat aan. De volgende keer dat je speelt, zie je het.") \
    X(TRY_AGAIN, "Try again", "Nochmal versuchen", "Réessayer", "Reintentar", "Riprova", "Opnieuw proberen") \
    X(FINISHED, "Done", "Fertig", "Terminé", "Hecho", "Fatto", "Klaar") \
    X(NO_UPSCALER, "There is no Real-ESRGAN for this system.", "Für dieses System gibt es kein Real-ESRGAN.", \
      "Il n'existe pas de Real-ESRGAN pour ce système.", "No hay Real-ESRGAN para este sistema.", \
      "Non esiste Real-ESRGAN per questo sistema.", "Er is geen Real-ESRGAN voor dit systeem.") \
    X(NO_NET, "The download did not work. Is the computer online?", \
      "Das Herunterladen hat nicht geklappt. Ist der Computer online?", \
      "Le téléchargement a échoué. L'ordinateur est-il en ligne ?", \
      "La descarga ha fallado. ¿Está el ordenador conectado?", "Il download non è riuscito. Il computer è online?", \
      "Het downloaden is niet gelukt. Is de computer online?") \
    X(BAD_DOWNLOAD, "What arrived is not the expected file, so it was thrown away.", \
      "Angekommen ist nicht die erwartete Datei, deshalb wurde sie verworfen.", \
      "Le fichier reçu n'est pas celui attendu, il a donc été jeté.", \
      "Lo recibido no es el archivo esperado, así que se ha descartado.", \
      "Il file arrivato non è quello previsto, quindi è stato scartato.", \
      "Wat aankwam is niet het verwachte bestand en is daarom weggegooid.") \
    X(NOT_UNPACKED, "Real-ESRGAN could not be unpacked. On Linux, installing unzip helps.", \
      "Real-ESRGAN ließ sich nicht entpacken. Unter Linux hilft es, unzip zu installieren.", \
      "Real-ESRGAN n'a pas pu être décompressé. Sous Linux, installer unzip aide.", \
      "No se ha podido extraer Real-ESRGAN. En Linux ayuda instalar unzip.", \
      "Impossibile estrarre Real-ESRGAN. Su Linux aiuta installare unzip.", \
      "Real-ESRGAN kon niet worden uitgepakt. Op Linux helpt het om unzip te installeren.") \
    X(NO_CARD, "No graphics card with Vulkan was found. A new driver may help.", \
      "Keine Grafikkarte mit Vulkan gefunden. Ein neuer Treiber kann helfen.", \
      "Aucune carte graphique avec Vulkan. Un nouveau pilote peut aider.", \
      "No se ha encontrado ninguna tarjeta gráfica con Vulkan. Un controlador nuevo puede ayudar.", \
      "Nessuna scheda grafica con Vulkan trovata. Un driver nuovo può aiutare.", \
      "Geen grafische kaart met Vulkan gevonden. Een nieuw stuurprogramma kan helpen.") \
    X(SOFTWARE_CARD, "Only the processor could do it here, and that would take days. A driver for the graphics card may " \
      "be missing.", \
      "Hier könnte es nur der Prozessor, und das würde Tage dauern. Vielleicht fehlt der Treiber der Grafikkarte.", \
      "Ici, seul le processeur pourrait le faire, et cela prendrait des jours. Il manque peut-être le pilote de la carte " \
      "graphique.", \
      "Aquí solo podría hacerlo el procesador, y tardaría días. Quizá falte el controlador de la tarjeta gráfica.", \
      "Qui potrebbe farlo solo il processore, e ci vorrebbero giorni. Forse manca il driver della scheda grafica.", \
      "Hier zou alleen de processor het kunnen, en dat zou dagen duren. Misschien ontbreekt het stuurprogramma van de " \
      "grafische kaart.") \
    X(TOO_SLOW, "The graphics card was not through with the test after three minutes. It is too slow for this.", \
      "Die Grafikkarte war nach drei Minuten nicht mit dem Test fertig. Sie ist dafür zu langsam.", \
      "Après trois minutes, la carte graphique n'avait pas fini le test. Elle est trop lente pour cela.", \
      "Tras tres minutos, la tarjeta gráfica no había acabado la prueba. Es demasiado lenta para esto.", \
      "Dopo tre minuti la scheda grafica non aveva finito la prova. È troppo lenta per questo.", \
      "Na drie minuten was de grafische kaart niet klaar met de test. Ze is hier te traag voor.") \
    X(WRONG_PICTURE, "The graphics card runs the model, but its pictures come out wrong. A new driver or another model " \
      "may help.", \
      "Die Grafikkarte führt das Modell aus, aber die Bilder kommen falsch heraus. Ein neuer Treiber oder ein anderes " \
      "Modell kann helfen.", \
      "La carte graphique exécute le modèle, mais les images sont fausses. Un nouveau pilote ou un autre modèle peut " \
      "aider.", \
      "La tarjeta gráfica ejecuta el modelo, pero las imágenes salen mal. Un controlador nuevo u otro modelo puede " \
      "ayudar.", \
      "La scheda grafica esegue il modello, ma le immagini sono sbagliate. Un driver nuovo o un altro modello può " \
      "aiutare.", \
      "De grafische kaart voert het model uit, maar de beelden kloppen niet. Een nieuw stuurprogramma of een ander model " \
      "kan helpen.") \
    X(UPSCALER_ENDED, "Real-ESRGAN ended before it was through.", "Real-ESRGAN hat aufgehört, bevor es fertig war.", \
      "Real-ESRGAN s'est arrêté avant la fin.", "Real-ESRGAN terminó antes de acabar.", \
      "Real-ESRGAN si è fermato prima della fine.", "Real-ESRGAN stopte voordat het klaar was.") \
    X(DISC_UNREADABLE, "The textures of the disc cannot be read. Translating it again may help.", \
      "Die Texturen der Disc lassen sich nicht lesen. Es kann helfen, sie neu zu übersetzen.", \
      "Les textures du disque sont illisibles. Le traduire à nouveau peut aider.", \
      "No se pueden leer las texturas del disco. Traducirlo de nuevo puede ayudar.", \
      "Impossibile leggere le texture del disco. Tradurlo di nuovo può aiutare.", \
      "De texturen van de disc zijn niet leesbaar. Opnieuw vertalen kan helpen.") \
    X(WRITE_ALL, "Write out every texture", "Alle Texturen rausschreiben", "Extraire toutes les textures", \
      "Extraer todas las texturas", "Estrai tutte le texture", "Alle texturen wegschrijven") \
    X(ABOUT_WRITE_ALL, "As PNG files, to make a pack of your own from. Files that are there already stay.", \
      "Als PNG-Dateien, um ein eigenes Paket daraus zu machen. Dateien, die es schon gibt, bleiben.", \
      "En fichiers PNG, pour en faire votre propre pack. Les fichiers déjà présents restent.", \
      "Como archivos PNG, para hacer tu propio paquete. Los archivos que ya existen se quedan.", \
      "Come file PNG, per farne un pacchetto tuo. I file già presenti restano.", \
      "Als PNG-bestanden, om er een eigen pakket van te maken. Bestanden die er al zijn, blijven.") \
    X(ABOUT_ORIGINALS, "They are the game's own pictures: keep them on this computer.", \
      "Es sind die eigenen Bilder des Spiels: Lass sie auf diesem Computer.", \
      "Ce sont les images du jeu : gardez-les sur cet ordinateur.", \
      "Son las imágenes del juego: déjalas en este ordenador.", \
      "Sono le immagini del gioco: tienile su questo computer.", \
      "Het zijn de beelden van het spel: hou ze op deze computer.") \
    X(WRITE_PLAYING, "Write out while playing", "Beim Spielen rausschreiben", "Extraire en jouant", \
      "Extraer al jugar", "Estrai giocando", "Tijdens het spelen wegschrijven") \
    X(ABOUT_WRITE_PLAYING, "Only what the game shows, which is a way to find a certain texture.", \
      "Nur was das Spiel zeigt. So findet man eine bestimmte Textur.", \
      "Seulement ce que le jeu montre, pour trouver une texture précise.", \
      "Solo lo que muestra el juego. Así se encuentra una textura concreta.", \
      "Solo ciò che il gioco mostra, per trovare una texture precisa.", \
      "Alleen wat het spel toont. Zo vind je een bepaalde textuur.") \
    X(DISC_IMAGES, "Disc images", "Disc-Images", "Images disque", "Imágenes de disco", "Immagini disco", \
      "Disc-images") \
    X(ALL_FILES, "All files", "Alle Dateien", "Tous les fichiers", "Todos los archivos", "Tutti i file", \
      "Alle bestanden")

#define LAUNCHER_ID(id, ...) L_##id,
typedef enum { LAUNCHER_TEXTS(LAUNCHER_ID) LAUNCHER_TEXT_COUNT } LauncherText;
#undef LAUNCHER_ID

/* In the language of the setting. UTF-8. */
const char *tr(LauncherText text);
const char *tr_in(LauncherText text, Language language);
const char *tr_english(LauncherText text);
/* What a SettingId does, in a sentence; LAUNCHER_TEXT_COUNT for one nobody chooses in the pages. */
LauncherText text_about(int setting_id);
/* By its name without L_, for test scripts; LAUNCHER_TEXT_COUNT when there is none. */
LauncherText text_named(const char *name);

#endif
