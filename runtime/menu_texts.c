#include "menu_texts.h"

#include <SDL3/SDL_stdinc.h>

#include "controls.h"

/* English, German, French, Spanish, Italian, Dutch, as in Language. Where one is missing, the English counts. */
static const char *const texts[T_SAME][LANGUAGES - 1] = {
    [T_EXIT_GAME] = { "Exit Game", "Spiel beenden", "Quitter le jeu", "Salir del juego", "Esci dal gioco",
                      "Spel afsluiten" },
    [T_EXIT_QUESTION] = { "Exit the game?", "Spiel beenden?", "Quitter le jeu ?", "¿Salir del juego?",
                          "Uscire dal gioco?", "Spel afsluiten?" },
    /* ~ and a letter are a button (docs/game-notes/archives.md#buttons-in-texts). */
    [T_SELECT_CANCEL] = { "~A Select ~E Cancel", "~A Wählen ~E Abbrechen", "~A Sélectionner ~E Annuler",
                          "~A Seleccionar ~E Cancelar", "~A Seleziona ~E Annulla", "~A Selecteren ~E Annuleren" },
    [T_YES] = { "Yes", "Ja", "Oui", "Sí", "Sì", "Ja" },
    [T_NO] = { "No", "Nein", "Non", "No", "No", "Nee" },
    [T_MORE_OPTIONS] = { "More Options", "Weitere Optionen", "Plus d'options", "Más opciones", "Altre opzioni", "Meer opties" },
    [T_DISPLAY] = { "Display", "Anzeige", "Affichage", "Pantalla", "Schermo", "Weergave" },
    [T_GRAPHICS] = { "Graphics", "Grafik", "Graphismes", "Gráficos", "Grafica", "Beeld" },
    [T_SOUND] = { "Sound", "Ton", "Son", "Sonido", "Audio", "Geluid" },
    [T_CONTROLS] = { "Controls", "Steuerung", "Commandes", "Controles", "Comandi", "Besturing" },
    [T_ENHANCEMENTS] = { "Enhancements", "Verbesserungen", "Améliorations", "Mejoras", "Miglioramenti", "Verbeteringen" },
    [T_DEFAULTS] = { "Defaults", "Standardwerte", "Valeurs par défaut", "Valores iniciales", "Valori predefiniti",
                     "Standaardwaarden" },
    [T_ON] = { "On", "Ein", "On", "Sí", "On", "Aan" },
    [T_OFF] = { "Off", "Aus", "Off", "No", "Off", "Uit" },
    [T_AUTOMATIC] = { "Automatic", "Automatisch", "Automatique", "Automático", "Automatico", "Automatisch" },
    [T_NEVER] = { "Never", "Nie", "Jamais", "Nunca", "Mai", "Nooit" },
    [T_NORMAL] = { "Normal", "Normal", "Normal", "Normal", "Normale", "Normaal" },
    [T_REVERSED] = { "Reversed", "Umgekehrt", "Inversé", "Invertido", "Invertito", "Omgekeerd" },
    [T_ALL] = { "All", "Alle", "Tous", "Todos", "Tutti", "Alle" },
    [T_MODE] = { "Mode", "Modus", "Mode", "Modo", "Modalità", "Modus" },
    [T_WINDOW] = { "Window", "Fenster", "Fenêtre", "Ventana", "Finestra", "Venster" },
    [T_BORDERLESS] = { "Borderless", "Randlos", "Sans bordure", "Sin bordes", "Senza bordi", "Randloos" },
    [T_FULL_SCREEN] = { "Full screen", "Vollbild", "Plein écran", "Pantalla completa", "Schermo intero",
                        "Volledig scherm" },
    [T_WINDOW_SIZE] = { "Window size", "Fenstergröße", "Taille de la fenêtre", "Tamaño de ventana",
                        "Dimensioni finestra", "Venstergrootte" },
    [T_VSYNC] = { "VSync", "VSync", "VSync", "VSync", "VSync", "VSync" },
    [T_RESOLUTION] = { "Resolution", "Auflösung", "Résolution", "Resolución", "Risoluzione", "Resolutie" },
    [T_AS_WINDOW] = { "As the window", "Wie das Fenster", "Comme la fenêtre", "Como la ventana", "Come la finestra",
                      "Als het venster" },
    [T_SMOOTH_EDGES] = { "Smooth edges", "Kantenglättung", "Anticrénelage", "Suavizado", "Bordi morbidi",
                         "Gladde randen" },
    [T_SHARP_TEXTURES] = { "Sharp textures", "Scharfe Texturen", "Textures nettes", "Texturas nítidas",
                           "Texture nitide", "Scherpe texturen" },
    [T_TEXTURE_PACK] = { "Texture pack", "Texturpaket", "Pack de textures", "Paquete de texturas",
                         "Pacchetto texture", "Textuurpakket" },
    [T_RENDERER] = { "Renderer (next start)", "Renderer (nächster Start)", "Moteur (au redémarrage)",
                     "Motor (al reiniciar)", "Motore (al riavvio)", "Renderer (na herstart)" },
    [T_SPEAKERS] = { "Speakers", "Lautsprecher", "Haut-parleurs", "Altavoces", "Altoparlanti", "Luidsprekers" },
    [T_KEYS] = { "Keys", "Tasten", "Touches", "Teclas", "Tasti", "Toetsen" },
    [T_MOVING] = { "Movement", "Bewegung", "Déplacements", "Movimiento", "Movimento", "Bewegen" },
    [T_ACTING] = { "Actions", "Aktionen", "Actions", "Acciones", "Azioni", "Acties" },
    [T_LOOKING] = { "Camera and screens", "Kamera und Ansichten", "Caméra et écrans", "Cámara y pantallas", "Telecamera e schermate", "Camera en schermen" },
    [T_PRESS_A_KEY] = { "press a key", "Taste drücken", "appuyez", "pulsa una tecla", "premi un tasto", "druk op een toets" },
    [T_ACTS + KEY_FORWARD] = { "Forwards", "Vorwärts", "Avancer", "Adelante", "Avanti", "Vooruit" },
    [T_ACTS + KEY_BACK] = { "Backwards", "Rückwärts", "Reculer", "Atrás", "Indietro", "Achteruit" },
    [T_ACTS + KEY_LEFT] = { "Left", "Links", "Gauche", "Izquierda", "Sinistra", "Links" },
    [T_ACTS + KEY_RIGHT] = { "Right", "Rechts", "Droite", "Derecha", "Destra", "Rechts" },
    [T_ACTS + KEY_WALK] = { "Walk slowly", "Langsam gehen", "Marcher", "Caminar", "Camminare", "Langzaam lopen" },
    [T_ACTS + KEY_JUMP] = { "Jump, glide", "Springen, gleiten", "Sauter, planer", "Saltar, planear", "Saltare, planare", "Springen, zweven" },
    [T_ACTS + KEY_ATTACK] = { "Breath, shoot", "Atem, schießen", "Souffle, tirer", "Aliento, disparar", "Soffio, sparare", "Adem, schieten" },
    [T_ACTS + KEY_AIM] = { "Aim", "Zielen", "Viser", "Apuntar", "Mirare", "Richten" },
    [T_ACTS + KEY_CHARGE] = { "Charge, boost", "Rammen, Schub", "Charger, turbo", "Embestir, turbo", "Carica, turbo", "Rammen, turbo" },
    [T_ACTS + KEY_SPECIAL] = { "Strong attack", "Starker Angriff", "Attaque forte", "Ataque fuerte", "Attacco forte", "Sterke aanval" },
    [T_ACTS + KEY_USE] = { "Talk, use, shield", "Reden, benutzen, Schild", "Parler, utiliser, bouclier", "Hablar, usar, escudo", "Parlare, usare, scudo", "Praten, gebruiken, schild" },
    [T_ACTS + KEY_BRAKE] = { "Brake", "Bremsen", "Freiner", "Frenar", "Frenare", "Remmen" },
    [T_ACTS + KEY_BREATH_FIRE] = { "Fire breath", "Feueratem", "Souffle de feu", "Aliento de fuego", "Soffio di fuoco", "Vuuradem" },
    [T_ACTS + KEY_BREATH_ELECTRIC] = { "Electric breath", "Elektroatem", "Souffle électrique", "Aliento eléctrico", "Soffio elettrico", "Elektrische adem" },
    [T_ACTS + KEY_BREATH_WATER] = { "Water breath", "Wasseratem", "Souffle d'eau", "Aliento de agua", "Soffio d'acqua", "Wateradem" },
    [T_ACTS + KEY_BREATH_ICE] = { "Ice breath", "Eisatem", "Souffle de glace", "Aliento de hielo", "Soffio di ghiaccio", "IJsadem" },
    [T_ACTS + KEY_BREATH_NEXT] = { "Next breath", "Nächster Atem", "Souffle suivant", "Aliento siguiente", "Soffio successivo", "Volgende adem" },
    [T_ACTS + KEY_BREATH_BEFORE] = { "Previous breath", "Voriger Atem", "Souffle précédent", "Aliento anterior", "Soffio precedente", "Vorige adem" },
    [T_ACTS + KEY_CAMERA_LEFT] = { "Camera left", "Kamera links", "Caméra à gauche", "Cámara izquierda", "Telecamera a sinistra", "Camera links" },
    [T_ACTS + KEY_CAMERA_RIGHT] = { "Camera right", "Kamera rechts", "Caméra à droite", "Cámara derecha", "Telecamera a destra", "Camera rechts" },
    [T_ACTS + KEY_CAMERA_UP] = { "Camera up", "Kamera hoch", "Caméra en haut", "Cámara arriba", "Telecamera in alto", "Camera omhoog" },
    [T_ACTS + KEY_CAMERA_DOWN] = { "Camera down", "Kamera runter", "Caméra en bas", "Cámara abajo", "Telecamera in basso", "Camera omlaag" },
    [T_ACTS + KEY_CAMERA_BEHIND] = { "Camera behind", "Kamera dahinter", "Caméra derrière", "Cámara detrás", "Telecamera dietro", "Camera achter" },
    [T_ACTS + KEY_COUNTS] = { "Show counts", "Zähler zeigen", "Voir les totaux", "Ver recuento", "Mostra totali", "Tellers tonen" },
    [T_ACTS + KEY_ATLAS] = { "Atlas", "Atlas", "Atlas", "Atlas", "Atlante", "Atlas" },
    [T_KEY_SPACE] = { "Space", "Leertaste", "Espace", "Espacio", "Spazio", "Spatie" },
    [T_KEY_ENTER] = { "Enter", "Enter", "Entrée", "Intro", "Invio", "Enter" },
    [T_KEY_BACKSPACE] = { "Backspace", "Rücktaste", "Retour arrière", "Retroceso", "Backspace", "Backspace" },
    [T_KEY_LEFT_SHIFT] = { "Left Shift", "Shift links", "Maj gauche", "Mayús izquierda", "Maiusc sinistro", "Shift links" },
    [T_KEY_RIGHT_SHIFT] = { "Right Shift", "Shift rechts", "Maj droite", "Mayús derecha", "Maiusc destro", "Shift rechts" },
    [T_KEY_LEFT_CTRL] = { "Left Ctrl", "Strg links", "Ctrl gauche", "Ctrl izquierda", "Ctrl sinistro", "Ctrl links" },
    [T_KEY_RIGHT_CTRL] = { "Right Ctrl", "Strg rechts", "Ctrl droite", "Ctrl derecha", "Ctrl destro", "Ctrl rechts" },
    [T_KEY_LEFT_ALT] = { "Left Alt", "Alt links", "Alt gauche", "Alt izquierda", "Alt sinistro", "Alt links" },
    [T_KEY_RIGHT_ALT] = { "Right Alt", "Alt Gr", "Alt Gr", "Alt Gr", "Alt Gr", "Alt Gr" },
    [T_KEY_UP] = { "Up arrow", "Pfeil hoch", "Flèche haut", "Flecha arriba", "Freccia su", "Pijl omhoog" },
    [T_KEY_DOWN] = { "Down arrow", "Pfeil runter", "Flèche bas", "Flecha abajo", "Freccia giù", "Pijl omlaag" },
    [T_KEY_LEFT] = { "Left arrow", "Pfeil links", "Flèche gauche", "Flecha izquierda", "Freccia sinistra", "Pijl links" },
    [T_KEY_RIGHT] = { "Right arrow", "Pfeil rechts", "Flèche droite", "Flecha derecha", "Freccia destra", "Pijl rechts" },
    [T_MOUSE_LEFT] = { "Left mouse button", "Linke Maustaste", "Clic gauche", "Clic izquierdo", "Tasto sinistro", "Linkermuisknop" },
    [T_MOUSE_MIDDLE] = { "Middle mouse button", "Mittlere Maustaste", "Clic central", "Clic central", "Tasto centrale", "Middelste muisknop" },
    [T_MOUSE_RIGHT] = { "Right mouse button", "Rechte Maustaste", "Clic droit", "Clic derecho", "Tasto destro", "Rechtermuisknop" },
    [T_MOUSE_BACK] = { "Back thumb button", "Hintere Daumentaste", "Bouton pouce arrière", "Botón pulgar atrás", "Tasto pollice dietro", "Achterste duimknop" },
    [T_MOUSE_FORWARD] = { "Front thumb button", "Vordere Daumentaste", "Bouton pouce avant", "Botón pulgar delante", "Tasto pollice davanti", "Voorste duimknop" },
    [T_WHEEL_UP] = { "Wheel up", "Mausrad hoch", "Molette haut", "Rueda arriba", "Rotella su", "Wiel omhoog" },
    [T_WHEEL_DOWN] = { "Wheel down", "Mausrad runter", "Molette bas", "Rueda abajo", "Rotella giù", "Wiel omlaag" },
    [T_MOUSE_CAMERA] = { "Mouse camera", "Mauskamera", "Caméra à la souris", "Cámara con ratón",
                         "Telecamera col mouse", "Camera met muis" },
    [T_MOUSE_SPEED] = { "Mouse speed", "Mausgeschwindigkeit", "Vitesse de la souris", "Velocidad del ratón",
                        "Velocità del mouse", "Muissnelheid" },
    [T_MOUSE_Y] = { "Mouse Y-Axis", "Maus Y-Achse", "Axe Y de la souris", "Eje Y del ratón", "Asse Y del mouse",
                    "Y-as van de muis" },
    [T_CAMERA_RETURN] = { "Camera returns after", "Kamera kehrt zurück nach", "Retour de la caméra après",
                          "La cámara vuelve tras", "La telecamera torna dopo", "Camera keert terug na" },
    [T_SHOULDERS] = { "L and R on", "L und R auf", "L et R sur", "L y R en", "L e R su", "L en R op" },
    [T_BUTTON_PICTURES] = { "Button pictures", "Tastensymbole", "Images des boutons", "Iconos de botones",
                            "Icone dei pulsanti", "Knopafbeeldingen" },
    [T_KEYBOARD] = { "Keyboard", "Tastatur", "Clavier", "Teclado", "Tastiera", "Toetsenbord" },
    [T_CHARGE_CAMERA] = { "Mouse camera while charging", "Mauskamera beim Rammen", "Caméra souris en charge",
                          "Cámara con ratón al embestir", "Telecamera mouse in carica", "Muiscamera bij rammen" },
    [T_SKIP_INTRO] = { "Skip intro", "Intro überspringen", "Passer l'intro", "Omitir intro", "Salta intro", "Intro overslaan" },
    [T_FRAME_RATE] = { "Frame rate", "Bildrate", "Images par seconde", "Imágenes por segundo", "Fotogrammi al secondo",
                       "Beeldsnelheid" },
    [T_ORIGINAL] = { "Original", "Original", "D'origine", "Original", "Originale", "Origineel" },
    [T_UNLIMITED] = { "Unlimited", "Unbegrenzt", "Illimité", "Sin límite", "Senza limite", "Onbeperkt" },
    [T_PADS] = { "Controller", "Controller", "Manette", "Mando", "Controller", "Controller" },
    [T_PRESS_A_BUTTON] = { "press a button", "Knopf drücken", "appuyez", "pulsa un botón", "premi un pulsante", "druk op een knop" },
    [T_PAUSE] = { "Pause", "Pause", "Pause", "Pausa", "Pausa", "Pauze" },
    [T_PAD_UP] = { "D-pad up", "Steuerkreuz hoch", "Croix haut", "Cruceta arriba", "Croce su", "D-pad omhoog" },
    [T_PAD_DOWN] = { "D-pad down", "Steuerkreuz runter", "Croix bas", "Cruceta abajo", "Croce giù", "D-pad omlaag" },
    [T_PAD_LEFT] = { "D-pad left", "Steuerkreuz links", "Croix gauche", "Cruceta izquierda", "Croce sinistra", "D-pad links" },
    [T_PAD_RIGHT] = { "D-pad right", "Steuerkreuz rechts", "Croix droite", "Cruceta derecha", "Croce destra", "D-pad rechts" },
    [T_LEFT_STICK] = { "Press left stick", "Linker Stick gedrückt", "Stick gauche enfoncé", "Pulsar stick izquierdo",
                       "Levetta sinistra premuta", "Linkerstick ingedrukt" },
    [T_RIGHT_STICK] = { "Press right stick", "Rechter Stick gedrückt", "Stick droit enfoncé", "Pulsar stick derecho",
                        "Levetta destra premuta", "Rechterstick ingedrukt" },
    [T_BUTTON] = { "Button %d", "Knopf %d", "Bouton %d", "Botón %d", "Pulsante %d", "Knop %d" },
    [T_CROSS] = { "Cross", "Kreuz", "Croix", "Equis", "Croce", "Kruisje" },
    [T_CIRCLE] = { "Circle", "Kreis", "Rond", "Círculo", "Cerchio", "Rondje" },
    [T_SQUARE] = { "Square", "Quadrat", "Carré", "Cuadrado", "Quadrato", "Vierkant" },
    [T_TRIANGLE] = { "Triangle", "Dreieck", "Triangle", "Triángulo", "Triangolo", "Driehoek" },
};

