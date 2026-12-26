#include "menu_texts.h"

/* English, German, French, Spanish, Italian, Dutch, as in Language. */
static const char *const texts[T_SAME][LANGUAGES - 1] = {
    [T_MORE_OPTIONS] = { "More Options", "Weitere Optionen", "Plus d'options", "Más opciones", "Altre opzioni", "Meer opties" },
    [T_DISPLAY] = { "Display", "Anzeige", "Affichage", "Pantalla", "Schermo", "Weergave" },
    [T_GRAPHICS] = { "Graphics", "Grafik", "Graphismes", "Gráficos", "Grafica", "Beeld" },
    [T_SOUND] = { "Sound", "Ton", "Son", "Sonido", "Audio", "Geluid" },
    [T_CONTROLS] = { "Controls", "Steuerung", "Commandes", "Controles", "Comandi", "Besturing" },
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
    SAME(XBOX) = "Xbox", SAME(PLAYSTATION_2) = "PlayStation 2", SAME(GAMECUBE) = "GameCube", SAME(XBOX_ONE) = "Xbox One",
    SAME(XBOX_360) = "Xbox 360", SAME(SWITCH) = "Switch", SAME(PLAYSTATION_4) = "PlayStation 4",
    SAME(PLAYSTATION_5) = "PlayStation 5",
#undef SAME
};

const char *menu_text(MenuText text, Language language)
{
    if (text >= T_SAME)
        return same[text - T_SAME];
    return texts[text][language == LANGUAGE_AUTOMATIC ? 0 : language - 1];
}
