#ifndef HEROS_TAIL_LAUNCHER_TEXTS_H
#define HEROS_TAIL_LAUNCHER_TEXTS_H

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
    X(CHOOSE_IMAGE, "Choose a disc image", "Disc-Image auswählen", "Choisir une image disque", \
      "Elegir una imagen de disco", "Scegli un'immagine disco", "Disc-image kiezen") \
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
    X(SYSTEM, "System", "System", "Système", "Sistema", "Sistema", "Systeem") \
    X(LANGUAGE, "Language", "Sprache", "Langue", "Idioma", "Lingua", "Taal") \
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
    X(ABOUT_VSYNC, "On: each picture waits for the screen. Off: less delay, but pictures may tear.", \
      "Ein: Jedes Bild wartet auf den Bildschirm. Aus: weniger Verzögerung, aber Bilder können zerreißen.", \
      "On : chaque image attend l'écran. Off : moins de délai, mais l'image peut se déchirer.", \
      "Sí: cada imagen espera a la pantalla. No: menos retraso, pero la imagen puede cortarse.", \
      "On: ogni immagine aspetta lo schermo. Off: meno ritardo, ma l'immagine può spezzarsi.", \
      "Aan: elk beeld wacht op het scherm. Uit: minder vertraging, maar beelden kunnen scheuren.") \
    X(ABOUT_RESOLUTION, "How finely the game is drawn. The Xbox had 640x480. More is more work for the graphics card.", \
      "Wie fein das Spiel gezeichnet wird. Die Xbox hatte 640x480. Mehr ist mehr Arbeit für die Grafikkarte.", \
      "La finesse du dessin. La Xbox avait 640x480. Plus demande plus de travail à la carte graphique.", \
      "Con qué detalle se dibuja el juego. La Xbox tenía 640x480. Más es más trabajo para la tarjeta gráfica.", \
      "Quanto è fine il disegno. La Xbox aveva 640x480. Di più è più lavoro per la scheda grafica.", \
      "Hoe fijn het spel wordt getekend. De Xbox had 640x480. Meer is meer werk voor de grafische kaart.") \
    X(ABOUT_EDGES, "Takes the stair steps out of slanted edges.", "Nimmt schrägen Kanten die Treppenstufen.", \
      "Supprime l'effet d'escalier des bords obliques.", "Quita los escalones de los bordes inclinados.", \
      "Toglie le scalette dai bordi obliqui.", "Haalt de traptreden uit schuine randen.") \
    X(ABOUT_SHARP, "Keeps the ground sharp in the distance.", "Hält den Boden auch in der Ferne scharf.", \
      "Garde le sol net au loin.", "Mantiene nítido el suelo a lo lejos.", "Mantiene nitido il terreno in lontananza.", \
      "Houdt de grond ook in de verte scherp.") \
    X(ABOUT_PACK, "Textures from a folder in place of the game's own. The page Textures says where they belong.", \
      "Texturen aus einem Ordner statt der eigenen des Spiels. Wohin sie gehören, steht auf der Seite Texturen.", \
      "Des textures d'un dossier à la place de celles du jeu. La page Textures dit où les mettre.", \
      "Texturas de una carpeta en lugar de las del juego. La página Texturas dice dónde ponerlas.", \
      "Texture da una cartella al posto di quelle del gioco. La pagina Texture dice dove metterle.", \
      "Texturen uit een map in plaats van die van het spel. De pagina Texturen zegt waar ze horen.") \
    X(ABOUT_RENDERER, "Automatic suits nearly every computer. Try another one when the picture is wrong.", \
      "Automatisch passt fast immer. Probiere ein anderes, wenn das Bild nicht stimmt.", \
      "Automatique convient presque toujours. Essayez-en un autre si l'image est fausse.", \
      "Automático vale casi siempre. Prueba otro si la imagen sale mal.", \
      "Automatico va bene quasi sempre. Provane un altro se l'immagine è sbagliata.", \
      "Automatisch past bijna altijd. Probeer een andere als het beeld niet klopt.") \
    X(ABOUT_SPEAKERS, "Automatic follows your sound device. Pro Logic is for older receivers.", \
      "Automatisch richtet sich nach deinem Audiogerät. Pro Logic ist für ältere Receiver.", \
      "Automatique suit votre appareil audio. Pro Logic est fait pour les anciens amplis.", \
      "Automático sigue a tu dispositivo de audio. Pro Logic es para receptores antiguos.", \
      "Automatico segue il tuo dispositivo audio. Pro Logic è per i ricevitori meno recenti.", \
      "Automatisch volgt je geluidsapparaat. Pro Logic is voor oudere receivers.") \
    X(ABOUT_MOUSE_CAMERA, "The mouse turns the camera.", "Die Maus dreht die Kamera.", "La souris tourne la caméra.", \
      "El ratón gira la cámara.", "Il mouse gira la telecamera.", "De muis draait de camera.") \
    X(ABOUT_MOUSE_SPEED, "How far the camera turns when the mouse moves.", \
      "Wie weit sich die Kamera dreht, wenn sich die Maus bewegt.", "De combien la caméra tourne quand la souris bouge.", \
      "Cuánto gira la cámara al mover el ratón.", "Quanto gira la telecamera quando il mouse si muove.", \
      "Hoe ver de camera draait als de muis beweegt.") \
    X(ABOUT_MOUSE_Y, "Normal: the mouse forwards looks up. Reversed: it looks down.", \
      "Normal: Maus nach vorn schaut nach oben. Umgekehrt: nach unten.", \
      "Normal : la souris vers l'avant regarde en haut. Inversé : en bas.", \
      "Normal: el ratón hacia delante mira arriba. Invertido: abajo.", \
      "Normale: il mouse in avanti guarda in alto. Invertito: in basso.", \
      "Normaal: de muis naar voren kijkt omhoog. Omgekeerd: omlaag.") \
    X(ABOUT_RETURN, "How long after the last move of the mouse the game turns the camera by itself again.", \
      "Wie lange nach der letzten Mausbewegung das Spiel die Kamera wieder selbst dreht.", \
      "Combien de temps après le dernier mouvement de la souris le jeu reprend la caméra.", \
      "Cuánto tarda el juego en volver a mover la cámara tras el último movimiento del ratón.", \
      "Dopo quanto dall'ultimo movimento del mouse il gioco riprende la telecamera.", \
      "Hoelang na de laatste muisbeweging het spel de camera weer zelf draait.") \
    X(ABOUT_SHOULDERS, "Where aiming and the strong attack are. On the Xbox they were on the triggers.", \
      "Wo Zielen und der starke Angriff liegen. Auf der Xbox waren sie auf den Triggern.", \
      "Où sont la visée et l'attaque forte. Sur Xbox, elles étaient sur les gâchettes.", \
      "Dónde están apuntar y el ataque fuerte. En la Xbox estaban en los gatillos.", \
      "Dove sono la mira e l'attacco forte. Sulla Xbox erano sui grilletti.", \
      "Waar richten en de sterke aanval zitten. Op de Xbox zaten ze op de triggers.") \
    X(ABOUT_PICTURES, "Which buttons the game's texts show. Automatic follows what you play with.", \
      "Welche Knöpfe in den Texten des Spiels stehen. Automatisch richtet sich danach, womit du spielst.", \
      "Les boutons montrés dans les textes du jeu. Automatique suit ce que vous utilisez.", \
      "Qué botones muestran los textos del juego. Automático sigue a lo que uses.", \
      "Quali pulsanti mostrano i testi del gioco. Automatico segue ciò con cui giochi.", \
      "Welke knoppen de teksten van het spel tonen. Automatisch volgt waarmee je speelt.") \
    X(ABOUT_CHARGE, "The mouse turns the camera while charging too, which the original does not allow.", \
      "Die Maus dreht die Kamera auch beim Rammen, was das Original nicht erlaubt.", \
      "La souris tourne la caméra aussi pendant la charge, ce que l'original ne permet pas.", \
      "El ratón gira la cámara también al embestir, algo que el original no permite.", \
      "Il mouse gira la telecamera anche durante la carica, cosa che l'originale non permette.", \
      "De muis draait de camera ook tijdens het rammen, wat het origineel niet toestaat.") \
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
    X(ABOUT_HDCUBE, "Recommended for this game: smooth and clear, takes the pattern of the compression out.", \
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
const char *tr_english(LauncherText text);
/* By its name without L_, for test scripts; LAUNCHER_TEXT_COUNT when there is none. */
LauncherText text_named(const char *name);

#endif