static const char *const same[MENU_TEXTS - T_SAME] = {
#define SAME(text) [T_##text - T_SAME]
    SAME(SIZE_1) = "640 x 480", SAME(SIZE_2) = "1280 x 960", SAME(SIZE_3) = "1920 x 1440", SAME(SIZE_4) = "2560 x 1920",
    SAME(SIZE_5) = "3200 x 2400", SAME(SIZE_6) = "3840 x 2880", SAME(SIZE_7) = "4480 x 3360", SAME(SIZE_8) = "5120 x 3840",
    SAME(TIMES_2) = "2x", SAME(TIMES_4) = "4x", SAME(TIMES_8) = "8x", SAME(TIMES_16) = "16x",
    SAME(VULKAN) = "Vulkan", SAME(DIRECT3D) = "Direct3D 12",
    SAME(STEREO) = "Stereo", SAME(SURROUND) = "Surround 5.1", SAME(PRO_LOGIC) = "Pro Logic II", SAME(MONO) = "Mono",
    SAME(PERCENT_25) = "25%", SAME(PERCENT_50) = "50%", SAME(PERCENT_75) = "75%", SAME(PERCENT_100) = "100%",
    SAME(PERCENT_125) = "125%", SAME(PERCENT_150) = "150%", SAME(PERCENT_200) = "200%", SAME(PERCENT_300) = "300%",
    SAME(PERCENT_400) = "400%",
    SAME(SECONDS_1) = "1 s", SAME(SECONDS_2) = "2 s", SAME(SECONDS_3) = "3 s", SAME(SECONDS_5) = "5 s",
    SAME(SECONDS_10) = "10 s",
    SAME(LB_RB) = "LB, RB", SAME(LT_RT) = "LT, RT",
    SAME(RATE_60) = "60", SAME(RATE_120) = "120", SAME(RATE_144) = "144", SAME(RATE_240) = "240",
    SAME(XBOX) = "Xbox", SAME(PLAYSTATION_2) = "PlayStation 2", SAME(GAMECUBE) = "GameCube", SAME(XBOX_ONE) = "Xbox One",
    SAME(XBOX_360) = "Xbox 360", SAME(SWITCH) = "Switch", SAME(PLAYSTATION_4) = "PlayStation 4",
    SAME(PLAYSTATION_5) = "PlayStation 5",
#undef SAME
};

