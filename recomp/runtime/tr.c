/* The port's own words in the game's language (tr.h). Each row is an
 * English phrase and the same in Japanese, French, German, Italian and
 * Spanish, as LANGUAGE_JP.. LANGUAGE_ES; NULL keeps the English. The
 * instructions use the game's own names in each language for its moves,
 * Pokémon and minigames, as its messages have them; in them [A] [B] [1]
 * [2] [-] [page] [shake] [either shake] [move] [up] [down] [left] [right]
 * stay as they are (hle_text.c fills them in). Format strings keep their
 * conversions in the same order. */
#include "tr.h"

#include "game.h"

#include <string.h>

int g_tr_language;

typedef struct {
    const char* en;
    const char* t[5]; /* Japanese, French, German, Italian, Spanish */
} Row;

static const Row kRows[] = {
    /* The Options book's sections */
    {"Display", {"画面", "Affichage", "Anzeige", "Schermo", "Pantalla"}},
    {"Keyboard", {"キーボード", "Clavier", "Tastatur", "Tastiera", "Teclado"}},
    {"Controller", {"コントローラー", "Manette", "Controller", "Controller", "Mando"}},
    {"Gameplay", {"ゲーム", "Jeu", "Spiel", "Gioco", "Juego"}},
    {"Audio", {"サウンド", "Son", "Ton", "Audio", "Sonido"}},
    {"Dual screen", {"2画面", "Double écran", "Zwei Bildschirme", "Doppio schermo", "Doble pantalla"}},
    {"Options", {"オプション", "Options", "Optionen", "Opzioni", "Opciones"}},
    {"PokéPark Pad", {"ポケパークパッド", NULL, NULL, NULL, NULL}},
    {"Friends", {"ともだち", "Amis", "Freunde", "Amici", "Amigos"}},
    {"Map", {"マップ", "Carte", "Karte", "Mappa", "Mapa"}},
    {"Slot 1", {"ファイル 1", "Partie 1", "Spielstand 1", "Partita 1", "Partida 1"}},
    {"Slot 2", {"ファイル 2", "Partie 2", "Spielstand 2", "Partita 2", "Partida 2"}},
    /* Its rows */
    {"Fullscreen", {"フルスクリーン", "Plein écran", "Vollbild", "Schermo intero", "Pantalla completa"}},
    {"Resolution", {"解像度", "Résolution", "Auflösung", "Risoluzione", "Resolución"}},
    {"Aspect ratio", {"画面比率", "Format d'image", "Seitenverhältnis", "Formato", "Relación de aspecto"}},
    {"Anti-aliasing", {"アンチエイリアス", "Anticrénelage", "Kantenglättung", "Anti-aliasing", "Antialiasing"}},
    {"Frame rate", {"フレームレート", "Images/s", "Bildrate", "Frequenza", "Fotogramas"}},
    {"V-sync", {"Vシンク", "Synchro V", "V-Sync", "V-sync", "V-sync"}},
    {"Field of view", {"見える広さ", "Champ de vision", "Sichtfeld", "Campo visivo", "Campo de visión"}},
    {"Filtering", {"フィルタリング", "Filtrage", "Filterung", "Filtro", "Filtrado"}},
    {"Texture pack", {"テクスチャパック", "Pack de textures", "Texturpaket", "Pacchetto texture", "Pack de texturas"}},
    {"Movies", {"ムービー", "Vidéos", "Videos", "Filmati", "Vídeos"}},
    {"Renderer", {"レンダラー", "Rendu", "Renderer", "Renderer", "Renderizador"}},
    {"Updates", {"アップデート", "Mises à jour", "Updates", "Aggiornamenti", "Actualizaciones"}},
    {"Close game", {"ゲームを終わる", "Quitter le jeu", "Spiel beenden", "Chiudi il gioco", "Cerrar el juego"}},
    {"Text speed", {"文字の速さ", "Vitesse du texte", "Textgeschwindigkeit", "Velocità testo", "Velocidad del texto"}},
    {"Berries", {"きのみ", "Baies", "Beeren", "Bacche", "Bayas"}},
    {"Prices", {"ねだん", "Prix", "Preise", "Prezzi", "Precios"}},
    {"Damage dealt", {"あたえるダメージ", "Dégâts infligés", "Verursachter Schaden", "Danni inflitti", "Daño causado"}},
    {"Damage taken", {"受けるダメージ", "Dégâts subis", "Erlittener Schaden", "Danni subiti", "Daño recibido"}},
    {"Chase speed", {"おいかけっこの速さ", "Vitesse de la course", "Fangspiel-Tempo", "Velocità acchiapparello",
                     "Velocidad del pilla pilla"}},
    {"Autosave", {"オートセーブ", "Sauvegarde auto", "Autom. Speichern", "Salvataggio auto", "Autoguardado"}},
    {"Language", {"言語", "Langue", "Sprache", "Lingua", "Idioma"}},
    {"Language pack", {"言語パック", "Pack de langue", "Sprachpaket", "Pacchetto lingua", "Pack de idioma"}},
    {"Swap screens", {"画面を入れかえ", "Inverser les écrans", "Bildschirme tauschen", "Scambia schermi",
                      "Intercambiar pantallas"}},
    {"Map on main", {"マップをメイン画面に", "Carte à l'écran principal", "Karte auf Hauptbildschirm",
                     "Mappa sullo schermo principale", "Mapa en pantalla principal"}},
    {"Music", {"音楽", "Musique", "Musik", "Musica", "Música"}},
    {"Sound effects", {"効果音", "Effets sonores", "Soundeffekte", "Effetti sonori", "Efectos de sonido"}},
    {"Voices", {"ボイス", "Voix", "Stimmen", "Voci", "Voces"}},
    {"Voices language", {"ボイスの言語", "Langue des voix", "Sprache der Stimmen", "Lingua delle voci",
                         "Idioma de las voces"}},
    {"Camera speed", {"カメラの速さ", "Vitesse de la caméra", "Kameratempo", "Velocità telecamera",
                      "Velocidad de la cámara"}},
    {"Invert up/down", {"上下反転", "Inverser haut/bas", "Oben/unten umkehren", "Inverti su/giù",
                        "Invertir arriba/abajo"}},
    {"Invert left/right", {"左右反転", "Inverser gauche/droite", "Links/rechts umkehren", "Inverti sinistra/destra",
                           "Invertir izquierda/derecha"}},
    {"Rumble", {"しんどう", "Vibrations", "Vibration", "Vibrazione", "Vibración"}},
    {"Button icons", {"ボタンの絵", "Icônes des boutons", "Tastensymbole", "Icone dei tasti", "Iconos de botones"}},
    {"Nintendo layout", {"Nintendoの配置", "Disposition Nintendo", "Nintendo-Belegung", "Layout Nintendo",
                         "Distribución Nintendo"}},
    {"Stick dead zone", {"スティックの遊び", "Zone morte du stick", "Stick-Totzone", "Zona morta dello stick",
                         "Zona muerta del stick"}},
    {"Gyro aiming", {"ジャイロでねらう", "Visée gyroscopique", "Gyro-Zielen", "Mira con giroscopio",
                     "Apuntar con giroscopio"}},
    {"Gyro speed", {"ジャイロの速さ", "Vitesse du gyroscope", "Gyro-Tempo", "Velocità giroscopio",
                    "Velocidad del giroscopio"}},
    {"Gyro steering", {"ジャイロでそうさ", "Pilotage gyroscopique", "Gyro-Steuerung", "Sterzo con giroscopio",
                       "Dirección con giroscopio"}},
    {"Reset all controls", {"操作をすべて元にもどす", "Réinitialiser les commandes", "Steuerung zurücksetzen",
                            "Ripristina i comandi", "Restablecer los controles"}},
    {"Import Wii save", {"Wiiのセーブを取りこむ", "Importer une sauvegarde Wii", "Wii-Spielstand importieren",
                         "Importa salvataggio Wii", "Importar partida de Wii"}},
    {"Export Wii save", {"Wiiのセーブを書き出す", "Exporter une sauvegarde Wii", "Wii-Spielstand exportieren",
                         "Esporta salvataggio Wii", "Exportar partida de Wii"}},
    {"Touch controls", {"タッチ操作", "Commandes tactiles", "Touch-Steuerung", "Comandi touch", "Controles táctiles"}},
    /* The bindings */
    {"Up", {"上", "Haut", "Oben", "Su", "Arriba"}},
    {"Down", {"下", "Bas", "Unten", "Giù", "Abajo"}},
    {"Left", {"左", "Gauche", "Links", "Sinistra", "Izquierda"}},
    {"Right", {"右", "Droite", "Rechts", "Destra", "Derecha"}},
    {"2: Jump", {"2: ジャンプ", "2 : Sauter", "2: Springen", "2: Salta", "2: Saltar"}},
    {"1: Dash", {"1: ダッシュ", "1 : Sprint", "1: Sprint", "1: Sprint", "1: Sprint"}},
    {"A: Call", {"A: よぶ", "A : Appeler", "A: Rufen", "A: Chiama", "A: Llamar"}},
    {"B: Look", {"B: 見回す", "B : Regarder", "B: Umsehen", "B: Guarda", "B: Mirar"}},
    {"+: Pad", {"+: パッド", "+ : Pad", "+: Pad", "+: Pad", "+: Pad"}},
    {"-: Photos", {"-: 写真", "- : Photos", "-: Fotos", "-: Foto", "-: Fotos"}},
    {"HOME: First person", {"HOME: ピカチュウの目で見る", "HOME : Vue subjective", "HOME: Ego-Perspektive", "HOME: Prima persona",
                            "HOME: Primera persona"}},
    {"Shake", {"シェイク", "Secouer", "Schütteln", "Scuoti", "Agitar"}},
    {"Shake 2", {"シェイク2", "Secouer 2", "Schütteln 2", "Scuoti 2", "Agitar 2"}},
    /* A movie's Skip, and the title's, for touch alone */
    {"Skip", {"スキップ", "Passer", "Weiter", "Salta", "Saltar"}},
    {"Back", {"もどる", "Retour", "Zurück", "Indietro", "Volver"}},
    {"Touch the screen", {"がめんに　タッチ", "Touchez l'écran", "Bildschirm berühren", "Tocca lo schermo", "Toca la pantalla"}},
    {"Menus 2: Select", {"メニュー 2: 決定", "Menus 2 : Valider", "Menüs 2: Auswählen", "Menu 2: Seleziona",
                         "Menús 2: Elegir"}},
    {"Menus 1: Back", {"メニュー 1: もどる", "Menus 1 : Retour", "Menüs 1: Zurück", "Menu 1: Indietro",
                       "Menús 1: Atrás"}},
    {"Menus A", {"メニュー A", "Menus A", "Menüs A", "Menu A", "Menús A"}},
    {"Menus B", {"メニュー B", "Menus B", "Menüs B", "Menu B", "Menús B"}},
    {"Minigames 2", {"ミニゲーム 2", "Mini-jeux 2", "Minispiele 2", "Minigiochi 2", "Minijuegos 2"}},
    {"Minigames 1", {"ミニゲーム 1", "Mini-jeux 1", "Minispiele 1", "Minigiochi 1", "Minijuegos 1"}},
    {"Minigames A", {"ミニゲーム A", "Mini-jeux A", "Minispiele A", "Minigiochi A", "Minijuegos A"}},
    {"Minigames B", {"ミニゲーム B", "Mini-jeux B", "Minispiele B", "Minigiochi B", "Minijuegos B"}},
    {"D-pad up", {"方向ボタン上", "Croix haut", "Steuerkreuz oben", "Croce su", "Cruceta arriba"}},
    {"D-pad down", {"方向ボタン下", "Croix bas", "Steuerkreuz unten", "Croce giù", "Cruceta abajo"}},
    {"D-pad left", {"方向ボタン左", "Croix gauche", "Steuerkreuz links", "Croce sinistra", "Cruceta izquierda"}},
    {"D-pad right", {"方向ボタン右", "Croix droite", "Steuerkreuz rechts", "Croce destra", "Cruceta derecha"}},
    /* Values */
    {"On", {"オン", "Oui", "An", "Sì", "Sí"}},
    {"Off", {"オフ", "Non", "Aus", "No", "No"}},
    {"Auto", {"自動", "Auto", "Auto", "Auto", "Auto"}},
    {"Auto (%dx)", {"自動 (%dx)", NULL, NULL, NULL, NULL}},
    {"Auto (%s)", {"自動 (%s)", NULL, NULL, NULL, NULL}},
    {"On (%d)", {"オン (%d)", "Oui (%d)", "An (%d)", "Sì (%d)", "Sí (%d)"}},
    {" (no gyro)", {" (ジャイロなし)", " (pas de gyroscope)", " (kein Gyro)", " (niente giroscopio)",
                    " (sin giroscopio)"}},
    {" (restart)", {" (再起動)", " (redémarrer)", " (Neustart)", " (riavvia)", " (reiniciar)"}},
    {" (making its pack)", {" (パック作成中)", " (création du pack)", " (Paket wird erstellt)",
                            " (creazione pacchetto)", " (creando el pack)"}},
    {" (pick its disc)", {" (ディスクを選ぶ)", " (choisir le disque)", " (Disc auswählen)", " (scegli il disco)",
                          " (elige el disco)"}},
    {"Original", {"元のまま", "Original", "Original", "Originale", "Original"}},
    {"None found", {"見つかりません", "Aucun trouvé", "Keins gefunden", "Nessuno trovato", "Ninguno"}},
    {"Sharpened", {"くっきり", "Plus net", "Geschärft", "Più nitido", "Más nítido"}},
    {"AI upscaled", {"AIで高画質", "Agrandi par IA", "KI-hochskaliert", "Ingrandito con IA", "Escalado con IA"}},
    {"Light", {"弱", "Léger", "Leicht", "Leggera", "Suave"}},
    {"Normal", {"中", "Normal", "Normal", "Normale", "Normal"}},
    {"Strong", {"強", "Fort", "Stark", "Forte", "Fuerte"}},
    {"Instant", {"すぐに", "Instantané", "Sofort", "Immediato", "Instantáneo"}},
    {"Free", {"無料", "Gratuit", "Gratis", "Gratis", "Gratis"}},
    {"None", {"なし", "Aucun", "Keiner", "Nessuno", "Ninguno"}},
    {"%s is out", {"%sが出ました", "%s est sortie", "%s ist da", "%s è uscita", "Ya salió %s"}},
    {"Checking", {"確認中", "Vérification", "Wird geprüft", "Verifica", "Comprobando"}},
    {"Up to date", {"最新です", "À jour", "Aktuell", "Aggiornato", "Actualizado"}},
    {"Can't check", {"確認できません", "Vérification impossible", "Prüfung nicht möglich", "Impossibile verificare",
                     "No se puede comprobar"}},
    {"From a disc...", {"ディスクから…", "Depuis un disque...", "Von einer Disc ...", "Da un disco...",
                        "Desde un disco..."}},
    {"Restart the game", {"ゲームを再起動してください", "Redémarrez le jeu", "Starte das Spiel neu", "Riavvia il gioco",
                          "Reinicia el juego"}},
    {"Update: %s", {"アップデート: %s", "Mise à jour : %s", "Update: %s", "Aggiornamento: %s", "Actualización: %s"}},
    {"Again to close", {"もう一度で終わる", "Encore pour quitter", "Erneut zum Beenden", "Ancora per chiudere",
                        "Otra vez para cerrar"}},
    {"Press a key", {"キーを　おしてください", "Appuyez sur une touche", "Drücke eine Taste", "Premi un tasto",
                     "Pulsa una tecla"}},
    {"Press a button", {"ボタンを　おしてください", "Appuyez sur un bouton", "Drücke einen Knopf", "Premi un pulsante",
                        "Pulsa un botón"}},
    {"Select: open its download page", {"決定: ダウンロードページを開く", "Valider : ouvrir la page de téléchargement",
                                        "Auswählen: Download-Seite öffnen", "Seleziona: apri la pagina di download",
                                        "Elegir: abrir la página de descarga"}},
    {"Esc: cancel", {"Esc: キャンセル", "Échap : annuler", "Esc: Abbrechen", "Esc: annulla", "Esc: cancelar"}},
    {"Select: rebind    Y: clear", {"決定: へんこう    Y: 消す", "Valider : changer    Y : effacer",
                                    "Auswählen: ändern    Y: löschen", "Seleziona: cambia    Y: cancella",
                                    "Elegir: cambiar    Y: borrar"}},
    {"Select: rebind    Delete: clear", {"決定: へんこう    Delete: 消す", "Valider : changer    Suppr : effacer",
                                         "Auswählen: ändern    Entf: löschen", "Seleziona: cambia    Canc: cancella",
                                         "Elegir: cambiar    Supr: borrar"}},
    /* Languages */
    {"English", {"えいご", "Anglais", "Englisch", "Inglese", "Inglés"}},
    {"Japanese", {"日本語", "Japonais", "Japanisch", "Giapponese", "Japonés"}},
    {"French", {"フランス語", "Français", "Französisch", "Francese", "Francés"}},
    {"German", {"ドイツ語", "Allemand", "Deutsch", "Tedesco", "Alemán"}},
    {"Italian", {"イタリア語", "Italien", "Italienisch", "Italiano", "Italiano"}},
    {"Spanish", {"スペイン語", "Espagnol", "Spanisch", "Spagnolo", "Español"}},
    /* Wii saves (wii_save.c) */
    {"Imported", {"取りこみました", "Importée", "Importiert", "Importato", "Importada"}},
    {"Not a Wii save", {"Wiiのセーブではありません", "Pas une sauvegarde Wii", "Kein Wii-Spielstand",
                        "Non è un salvataggio Wii", "No es una partida de Wii"}},
    {"Another game's save", {"ほかのゲームのセーブです", "Sauvegarde d'un autre jeu", "Spielstand eines anderen Spiels",
                             "Salvataggio di un altro gioco", "Partida de otro juego"}},
    {"Couldn't read it", {"読みこめません", "Lecture impossible", "Konnte nicht gelesen werden", "Impossibile leggerlo",
                          "No se pudo leer"}},
    {"Couldn't save it", {"保存できません", "Enregistrement impossible", "Konnte nicht gespeichert werden",
                          "Impossibile salvarlo", "No se pudo guardar"}},
    /* Language packs (langpack.c) */
    {"Making the %s pack (%d of %d)", {"%sのパックを作成中 (%d/%d)", "Création du pack %s (%d sur %d)",
                                       "%s-Paket wird erstellt (%d von %d)", "Creazione pacchetto %s (%d di %d)",
                                       "Creando el pack de %s (%d de %d)"}},
    {"Making the %s pack", {"%sのパックを作成中", "Création du pack %s", "%s-Paket wird erstellt",
                            "Creazione pacchetto %s", "Creando el pack de %s"}},
    {"%s ready", {"%sの準備ができました", "%s : prêt", "%s bereit", "%s pronto", "%s listo"}},
    {": restart", {": 再起動してください", " : redémarrez", ": Neustart", ": riavvia", ": reinicia"}},
    {" and ", {"と", " et ", " und ", " e ", " y "}},
    {", ", {"、", NULL, NULL, NULL, NULL}},
    {"Reading the disc image", {"ディスクイメージを読みこみ中", "Lecture de l'image disque", "Disc-Abbild wird gelesen",
                                "Lettura dell'immagine del disco", "Leyendo la imagen de disco"}},
    {"The discs' file tables couldn't be read", {"ディスクのファイル一覧を読みこめません",
                                                 "Impossible de lire la liste des fichiers des disques",
                                                 "Die Dateilisten der Discs konnten nicht gelesen werden",
                                                 "Impossibile leggere l'elenco dei file dei dischi",
                                                 "No se pudo leer la lista de archivos de los discos"}},
    {"Nothing on that disc fits this game", {"このディスクには　このゲームに使えるものがありません",
                                             "Rien sur ce disque ne convient à ce jeu",
                                             "Nichts auf dieser Disc passt zu diesem Spiel",
                                             "Niente su quel disco va bene per questo gioco",
                                             "Nada de ese disco sirve para este juego"}},
    {"The pack couldn't be written: is the storage full?", {"パックを書きこめません。空き容量はありますか?",
                                                            "Impossible d'écrire le pack : stockage plein ?",
                                                            "Das Paket konnte nicht geschrieben werden: Speicher voll?",
                                                            "Impossibile scrivere il pacchetto: memoria piena?",
                                                            "No se pudo escribir el pack: ¿almacenamiento lleno?"}},
    {"That disc image couldn't be read. Is the file complete?", {"そのディスクイメージを読みこめません。ファイルは完全ですか?",
                                                                 "Impossible de lire cette image disque. Le fichier est-il complet ?",
                                                                 "Das Disc-Abbild konnte nicht gelesen werden. Ist die Datei vollständig?",
                                                                 "Impossibile leggere l'immagine del disco. Il file è completo?",
                                                                 "No se pudo leer la imagen de disco. ¿Está completo el archivo?"}},
    {"That disc image couldn't be opened", {"そのディスクイメージを開けません", "Impossible d'ouvrir cette image disque",
                                            "Das Disc-Abbild konnte nicht geöffnet werden",
                                            "Impossibile aprire l'immagine del disco", "No se pudo abrir la imagen de disco"}},
    {"The game's own files couldn't be read", {"ゲームのファイルを読みこめません", "Impossible de lire les fichiers du jeu",
                                               "Die Dateien des Spiels konnten nicht gelesen werden",
                                               "Impossibile leggere i file del gioco",
                                               "No se pudieron leer los archivos del juego"}},
    {"The game's own disc image couldn't be opened again", {"ゲームのディスクイメージを開けません",
                                                            "Impossible de rouvrir l'image disque du jeu",
                                                            "Das Disc-Abbild des Spiels ließ sich nicht erneut öffnen",
                                                            "Impossibile riaprire l'immagine del disco del gioco",
                                                            "No se pudo volver a abrir la imagen de disco del juego"}},
    {"The disc image's files couldn't be read", {"ディスクイメージのファイルを読みこめません",
                                                 "Impossible de lire les fichiers de l'image disque",
                                                 "Die Dateien des Disc-Abbilds konnten nicht gelesen werden",
                                                 "Impossibile leggere i file dell'immagine del disco",
                                                 "No se pudieron leer los archivos de la imagen de disco"}},
    {"The languages folder couldn't be found", {"言語フォルダが見つかりません", "Dossier des langues introuvable",
                                                "Sprachordner nicht gefunden", "Cartella delle lingue non trovata",
                                                "No se encontró la carpeta de idiomas"}},
    {"Couldn't start making the pack", {"パックの作成を始められません", "Impossible de commencer le pack",
                                        "Das Paket konnte nicht gestartet werden", "Impossibile avviare il pacchetto",
                                        "No se pudo empezar el pack"}},

    /* The controls' instructions (hle_text.c): the keys' names */
    {"the stick", {"スティック", "le stick", "den Stick", "lo stick", "el stick"}},
    {"nothing", {"なし", "rien", "nichts", "niente", "nada"}},
    {"%s and %s", {"%sと%s", "%s et %s", "%s und %s", "%s e %s", "%s y %s"}},
    {"%s or %s", {"%sか%s", "%s ou %s", "%s oder %s", "%s o %s", "%s o %s"}},
    {"%s, %s, %s and %s", {"%s、%s、%s、%s", "%s, %s, %s et %s", "%s, %s, %s und %s", "%s, %s, %s e %s",
                           "%s, %s, %s y %s"}},
    /* Cake Contraption */
    {"Move the cursor on the screen\nwith the mouse to play.",
     {"画面に　出ている　カーソルを\nマウスで　動かして　操作しよう。", "Déplace le curseur à l'écran\navec la souris pour jouer.",
      "Bewege den Zeiger auf dem\nBildschirm mit der Maus!", "Muovi il cursore sullo schermo\ncon il mouse per giocare.",
      "Mueve el cursor de la pantalla\ncon el ratón para jugar."}},
    {"Move the cursor on the screen\nwith the right stick to play.",
     {"画面に　出ている　カーソルを\n右スティックで　動かして　操作しよう。",
      "Déplace le curseur à l'écran\navec le stick droit pour jouer.",
      "Bewege den Zeiger auf dem\nBildschirm mit dem rechten Stick!",
      "Muovi il cursore sullo schermo\ncon lo stick destro per giocare.",
      "Mueve el cursor de la pantalla\ncon el stick derecho para jugar."}},
    {"Drag on the screen to move\nthe cursor to play.",
     {"画面を　なぞって\nカーソルを　動かそう。", "Fais glisser ton doigt sur l'écran\npour déplacer le curseur.",
      "Wische über den Bildschirm,\num den Zeiger zu bewegen!", "Trascina il dito sullo schermo\nper muovere il cursore.",
      "Desliza el dedo por la pantalla\npara mover el cursor."}},
    {"Aim the cursor at a cake ingredient,\nand press [A] to shoot it!",
     {"ケーキの　材料に\nカーソルを　合わせて\n[A]ボタンで　発射しよう！",
      "Vise les ingrédients des\ngâteaux avec le curseur\net tire en appuyant sur [A] !",
      "Ziele mit dem Zeiger auf eine\nder Backzutaten und drücke [A],\num auf sie zu schießen!",
      "Punta il cursore sugli ingredienti\nper fare le torte e premi [A] per\ncolpirli!",
      "Sitúa el cursor sobre un ingrediente\nde la tarta y dispara pulsando [A]."}},
    /* Dance Inferno */
    {"Press the button on each move's\nicon as it comes up, and hold it\nto its bar's end, to dance\njust like Lopunny.",
     {"おどりの　アイコンが　出たら\nその　ボタンを　おして\nバーの　終わりまで　おしつづけ\nミミロップの　お手本どおりに　おどろう。",
      "Quand une icône apparaît, appuie\nsur la touche indiquée et maintiens-la\njusqu'au bout de la barre pour\nreproduire les mouvements de Lockpin.",
      "Drücke die Taste auf dem Symbol\njeder Bewegung, sobald es erscheint,\nund halte sie bis zum Ende des\nBalkens, um wie Schlapor zu tanzen!",
      "Quando compare l'icona di una mossa,\npremi il tasto indicato e tienilo\npremuto fino alla fine della barra\nper ballare proprio come Lopunny.",
      "Cuando aparezca el icono de un paso,\npulsa el botón que muestra y\nmantenlo hasta el final de la barra\npara bailar igual que Lopunny."}},
    /* Power Bash */
    {"When a Pokémon appears,\npress [shake] by turns\nto swing at it!",
     {"ポケモンが　現れたら\n[shake]を　かわりばんこに　おして\nふっとばそう！",
      "Quand un Pokémon apparaît, appuie\ntour à tour sur [shake]\npour le frapper !",
      "Erscheint ein gegnerisches Pokémon,\ndrücke abwechselnd [shake],\num es wegzuschleudern.",
      "Quando compare un Pokémon, premi\na turno [shake]\nper colpirlo!",
      "¡Cuando aparezca un Pokémon,\npulsa [shake] por turnos\npara golpearlo!"}},
    {"Swing when the Pokémon is close to\nthe center to get a high score.",
     {"真ん中に　近いときに\nふると　得点が　高く　なるよ。",
      "Si tu le frappes quand il est près\ndu centre, il te donnera\nplus de points.",
      "Schlägst du zu, während das Pokémon\nnahe der Mitte ist, gibt es\nmehr Punkte.",
      "Totalizzi più punti se lo colpisci\nproprio quando è vicino al centro.",
      "Cuanto más cerca esté del centro\ncuando lo golpees, más\npuntos conseguirás."}},
    /* Flight of Fancy */
    {"When you want to fly to the side,\npress [left] or [right].",
     {"横に　飛びたいときは\n[left]か　[right]を　おそう。", "Pour te déplacer horizontalement,\nappuie sur [left] ou [right].",
      "Drücke [left] oder [right], um dich\nhorizontal über den Bildschirm\nzu bewegen.",
      "Se vuoi virare a destra o a sinistra,\npremi [left] o [right].",
      "Cuando quieras volar hacia los lados,\npulsa [left] o [right]."}},
    {"When you want to fly to the side,\npush the left stick left or right.",
     {"横に　飛びたいときは\n左スティックを　左右に　たおそう。",
      "Pour te déplacer horizontalement,\nincline le stick gauche\nvers la gauche ou la droite.",
      "Neige den linken Stick nach links\noder rechts, um dich horizontal\nüber den Bildschirm zu bewegen.",
      "Se vuoi virare a destra o a sinistra,\ninclina lo stick sinistro\nin quella direzione.",
      "Cuando quieras volar hacia los lados,\ninclina el stick izquierdo\na la izquierda o a la derecha."}},
    {"When you want to fly to the side,\npush the stick left or right.",
     {"横に　飛びたいときは\nスティックを　左右に　たおそう。",
      "Pour te déplacer horizontalement,\nincline le stick\nvers la gauche ou la droite.",
      "Neige den Stick nach links\noder rechts, um dich horizontal\nüber den Bildschirm zu bewegen.",
      "Se vuoi virare a destra o a sinistra,\ninclina lo stick\nin quella direzione.",
      "Cuando quieras volar hacia los lados,\ninclina el stick\na la izquierda o a la derecha."}},
    {"When you want to fly up or down,\npress [up] or [down].",
     {"上下に　飛びたいときは\n[up]か　[down]を　おそう。", "Pour te déplacer verticalement,\nappuie sur [up] ou [down].",
      "Drücke [up] oder [down], um dich\nvertikal über den Bildschirm\nzu bewegen.",
      "Se vuoi prendere o perdere quota,\npremi [up] o [down].",
      "Cuando quieras volar hacia arriba o\nhacia abajo, pulsa [up] o [down]."}},
    {"When you want to fly up or down,\npush the left stick up or down.",
     {"上下に　飛びたいときは\n左スティックを　上下に　たおそう。",
      "Pour te déplacer verticalement,\nincline le stick gauche\nvers le haut ou le bas.",
      "Neige den linken Stick nach oben\noder unten, um dich vertikal\nüber den Bildschirm zu bewegen.",
      "Se vuoi prendere o perdere quota,\ninclina lo stick sinistro\nin alto o in basso.",
      "Cuando quieras volar hacia arriba o\nhacia abajo, inclina el stick\nizquierdo hacia arriba o abajo."}},
    {"When you want to fly up or down,\npush the stick up or down.",
     {"上下に　飛びたいときは\nスティックを　上下に　たおそう。",
      "Pour te déplacer verticalement,\nincline le stick\nvers le haut ou le bas.",
      "Neige den Stick nach oben\noder unten, um dich vertikal\nüber den Bildschirm zu bewegen.",
      "Se vuoi prendere o perdere quota,\ninclina lo stick\nin alto o in basso.",
      "Cuando quieras volar hacia arriba o\nhacia abajo, inclina el stick\nhacia arriba o abajo."}},
    {"Press [2] while steering\nto move faster.",
     {"移動しながら\n[2]ボタンを　おすと　素早く\n移動できるよ。", "Pour te déplacer rapidement,\nappuie sur [2] en te dirigeant.",
      "Wenn du beim Steuern [2] drückst,\nerhöht sich dein Flugtempo.",
      "Se premi [2] mentre ti dirigi,\nvolerai più velocemente.", "Pulsa [2] mientras te diriges\npara ir más deprisa."}},
    /* The partners' moves */
    {"Oshawott uses Water-type moves.\nHold down [1], then release it\nto use Water Gun. Hold\n[either shake] to use Razor Shell.",
     {"ミジュマルは　水の技が　使える。\n[1]ボタンで　エネルギーを　ためて\nはなすと　みずでっぽう。\n[either shake]を　おしつづけると　シェルブレード。",
      "Moustillon utilise des capacités\nde type Eau.\nAppuie sur [1] pour te concentrer,\net relâche pour utiliser Pistolet à O !\n"
      "Maintiens [either shake] pour\nutiliser Coquilame.",
      "Ottaro setzt Attacken vom Typ\nWasser ein.\nHalte [1] gedrückt, um Energie\naufzuladen, und lass los, um\n"
      "Aquaknarre einzusetzen. Halte\n[either shake], um Kalkklinge\neinzusetzen.",
      "Oshawott usa mosse di tipo Acqua.\nTieni premuto [1] e rilascialo\nper usare Pistolacqua. Tieni premuto\n"
      "[either shake] per usare Conchilama.",
      "Oshawott puede usar movimientos\nde tipo Agua.\nMantén pulsado [1] y suéltalo\npara usar Pistola Agua. Mantén\n"
      "[either shake] para usar Concha Filo."}},
    {"Snivy is good at jumping.\nHold [2] to jump higher.[page]Snivy uses Grass-type moves.\nHold [1] to charge, and release it\n"
     "to use Leaf Storm. Hold\n[either shake] to use Leaf Tornado.",
     {"ツタージャは　ジャンプが　得意だ。\n[2]ボタンを　おしつづけると\n高く　ジャンプできるぞ。[page]ツタージャは　草の技が　使える。\n"
      "[1]ボタンで　エネルギーを　ためて\nはなすと　リーフストーム。\n[either shake]を　おしつづけると　グラスミキサー。",
      "Vipélierre est douée pour le saut.\nMaintiens [2] appuyé pour\nsauter plus haut.[page]Elle maîtrise des capacités de type\n"
      "Plante. Concentre l'énergie en\nmaintenant [1] appuyé et relâche\npour utiliser Tempêteverte.\n"
      "Maintiens [either shake] pour\nutiliser Phytomixeur.",
      "Serpifeu kann sehr hoch springen.\nHältst du [2] gedrückt,\nspringst du höher als sonst![page]Serpifeu setzt im Kampf\n"
      "Pflanzen-Attacken ein.\nLade mit [1] Energie auf,\num Blättersturm zu entfesseln.\nHältst du [either shake],\n"
      "greifst du mit Grasmixer an.",
      "Snivy è bravissima nei salti.\nTieni premuto [2] per saltare molto\nin alto.[page]Le sue mosse sono di tipo Erba.\n"
      "Tieni premuto [1] per accumulare\nenergia. Quando rilasci il pulsante,\nscatenerà Verdebufera.\n"
      "Se tieni premuto [either shake],\nutilizzerà Vorticerba.",
      "Snivy es muy buena saltando.\nSi mantienes pulsado [2], saltará\nmás alto.[page]Usa movimientos de tipo Planta.\n"
      "Mantén pulsado [1] para acumular\nenergía y suéltalo para usar\nLluevehojas. Mantén [either shake]\npara usar Ciclón Hojas."}},
    {"Tepig's Tackle is very powerful!\nTry Dashing into a rock,\nand you might be able to break it.[page]"
     "Tepig uses Fire-type moves.\nHold, then release [1]\nto use Flamethrower. Hold\n[either shake] to use Heat Crash.",
     {"ポカブの　たいあたりは\nとても　強力だ。\nダッシュで　岩に　ぶつかってみよう。[page]ポカブは　炎の技が　使えるぞ。\n"
      "[1]ボタンで　エネルギーを　ためて\nはなすと　かえんほうしゃ。\n[either shake]を　おしつづけると　ヒートスタンプ。",
      "Gruikui possède une attaque\ntrès puissante. Sprinte vers\nun gros rocher pour voir ![page]"
      "Gruikui peut utiliser des capacités\nde type Feu. Garde [1] appuyé\nun moment pour déclencher\n"
      "Lance-Flamme. Maintiens\n[either shake] pour utiliser Tacle Feu.",
      "Floink verfügt über eine sehr starke\nSprintattacke. Versuch einfach mal,\naus dem Sprint heraus Felsen\n"
      "anzurempeln![page]Floink kämpft mit Feuer-Attacken.\nSetze Flammenwurf ein, indem du\n"
      "[1] länger gedrückt hältst und dann\nwieder loslässt. Halte\n[either shake], um Brandstempel\neinzusetzen.",
      "Tepig è in grado di mandare alcuni\ntipi di rocce in frantumi. Prova a\ncolpirne una durante uno sprint.[page]"
      "Le sue mosse sono di tipo Fuoco.\nSe tieni premuto [1] e poi\nrilasci il pulsante, Tepig userà\n"
      "Lanciafiamme. Se tieni premuto\n[either shake], userà Marchiafuoco.",
      "Tepig puede romper rocas usando\nSprint y chocando contra ellas.[page]Para usar Lanzallamas, mantén\n"
      "pulsado [1] y después suéltalo.\nPara usar Golpe Calor,\nmantén [either shake]."}},
    {"You can move this elevator\nby using Snivy's Leaf Tornado.[page]Hold [either shake]\non the elevator\nto use Leaf Tornado.",
     {"このエレベーターは　ツタージャの\nグラスミキサーを　当てることで\n動かすことが　できるぞ。[page]エレベーターの　上で\n"
      "[either shake]を　おしつづけて\nグラスミキサーを　出してみよう。",
      "Cet ascenseur peut être activé grâce\nau Phytomixeur de Vipélierre.[page]Monte sur l'ascenseur et maintiens\n"
      "[either shake] pour utiliser\nPhytomixeur.",
      "Du kannst diesen Aufzug mithilfe\nvon Serpifeus Grasmixer in Betrieb\nnehmen.[page]Setze Grasmixer ein, indem du\n"
      "[either shake] gedrückt hältst, wenn\ndu dich auf dem Aufzug befindest.",
      "Puoi attivare questa\npiattaforma ascensore usando\nla mossa Vorticerba di Snivy![page]Salici sopra e tieni premuto\n"
      "[either shake] per usarla.",
      "Puedes mover este ascensor usando\nel movimiento Ciclón Hojas de Snivy.[page]Colócate sobre el ascensor\n"
      "y mantén [either shake]\npara usar Ciclón Hojas."}},
    {"You can break these blocks by using\nTepig's Tackle or Heat Crash.[page]When you're beside the block,\n"
     "you can smash it with a Tackle.\nWhen you're above the block, hold\n[either shake] to use Heat Crash.",
     {"このブロックは　ポカブの　たいあたりか\nヒートスタンプで　こわせるぞ。[page]ブロックの　横からは\nたいあたりで　こわせる。\n"
      "ブロックの　上では\n[either shake]を　おしつづけて\nヒートスタンプを　出してみよう。",
      "Ce bloc peut être brisé grâce\nau Tacle Feu de Gruikui.[page]Monte sur le bloc et maintiens\n[either shake] pour\n"
      "utiliser Tacle Feu.",
      "Du kannst den Block unter dir\nmit Floinks Brandstempel zerstören\nund so aus dem Weg schaffen![page]"
      "Setze Brandstempel ein, indem du\n[either shake] gedrückt hältst,\nwenn du auf einem Block stehst.",
      "Puoi distruggere il blocco in basso\nusando la mossa Marchiafuoco\ndi Tepig![page]Sali sul blocco e tieni premuto\n"
      "[either shake].",
      "Puedes romper ese bloque usando\nel movimiento Golpe Calor de Tepig.[page]Colócate sobre el bloque\n"
      "y mantén [either shake]\npara usar Golpe Calor."}},
    /* Iron Tail */
    {"In a battle with a different\ncondition for winning, that\ncondition is shown on screen.\nAchieve the goal!\n"
     "Hold [either shake]\nto use Iron Tail.",
     {"いつもとちがう　バトルでは\n勝つための　条件が\n表示される。\n目標を　達成しよう！\n[either shake]を　おしつづけると\n"
      "アイアンテールが　使えるぞ。",
      "Certains duels ont des conditions de\nvictoire spécifiques qui s'affichent.\nRemplis-les pour gagner ![page]"
      "Maintiens [either shake]\npour utiliser Queue de Fer !",
      "Gilt für einen Kampf eine spezielle\nSiegesbedingung, wird diese\nauf dem Bildschirm angezeigt.\n"
      "Erreiche das gesetzte Ziel!\nHalte [either shake],\num Eisenschweif einzusetzen!",
      "Alcune volte dovrai soddisfare\ndeterminate condizioni per vincere\nuna lotta. Metticela tutta![page]"
      "Tieni premuto [either shake]\nper usare Codacciaio.",
      "Cuando las condiciones de victoria\nsean distintas a las de un combate\nnormal, estas aparecerán en\n"
      "pantalla. ¡Intenta cumplir el objetivo!\nMantén [either shake] para usar\nCola Férrea."}},
    /* Shake Sprint */
    {"Hold [either shake] when playing\nChase, and you'll do a special\nkind of Dash called a Shake Sprint.[page]"
     "But be careful--it's hard to turn\nwhen you're going full speed!",
     {"おいかけっこの　勝負中に\n[either shake]を　おしつづけると\n特別速く　ダッシュできる。\nただし　曲がりにくいぞ！　注意しよう。",
      "Pendant la course, maintiens\n[either shake] pour rendre\nle sprint encore plus rapide ![page]"
      "Mais attention, il devient alors\ndifficile de négocier les virages !",
      "Wenn du während des Fangspiels\n[either shake] gedrückt hältst, legst\ndu einen rasend schnellen Sprint hin,\n"
      "aber büßt an Manövrierfähigkeit ein.",
      "Mentre giochi ad acchiapparello,\ntieni premuto [either shake] per fare\nuno sprint speciale. Ma attenzione,\n"
      "perché sarà difficile fare le curve!",
      "Mantén [either shake] mientras\njuegas al pilla pilla para dar un\nimpulso extra a tu Sprint. ¡Pero,\n"
      "cuidado, que será más difícil girar!"}},
    /* The portals */
    {"You'll have to shake more\nto open the portal. Next time,\npress [shake] by turns!",
     {"とびらを　開けるには　ふる\n速さも　大切だ。\n次は　[shake]を\nかわりばんこに　おしてみよう。",
      "L'ouverture de ce portail dépend\naussi de la vitesse à laquelle\ntu secoues. La prochaine fois,\n"
      "appuie tour à tour sur [shake] !",
      "Die Öffnung des Portals hängt auch\ndavon ab, wie schnell du schüttelst.\nDrücke nächstes Mal abwechselnd\n"
      "[shake]!",
      "Per aprire la porta, conta anche\nla velocità. La prossima volta,\npremi a turno [shake]!",
      "También es importante agitar bien\nrápido para abrir el portal.\n¡La próxima vez, pulsa\n"
      "[shake] por turnos!"}},
    {"You'll have to shake a little more\nto open the portal. Next time,\npress [shake] by turns!",
     {"とびらを　開けるには\nもうちょっとだけ　ふる　必要がある。\n次は　[shake]を\nかわりばんこに　おしてみよう。",
      "Il faut secouer encore un peu plus\npour ouvrir ce portail. La prochaine\nfois, appuie tour à tour\nsur [shake] !",
      "Du musst noch ein klein wenig mehr\nschütteln, um das Portal zu öffnen.\nDrücke nächstes Mal abwechselnd\n"
      "[shake]!",
      "Devi scuotere ancora un po' per\naprire la porta. La prossima volta,\npremi a turno [shake]!",
      "Hay que agitar un poquito más\npara abrir el portal. ¡La próxima\nvez, pulsa [shake] por turnos!"}},
    {"Press [shake] by turns to charge!",
     {"[shake]を　かわりばんこに　おして　パワーをためよう！", "Appuie tour à tour sur [shake] pour charger !",
      "Drücke abwechselnd [shake] zum Aufladen!", "Premi a turno [shake] per caricare!",
      "¡Pulsa [shake] por turnos para cargar!"}},
    /* Photos: with the mouse, the right stick, the touch screen */
    {"Press [-] to take Photos.\nThere are two ways to do this.[page]You can simply press [-] to take\n"
     "a Photo of the current screen.[page]You can also hold [B] to look\naround with the mouse, and then\n"
     "press [-] to take a Photo.\nIf you see something you like,\ntry taking a Photo of it!",
     {"[-]ボタンを　おすと\n写真が　とれる。\n写真には\n2種類の　とりかたがあるぞ。[page]ひとつは\n今　映っている　画面を\n"
      "そのまま　[-]ボタンを\nおして　とる　やりかた。[page]もう　ひとつは\n[B]ボタンを　おしたまま\nマウスで　見回して\n"
      "[-]ボタンを　おして\n写真を　とる方法。\n気になる　場所が　あったら\n写真を　とってみよう！",
      "En appuyant sur [-], tu peux\nprendre une photo.\nIl existe deux façons de procéder.[page]La première est simplement\n"
      "d'appuyer sur [-] pour prendre\nl'écran tel qu'il s'affiche.[page]Tu peux aussi maintenir [B] pour\n"
      "regarder autour de toi avec la\nsouris, puis appuyer sur [-] pour\nprendre la photo.\n"
      "Si un lieu te plaît particulièrement,\nprends-le en photo !",
      "Um ein Foto zu schießen, musst du\n[-] drücken. Es gibt zwei\nAufnahmemöglichkeiten.[page]"
      "Du kannst einfach [-] drücken, um\ndas aktuelle Spielgeschehen\nzu fotografieren.[page]"
      "Oder du hältst [B] gedrückt, siehst\ndich mit der Maus um und drückst\ndann [-], um ein Foto zu schießen.\n"
      "Wenn du ein interessantes Motiv\nentdeckst, greif zur Kamera!",
      "Per scattare una foto, premi [-].\nPuoi farne di due tipi.[page]Puoi scattare semplicemente una\n"
      "foto dell'immagine sullo schermo\npremendo [-].[page]Oppure puoi tenere premuto [B] per\n"
      "guardarti in giro con il mouse e\npoi premere [-].\nPotrai così immortalare i luoghi e\n"
      "le scene che più ti incuriosiscono!",
      "Para hacer fotos, pulsa [-].\nHay dos métodos diferentes.[page]El primero consiste en pulsar [-]\n"
      "para hacer una foto de lo que se\nesté viendo en la pantalla.[page]También puedes mantener [B] para\n"
      "mirar a tu alrededor con el ratón\ny pulsar [-] para hacer la foto.\n¡Prueba a hacer fotos de todo\n"
      "lo que te guste!"}},
    {"Press [-] to take Photos.\nThere are two ways to do this.[page]You can simply press [-] to take\n"
     "a Photo of the current screen.[page]You can also hold [B] to look\naround with the right stick, and\n"
     "then press [-] to take a Photo.\nIf you see something you like,\ntry taking a Photo of it!",
     {"[-]ボタンを　おすと\n写真が　とれる。\n写真には\n2種類の　とりかたがあるぞ。[page]ひとつは\n今　映っている　画面を\n"
      "そのまま　[-]ボタンを\nおして　とる　やりかた。[page]もう　ひとつは\n[B]ボタンを　おしたまま\n右スティックで　見回して\n"
      "[-]ボタンを　おして\n写真を　とる方法。\n気になる　場所が　あったら\n写真を　とってみよう！",
      "En appuyant sur [-], tu peux\nprendre une photo.\nIl existe deux façons de procéder.[page]La première est simplement\n"
      "d'appuyer sur [-] pour prendre\nl'écran tel qu'il s'affiche.[page]Tu peux aussi maintenir [B] pour\n"
      "regarder autour de toi avec le\nstick droit, puis appuyer sur [-]\npour prendre la photo.\n"
      "Si un lieu te plaît particulièrement,\nprends-le en photo !",
      "Um ein Foto zu schießen, musst du\n[-] drücken. Es gibt zwei\nAufnahmemöglichkeiten.[page]"
      "Du kannst einfach [-] drücken, um\ndas aktuelle Spielgeschehen\nzu fotografieren.[page]"
      "Oder du hältst [B] gedrückt, siehst\ndich mit dem rechten Stick um und\ndrückst dann [-], um ein Foto\n"
      "zu schießen. Wenn du ein interessantes\nMotiv entdeckst, greif zur Kamera!",
      "Per scattare una foto, premi [-].\nPuoi farne di due tipi.[page]Puoi scattare semplicemente una\n"
      "foto dell'immagine sullo schermo\npremendo [-].[page]Oppure puoi tenere premuto [B] per\n"
      "guardarti in giro con lo stick destro\ne poi premere [-].\nPotrai così immortalare i luoghi e\n"
      "le scene che più ti incuriosiscono!",
      "Para hacer fotos, pulsa [-].\nHay dos métodos diferentes.[page]El primero consiste en pulsar [-]\n"
      "para hacer una foto de lo que se\nesté viendo en la pantalla.[page]También puedes mantener [B] para\n"
      "mirar a tu alrededor con el stick\nderecho y pulsar [-] para hacer\nla foto. ¡Prueba a hacer fotos\n"
      "de todo lo que te guste!"}},
    {"Press [-] to take Photos.\nThere are two ways to do this.[page]You can simply press [-] to take\n"
     "a Photo of the current screen.[page]You can also hold [B] and drag\non the screen to look around, then\n"
     "press [-] to take a Photo.\nIf you see something you like,\ntry taking a Photo of it!",
     {"[-]ボタンを　おすと\n写真が　とれる。\n写真には\n2種類の　とりかたがあるぞ。[page]ひとつは\n今　映っている　画面を\n"
      "そのまま　[-]ボタンを\nおして　とる　やりかた。[page]もう　ひとつは\n[B]ボタンを　おしたまま\n画面を　なぞって　見回して\n"
      "[-]ボタンを　おして\n写真を　とる方法。\n気になる　場所が　あったら\n写真を　とってみよう！",
      "En appuyant sur [-], tu peux\nprendre une photo.\nIl existe deux façons de procéder.[page]La première est simplement\n"
      "d'appuyer sur [-] pour prendre\nl'écran tel qu'il s'affiche.[page]Tu peux aussi maintenir [B] et faire\n"
      "glisser ton doigt sur l'écran pour\nregarder autour de toi, puis appuyer\nsur [-] pour prendre la photo.\n"
      "Si un lieu te plaît particulièrement,\nprends-le en photo !",
      "Um ein Foto zu schießen, musst du\n[-] drücken. Es gibt zwei\nAufnahmemöglichkeiten.[page]"
      "Du kannst einfach [-] drücken, um\ndas aktuelle Spielgeschehen\nzu fotografieren.[page]"
      "Oder du hältst [B] gedrückt und\nwischst über den Bildschirm, um dich\numzusehen, und drückst dann [-].\n"
      "Wenn du ein interessantes Motiv\nentdeckst, greif zur Kamera!",
      "Per scattare una foto, premi [-].\nPuoi farne di due tipi.[page]Puoi scattare semplicemente una\n"
      "foto dell'immagine sullo schermo\npremendo [-].[page]Oppure puoi tenere premuto [B] e\n"
      "trascinare il dito sullo schermo per\nguardarti in giro, poi premere [-].\n"
      "Potrai così immortalare i luoghi e\nle scene che più ti incuriosiscono!",
      "Para hacer fotos, pulsa [-].\nHay dos métodos diferentes.[page]El primero consiste en pulsar [-]\n"
      "para hacer una foto de lo que se\nesté viendo en la pantalla.[page]También puedes mantener [B] y\n"
      "deslizar el dedo por la pantalla\npara mirar y pulsar [-] para\nhacer la foto. ¡Prueba a hacer\n"
      "fotos de todo lo que te guste!"}},
    /* Moving about, the first lesson */
    {"Go up to Piplup, and\npress [2] to talk to him.\nMove with [move].",
     {"ポッチャマに　近づいて\n[2]ボタンで　話しかけてみよう。\n[move]で　移動だ。",
      "Approche-toi de Tiplouf et appuie\nsur [2] pour lui parler.\nPour bouger, utilise [move].",
      "Geh zu Plinfa und sprich ihn mit [2]\nan! Bewege dich mit [move].",
      "Avvicinati a Piplup e premi [2] per\nparlare con lui.\nPer spostarti, usa [move].",
      "Acércate a Piplup y pulsa [2]\npara hablar con él.\nMuévete con [move]."}},
    {"Go up to Piplup, and\npress [2] to talk to him.\nMove with the left stick.",
     {"ポッチャマに　近づいて\n[2]ボタンで　話しかけてみよう。\n左スティックで　移動だ。",
      "Approche-toi de Tiplouf et appuie\nsur [2] pour lui parler.\nPour bouger, utilise le stick gauche.",
      "Geh zu Plinfa und sprich ihn mit [2]\nan! Bewege dich mit dem linken Stick.",
      "Avvicinati a Piplup e premi [2] per\nparlare con lui.\nPer spostarti, usa lo stick sinistro.",
      "Acércate a Piplup y pulsa [2]\npara hablar con él.\nMuévete con el stick izquierdo."}},
    {"Go up to Piplup, and\npress [2] to talk to him.\nMove with the stick.",
     {"ポッチャマに　近づいて\n[2]ボタンで　話しかけてみよう。\nスティックで　移動だ。",
      "Approche-toi de Tiplouf et appuie\nsur [2] pour lui parler.\nPour bouger, utilise le stick.",
      "Geh zu Plinfa und sprich ihn mit [2]\nan! Bewege dich mit dem Stick.",
      "Avvicinati a Piplup e premi [2] per\nparlare con lui.\nPer spostarti, usa lo stick.",
      "Acércate a Piplup y pulsa [2]\npara hablar con él.\nMuévete con el stick."}},
    /* The title screen's Options */
    {"Change the rumble setting\nof the controller.",
     {"コントローラーの　しんどうを\nへんこうします。", "Activer la fonction vibration\nde la manette ?",
      "Schaltet die Rumble-Funktion des\nControllers ein oder aus.", "Regola la funzione rumble\ndel controller.",
      "¿Quieres activar la función de\nvibración del mando?"}},
    /* Setting up: the window and dialog that ask for the disc image
     * (import_win32.c, window_android.c) and what's wrong with one
     * (disc_verify.c), in the system's language. The game is still in
     * English then, so its Options book's words are left so. */
    {"That disc image is another game (%.6s), not " GAME_FULL_NAME " (USA, " GAME_ID ").",
     {"このディスクイメージは別のゲーム (%.6s) です。必要なのは " GAME_FULL_NAME " (北米版、" GAME_ID ") です。",
      "Cette image disque est celle d'un autre jeu (%.6s), pas de " GAME_FULL_NAME " (USA, " GAME_ID ").",
      "Dieses Disc-Abbild ist ein anderes Spiel (%.6s), nicht " GAME_FULL_NAME " (USA, " GAME_ID ").",
      "Questa immagine disco è di un altro gioco (%.6s), non di " GAME_FULL_NAME " (USA, " GAME_ID ").",
      "Esta imagen de disco es de otro juego (%.6s), no de " GAME_FULL_NAME " (EE. UU., " GAME_ID ")."}},
    {"That's %s of " GAME_NAME " (%.6s). The game runs from the USA release, " GAME_ID ": choose that one first.",
     {"これは%sの " GAME_NAME " (%.6s) です。ゲームの起動には北米版 (" GAME_ID ") が必要です。先に北米版を選んでください。",
      "C'est %s de " GAME_NAME " (%.6s). Le jeu fonctionne avec la version américaine, " GAME_ID
      " : choisissez d'abord celle-ci.",
      "Das ist %s von " GAME_NAME " (%.6s). Das Spiel läuft mit der US-Version, " GAME_ID ": Wähle zuerst diese aus.",
      "Questa è %s di " GAME_NAME " (%.6s). Il gioco funziona con la versione americana, " GAME_ID
      ": scegli prima quella.",
      "Esta es %s de " GAME_NAME " (%.6s). El juego funciona con la versión estadounidense, " GAME_ID
      ": elige primero esa."}},
    {" This disc can then add its languages, with Language pack in Options.",
     {"そのあと、Options の「Language pack」で、このディスクの言語を追加できます。",
      " Ce disque pourra ensuite ajouter ses langues, avec « Language pack » dans Options.",
      " Danach kann diese Disc ihre Sprachen hinzufügen, mit „Language pack“ in Options.",
      " Questo disco potrà poi aggiungere le sue lingue, con \"Language pack\" in Options.",
      " Después, este disco podrá añadir sus idiomas, con «Language pack» en Options."}},
    {"the European release", {"ヨーロッパ版", "la version européenne", "die europäische Version", "la versione europea",
                              "la versión europea"}},
    {"the Japanese release", {"日本版", "la version japonaise", "die japanische Version", "la versione giapponese",
                              "la versión japonesa"}},
    {"the Korean release", {"韓国版", "la version coréenne", "die koreanische Version", "la versione coreana",
                            "la versión coreana"}},
    {"the Taiwanese release", {"台湾版", "la version taïwanaise", "die taiwanische Version", "la versione taiwanese",
                               "la versión taiwanesa"}},
    {"another region's release", {"別の地域版", "la version d'une autre région", "die Version einer anderen Region",
                                  "la versione di un'altra regione", "la versión de otra región"}},
    {"That's revision %d of " GAME_NAME " (USA). This needs the first release, revision 0.",
     {"これは " GAME_NAME " (北米版) のリビジョン %d です。必要なのは最初の版、リビジョン 0 です。",
      "C'est la révision %d de " GAME_NAME " (USA). Il faut la première version, la révision 0.",
      "Das ist Revision %d von " GAME_NAME " (USA). Benötigt wird die erste Version, Revision 0.",
      "Questa è la revisione %d di " GAME_NAME " (USA). Serve la prima versione, la revisione 0.",
      "Esta es la revisión %d de " GAME_NAME " (EE. UU.). Hace falta la primera versión, la revisión 0."}},
    {"That file couldn't be read as a disc image. Choose a disc image of " GAME_NAME " (USA): an ISO, RVZ, WBFS or the "
     "like.",
     {"このファイルはディスクイメージとして読み込めませんでした。" GAME_NAME " (北米版) のディスクイメージ (ISO、RVZ、WBFS など) を選んでください。",
      "Ce fichier n'a pas pu être lu comme une image disque. Choisissez une image disque de " GAME_NAME
      " (USA) : ISO, RVZ, WBFS ou autre.",
      "Diese Datei konnte nicht als Disc-Abbild gelesen werden. Wähle ein Disc-Abbild von " GAME_NAME
      " (USA): ISO, RVZ, WBFS oder Ähnliches.",
      "Impossibile leggere il file come immagine disco. Scegli un'immagine disco di " GAME_NAME
      " (USA): ISO, RVZ, WBFS o simili.",
      "No se pudo leer el archivo como imagen de disco. Elige una imagen de disco de " GAME_NAME
      " (EE. UU.): ISO, RVZ, WBFS o similar."}},
    {"That disc image's game code isn't the original's: it has been patched or modded, and this can't run it. Use an "
     "unmodified copy of your disc.",
     {"このディスクイメージのゲームプログラムは、パッチや改造で元のものから変更されているため、起動できません。変更していないディスクのコピーを使ってください。",
      "Le code du jeu de cette image disque n'est pas celui d'origine : il a été modifié et ne peut pas fonctionner ici. "
      "Utilisez une copie non modifiée de votre disque.",
      "Der Spielcode dieses Disc-Abbilds ist nicht das Original: Er wurde gepatcht oder verändert und läuft hier nicht. "
      "Verwende eine unveränderte Kopie deiner Disc.",
      "Il codice di gioco di questa immagine disco non è quello originale: è stato modificato e non può funzionare qui. "
      "Usa una copia non modificata del tuo disco.",
      "El código del juego de esta imagen de disco no es el original: se ha modificado y no puede funcionar aquí. Usa una "
      "copia sin modificar de tu disco."}},
    {"That disc image is an NKit ISO (.nkit.iso), which this can't read. Turn it back into a whole disc image first "
     "(NKit's Recover to ISO), or use an .rvz, .iso or .wbfs file.",
     {"このディスクイメージは NKit ISO (.nkit.iso) のため、読み込めません。先に NKit の「Recover to ISO」で完全なディスクイメージに戻すか、.rvz、.iso、.wbfs のファイルを使ってください。",
      "Cette image disque est un ISO NKit (.nkit.iso), qui ne peut pas être lu ici. Reconvertissez-le d'abord en image "
      "complète (Recover to ISO dans NKit), ou utilisez un fichier .rvz, .iso ou .wbfs.",
      "Dieses Disc-Abbild ist eine NKit-ISO (.nkit.iso), die hier nicht gelesen werden kann. Wandle sie zuerst in ein "
      "vollständiges Abbild um (Recover to ISO in NKit) oder verwende eine .rvz-, .iso- oder .wbfs-Datei.",
      "Questa immagine disco è una ISO NKit (.nkit.iso), che qui non può essere letta. Riconvertila prima in un'immagine "
      "completa (Recover to ISO di NKit), oppure usa un file .rvz, .iso o .wbfs.",
      "Esta imagen de disco es una ISO de NKit (.nkit.iso), que aquí no se puede leer. Conviértela antes en una imagen "
      "completa (Recover to ISO de NKit) o usa un archivo .rvz, .iso o .wbfs."}},
    {"That disc image is incomplete: it has %llu of its %llu MB, so it was only partly copied or downloaded. Copy the "
     "whole file again.",
     {"このディスクイメージは不完全です。%llu MB しかありません (全体は %llu MB)。コピーかダウンロードが途中で終わっています。もう一度ファイル全体をコピーしてください。",
      "Cette image disque est incomplète : elle fait %llu Mo sur %llu Mo. La copie ou le téléchargement s'est arrêté en "
      "cours de route. Copiez de nouveau le fichier entier.",
      "Dieses Disc-Abbild ist unvollständig: Es hat %llu von %llu MB, wurde also nur teilweise kopiert oder "
      "heruntergeladen. Kopiere die ganze Datei noch einmal.",
      "Questa immagine disco è incompleta: ha %llu MB su %llu, quindi è stata copiata o scaricata solo in parte. Copia di "
      "nuovo l'intero file.",
      "Esta imagen de disco está incompleta: tiene %llu de %llu MB, así que solo se copió o descargó en parte. Copia otra "
      "vez el archivo entero."}},
    {GAME_NAME " isn't set up yet. Choose your copy of the game, a disc image of " GAME_FULL_NAME
     " (USA): an ISO, RVZ, WBFS or the like.",
     {GAME_NAME " はまだ準備ができていません。お持ちのゲームのコピー、" GAME_FULL_NAME " (北米版) のディスクイメージ (ISO、RVZ、WBFS など) を選んでください。",
      GAME_NAME " n'est pas encore installé. Choisissez votre copie du jeu, une image disque de " GAME_FULL_NAME
      " (USA) : ISO, RVZ, WBFS ou autre.",
      GAME_NAME " ist noch nicht eingerichtet. Wähle deine Kopie des Spiels, ein Disc-Abbild von " GAME_FULL_NAME
      " (USA): ISO, RVZ, WBFS oder Ähnliches.",
      GAME_NAME " non è ancora configurato. Scegli la tua copia del gioco, un'immagine disco di " GAME_FULL_NAME
      " (USA): ISO, RVZ, WBFS o simili.",
      GAME_NAME " aún no está configurado. Elige tu copia del juego, una imagen de disco de " GAME_FULL_NAME
      " (EE. UU.): ISO, RVZ, WBFS o similar."}},
    {"Choose your copy of the game, a disc image of " GAME_FULL_NAME " (USA): an ISO, RVZ, WBFS or the like.",
     {"お持ちのゲームのコピー、" GAME_FULL_NAME " (北米版) のディスクイメージ (ISO、RVZ、WBFS など) を選んでください。",
      "Choisissez votre copie du jeu, une image disque de " GAME_FULL_NAME " (USA) : ISO, RVZ, WBFS ou autre.",
      "Wähle deine Kopie des Spiels, ein Disc-Abbild von " GAME_FULL_NAME " (USA): ISO, RVZ, WBFS oder Ähnliches.",
      "Scegli la tua copia del gioco, un'immagine disco di " GAME_FULL_NAME " (USA): ISO, RVZ, WBFS o simili.",
      "Elige tu copia del juego, una imagen de disco de " GAME_FULL_NAME " (EE. UU.): ISO, RVZ, WBFS o similar."}},
    {"Choose your copy of " GAME_NAME, {GAME_NAME " のコピーを選んでください", "Choisissez votre copie de " GAME_NAME,
                                        "Wähle deine Kopie von " GAME_NAME, "Scegli la tua copia di " GAME_NAME,
                                        "Elige tu copia de " GAME_NAME}},
    {"Choose game file...", {"ゲームファイルを選ぶ...", "Choisir le fichier...", "Spieldatei wählen...", "Scegli il file...",
                             "Elegir archivo..."}},
    {"Choose disc image", {"ディスクイメージを選ぶ", "Choisir l'image disque", "Disc-Abbild wählen", "Scegli immagine disco",
                           "Elegir imagen de disco"}},
    {"Quit", {"終了", "Quitter", "Beenden", "Esci", "Salir"}},
    {"Checking your disc image...",
     {"ディスクイメージを確認しています...", "Vérification de l'image disque...", "Disc-Abbild wird geprüft...",
      "Controllo dell'immagine disco...", "Comprobando la imagen de disco..."}},
    {"This takes up to a minute.", {"1分ほどかかることがあります。", "Cela prend jusqu'à une minute.", "Das dauert bis zu einer Minute.",
                                    "Ci vuole al massimo un minuto.", "Tarda como mucho un minuto."}},
    {"Setting the game up from your disc image...",
     {"ディスクイメージからゲームを準備しています...", "Installation du jeu depuis l'image disque...",
      "Das Spiel wird aus dem Disc-Abbild eingerichtet...", "Configurazione del gioco dall'immagine disco...",
      "Configurando el juego desde la imagen de disco..."}},
    {"This takes a minute or two.", {"1、2分かかります。", "Cela prend une minute ou deux.", "Das dauert ein bis zwei Minuten.",
                                     "Ci vogliono uno o due minuti.", "Tarda uno o dos minutos."}},
    {"This disc image isn't an exact copy of the original disc.\n\nWBFS and scrubbed copies leave out the disc's padding, "
     "and those play normally. A modded or damaged copy may not.\n\nUse it anyway?",
     {"このディスクイメージは、元のディスクの完全なコピーではありません。\n\nWBFS など、ディスクの空き領域を省いたコピーは普通に遊べます。改造されたコピーや壊れたコピーは、正しく動かないことがあります。\n\nこのまま使いますか？",
      "Cette image disque n'est pas une copie exacte du disque d'origine.\n\nLes copies WBFS ou allégées omettent le "
      "remplissage du disque et fonctionnent normalement. Une copie modifiée ou endommagée peut ne pas fonctionner.\n\n"
      "L'utiliser quand même ?",
      "Dieses Disc-Abbild ist keine exakte Kopie der Original-Disc.\n\nWBFS- und verkleinerte Kopien lassen die Fülldaten "
      "der Disc weg und laufen normal. Eine veränderte oder beschädigte Kopie läuft vielleicht nicht.\n\nTrotzdem "
      "verwenden?",
      "Questa immagine disco non è una copia esatta del disco originale.\n\nLe copie WBFS o ridotte omettono i dati di "
      "riempimento del disco e funzionano normalmente. Una copia modificata o danneggiata potrebbe non funzionare.\n\n"
      "Usarla comunque?",
      "Esta imagen de disco no es una copia exacta del disco original.\n\nLas copias WBFS o reducidas omiten el relleno del "
      "disco y funcionan con normalidad. Una copia modificada o dañada puede que no.\n\n¿Usarla de todos modos?"}},
    {"Couldn't start tools\\dtk.exe, which reads disc images: it should be in the tools folder beside the program.",
     {"ディスクイメージを読み込む tools\\dtk.exe を起動できませんでした。プログラムと同じ場所の tools フォルダーに必要です。",
      "Impossible de lancer tools\\dtk.exe, qui lit les images disque : il doit se trouver dans le dossier tools à côté du "
      "programme.",
      "tools\\dtk.exe, das Disc-Abbilder liest, konnte nicht gestartet werden: Es sollte im Ordner tools neben dem Programm "
      "liegen.",
      "Impossibile avviare tools\\dtk.exe, che legge le immagini disco: dovrebbe trovarsi nella cartella tools accanto al "
      "programma.",
      "No se pudo iniciar tools\\dtk.exe, que lee las imágenes de disco: debería estar en la carpeta tools junto al "
      "programa."}},
    {"The disc image's game code couldn't be read. Is the file complete?",
     {"ディスクイメージのゲームプログラムを読み込めませんでした。ファイルは完全ですか？",
      "Le code du jeu de l'image disque n'a pas pu être lu. Le fichier est-il complet ?",
      "Der Spielcode des Disc-Abbilds konnte nicht gelesen werden. Ist die Datei vollständig?",
      "Impossibile leggere il codice di gioco dell'immagine disco. Il file è completo?",
      "No se pudo leer el código del juego de la imagen de disco. ¿Está completo el archivo?"}},
    {"The disc image was read, but main.dol couldn't be copied. Is the folder read-only?",
     {"ディスクイメージは読み込めましたが、main.dol をコピーできませんでした。フォルダーが読み取り専用になっていませんか？",
      "L'image disque a été lue, mais main.dol n'a pas pu être copié. Le dossier est-il en lecture seule ?",
      "Das Disc-Abbild wurde gelesen, aber main.dol konnte nicht kopiert werden. Ist der Ordner schreibgeschützt?",
      "L'immagine disco è stata letta, ma non è stato possibile copiare main.dol. La cartella è in sola lettura?",
      "La imagen de disco se leyó, pero no se pudo copiar main.dol. ¿Es la carpeta de solo lectura?"}},
    {"That file isn't a disc image this can read%s%s.",
     {"このファイルは、読み込めるディスクイメージではありません%s%s。", "Ce fichier n'est pas une image disque lisible ici%s%s.",
      "Diese Datei ist kein Disc-Abbild, das hier gelesen werden kann%s%s.",
      "Questo file non è un'immagine disco leggibile qui%s%s.",
      "Este archivo no es una imagen de disco que se pueda leer aquí%s%s."}},
    {"The disc image's game data couldn't be read%s%s.",
     {"ディスクイメージのゲームデータを読み込めませんでした%s%s。", "Les données du jeu de l'image disque n'ont pas pu être lues%s%s.",
      "Die Spieldaten des Disc-Abbilds konnten nicht gelesen werden%s%s.",
      "Impossibile leggere i dati di gioco dell'immagine disco%s%s.",
      "No se pudieron leer los datos del juego de la imagen de disco%s%s."}},
    {"Choose your disc image of " GAME_FULL_NAME " (USA).",
     {GAME_FULL_NAME " (北米版) のディスクイメージを選んでください。", "Choisissez votre image disque de " GAME_FULL_NAME " (USA).",
      "Wähle dein Disc-Abbild von " GAME_FULL_NAME " (USA).", "Scegli la tua immagine disco di " GAME_FULL_NAME " (USA).",
      "Elige tu imagen de disco de " GAME_FULL_NAME " (EE. UU.)."}},
    {GAME_NAME " plays from your own copy of the game: a disc image of " GAME_FULL_NAME " (USA), such as an .rvz, .iso or "
     ".wbfs file. Choose it on this device.",
     {GAME_NAME " は、お持ちのゲームのコピーで遊びます。" GAME_FULL_NAME " (北米版) のディスクイメージ (.rvz、.iso、.wbfs など) を、この端末から選んでください。",
      GAME_NAME " utilise votre propre copie du jeu : une image disque de " GAME_FULL_NAME " (USA), par exemple un fichier "
      ".rvz, .iso ou .wbfs. Choisissez-la sur cet appareil.",
      GAME_NAME " läuft mit deiner eigenen Kopie des Spiels: einem Disc-Abbild von " GAME_FULL_NAME " (USA), zum Beispiel "
      "einer .rvz-, .iso- oder .wbfs-Datei. Wähle es auf diesem Gerät aus.",
      GAME_NAME " usa la tua copia del gioco: un'immagine disco di " GAME_FULL_NAME " (USA), per esempio un file .rvz, .iso "
      "o .wbfs. Sceglila su questo dispositivo.",
      GAME_NAME " usa tu propia copia del juego: una imagen de disco de " GAME_FULL_NAME " (EE. UU.), por ejemplo un "
      "archivo .rvz, .iso o .wbfs. Elígela en este dispositivo."}},
};
#define ROWS ((int)(sizeof(kRows) / sizeof(kRows[0])))