void menu_key_text(int code, Language language, char *text, size_t size)
{
    static const struct { int code; MenuText text; } named[] = {
        { SDL_SCANCODE_SPACE, T_KEY_SPACE }, { SDL_SCANCODE_RETURN, T_KEY_ENTER }, { SDL_SCANCODE_BACKSPACE, T_KEY_BACKSPACE },
        { SDL_SCANCODE_LSHIFT, T_KEY_LEFT_SHIFT }, { SDL_SCANCODE_RSHIFT, T_KEY_RIGHT_SHIFT },
        { SDL_SCANCODE_LCTRL, T_KEY_LEFT_CTRL }, { SDL_SCANCODE_RCTRL, T_KEY_RIGHT_CTRL },
        { SDL_SCANCODE_LALT, T_KEY_LEFT_ALT }, { SDL_SCANCODE_RALT, T_KEY_RIGHT_ALT }, { SDL_SCANCODE_UP, T_KEY_UP },
        { SDL_SCANCODE_DOWN, T_KEY_DOWN }, { SDL_SCANCODE_LEFT, T_KEY_LEFT }, { SDL_SCANCODE_RIGHT, T_KEY_RIGHT },
        { MOUSE_LEFT, T_MOUSE_LEFT }, { MOUSE_MIDDLE, T_MOUSE_MIDDLE }, { MOUSE_RIGHT, T_MOUSE_RIGHT },
        { MOUSE_BACK, T_MOUSE_BACK }, { MOUSE_FORWARD, T_MOUSE_FORWARD }, { MOUSE_WHEEL_UP, T_WHEEL_UP },
        { MOUSE_WHEEL_DOWN, T_WHEEL_DOWN }
    };

    for (size_t i = 0; i < SDL_arraysize(named); i++)
        if (named[i].code == code) {
            SDL_strlcpy(text, menu_text(named[i].text, language), size);
            return;
        }
    controls_key_name(code, text, size);
}