const char* tr(const char* english) { return tr_in(g_tr_language, english); }

int g_system_language = -1;

int tr_language_of(const char* code) {
    static const char* const kCodes[] = {"en", "ja", "fr", "de", "it", "es"};
    int i;
    for (i = 1; code && i < 6; i++) {
        if (!strncmp(code, kCodes[i], 2)) return i;
    }
    return 0;
}

const char* tr_in(int language, const char* english) {
    int lang = language - 1, i;
    if (!english || lang < 0 || lang >= 5) return english;
    for (i = 0; i < ROWS; i++) {
        if (!strcmp(kRows[i].en, english)) return kRows[i].t[lang] ? kRows[i].t[lang] : english;
    }
    return english;
}

uint32_t tr_next(const char** s) {
    const uint8_t* p = (const uint8_t*)*s;
    uint32_t c = p[0];
    int n = c >= 0xF0 && c < 0xF5 ? 3 : c >= 0xE0 ? 2 : c >= 0xC2 ? 1 : 0, i;
    if (!c) return 0;
    if (c >= 0xF5) n = 0;
    for (i = 1; i <= n; i++) {
        if ((p[i] & 0xC0) != 0x80) {
            n = 0; /* not UTF-8: Latin-1 */
            break;
        }
    }
    if (n) c &= 0x3F >> n;
    for (i = 1; i <= n; i++) c = c << 6 | (p[i] & 0x3F);
    *s += 1 + n;
    return c;
}

int tr_put(uint32_t ch, char* out) {
    if (ch < 0x80) {
        out[0] = (char)ch;
        return 1;
    }
    if (ch < 0x800) {
        out[0] = (char)(0xC0 | ch >> 6);
        out[1] = (char)(0x80 | (ch & 0x3F));
        return 2;
    }
    if (ch < 0x10000) {
        out[0] = (char)(0xE0 | ch >> 12);
        out[1] = (char)(0x80 | (ch >> 6 & 0x3F));
        out[2] = (char)(0x80 | (ch & 0x3F));
        return 3;
    }
    out[0] = (char)(0xF0 | ch >> 18);
    out[1] = (char)(0x80 | (ch >> 12 & 0x3F));
    out[2] = (char)(0x80 | (ch >> 6 & 0x3F));
    out[3] = (char)(0x80 | (ch & 0x3F));
    return 4;
}