void menu_pad_text(int code, ButtonKind kind, Language language, char *text, size_t size)
{
    /* South, east, west, north, back, start, both shoulder buttons, both triggers. NULL is one with a translated name. */
    enum { NAMES = 10 };
    static const int codes[NAMES] = {
        SDL_GAMEPAD_BUTTON_SOUTH + 1, SDL_GAMEPAD_BUTTON_EAST + 1, SDL_GAMEPAD_BUTTON_WEST + 1, SDL_GAMEPAD_BUTTON_NORTH + 1,
        SDL_GAMEPAD_BUTTON_BACK + 1, SDL_GAMEPAD_BUTTON_START + 1, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER + 1,
        SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER + 1, PAD_LEFT_TRIGGER, PAD_RIGHT_TRIGGER
    };
    static const char *const names[BUTTON_KINDS][NAMES] = {
        [BUTTONS_XBOX] = { "A", "B", "X", "Y", "Back", "Start", "Black", "White", "L", "R" },
        [BUTTONS_PLAYSTATION] = { NULL, NULL, NULL, NULL, "Select", "Start", "L1", "R1", "L2", "R2" },
        [BUTTONS_GAMECUBE] = { "A", "B", "X", "Y", "Back", "Start", "L", "Z", "L", "R" },
        [BUTTONS_KEYS] = { "A", "B", "X", "Y", "Back", "Start", "LB", "RB", "LT", "RT" },
        [BUTTONS_XBOX_TODAY] = { "A", "B", "X", "Y", "View", "Menu", "LB", "RB", "LT", "RT" },
        [BUTTONS_XBOX_360] = { "A", "B", "X", "Y", "Back", "Start", "LB", "RB", "LT", "RT" },
        [BUTTONS_SWITCH] = { "B", "A", "Y", "X", "Minus", "Plus", "L", "R", "ZL", "ZR" },
        [BUTTONS_PLAYSTATION_4] = { NULL, NULL, NULL, NULL, "Share", "Options", "L1", "R1", "L2", "R2" },
        [BUTTONS_PLAYSTATION_5] = { NULL, NULL, NULL, NULL, "Create", "Options", "L1", "R1", "L2", "R2" }
    };
    static const struct { int code; MenuText text; } others[] = {
        { SDL_GAMEPAD_BUTTON_DPAD_UP + 1, T_PAD_UP }, { SDL_GAMEPAD_BUTTON_DPAD_DOWN + 1, T_PAD_DOWN },
        { SDL_GAMEPAD_BUTTON_DPAD_LEFT + 1, T_PAD_LEFT }, { SDL_GAMEPAD_BUTTON_DPAD_RIGHT + 1, T_PAD_RIGHT },
        { SDL_GAMEPAD_BUTTON_LEFT_STICK + 1, T_LEFT_STICK }, { SDL_GAMEPAD_BUTTON_RIGHT_STICK + 1, T_RIGHT_STICK }
    };

    for (int i = 0; i < NAMES; i++)
        if (codes[i] == code) {
            SDL_strlcpy(text, names[kind][i] ? names[kind][i] : menu_text((MenuText)(T_CROSS + i), language), size);
            return;
        }
    for (size_t i = 0; i < SDL_arraysize(others); i++)
        if (others[i].code == code) {
            SDL_strlcpy(text, menu_text(others[i].text, language), size);
            return;
        }
    SDL_snprintf(text, size, menu_text(T_BUTTON, language), code);
}

const char *menu_text(MenuText text, Language language)
{
    const char *translated;

    if (text >= T_SAME)
        return same[text - T_SAME];
    translated = texts[text][language == LANGUAGE_AUTOMATIC ? 0 : language - 1];
    return translated ? translated : texts[text][0];
}
