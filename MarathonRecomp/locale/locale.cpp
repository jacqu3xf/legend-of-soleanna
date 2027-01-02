#include <user/config.h>
#include <locale/locale.h>

/*
    !!!!!!!!!!!!!!!!!!!!!!!!!!!!!! LOCALISATION NOTES !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!

    - Ensure brand names are always presented on the same line.

      Correct:
      This is a string that contains a brand name like
      Xbox 360, which is one of the two consoles to have a port of
      SONIC THE HEDGEHOG.

      Incorrect:
      This is a string that contains a brand name like Xbox
      360, which is one of the two consoles to have a port of SONIC THE
      HEDGEHOG.

    - Ensure your locale is added in the correct order following the language enum.

      Correct:
      {
          { ELanguage::English,  "Example" },
          { ELanguage::Japanese, "Example" },
          { ELanguage::German,   "Example" },
          { ELanguage::French,   "Example" },
          { ELanguage::Spanish,  "Example" },
          { ELanguage::Italian,  "Example" }
      }

      Incorrect:
      {
          { ELanguage::English,  "Example" },
          { ELanguage::French,   "Example" },
          { ELanguage::Spanish,  "Example" },
          { ELanguage::German,   "Example" },
          { ELanguage::Italian,  "Example" },
          { ELanguage::Japanese, "Example" }
      }

    !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
*/

std::unordered_map<std::string_view, std::unordered_map<ELanguage, std::string>> g_locale =
{
    {
        "Options_Header_Name",
        {
            { ELanguage::English,  "OPTIONS" },
            { ELanguage::Japanese, "OPTIONS" },
            { ELanguage::German,   "OPTIONEN" },
            { ELanguage::French,   "OPTIONS" },
            { ELanguage::Spanish,  "OPCIONES" },
            { ELanguage::Italian,  "OPZIONI" }
        }
    },
    {
        "Options_Category_System",
        {
            { ELanguage::English,  "System settings" },
            { ELanguage::Japanese, "システム設定" },
            { ELanguage::German,   "System-Einstellungen" },
            { ELanguage::French,   "Paramètres système" },
            { ELanguage::Spanish,  "Configuración del sistema" },
            { ELanguage::Italian,  "Impostazioni sistema" }
        }
    },
    {
        "Options_Desc_Category_System",
        {
            { ELanguage::English,  "Adjust system settings." },
            { ELanguage::Japanese, "システムの設定を変更します" },
            { ELanguage::German,   "Verändere System-Einstellungen." },
            { ELanguage::French,   "Modifier les paramètres système." },
            { ELanguage::Spanish,  "Ajustar la configuración del sistema." },
            { ELanguage::Italian,  "Modifica le impostazioni di sistema." }
        }
    },
    {
        "GameRoom_Name",
        {
            { ELanguage::English,  "GAME ROOM" },
            { ELanguage::Japanese, "GAME ROOM" },
            { ELanguage::German,   "GAME ROOM" },
            { ELanguage::French,   "GAME ROOM" },
            { ELanguage::Spanish,  "GAME ROOM" },
            { ELanguage::Italian,  "GAME ROOM" }
        }
    },
    {
        "GameRoom_Description",
        {
            { ELanguage::English, "Game Room: Change moves, the camera and more" },
            { ELanguage::Japanese, "ゲームルーム：アクションやカメラの変更" },
            { ELanguage::German, "Game Room: Ändere Aktionen, Kamera und mehr" },
            { ELanguage::French, "Game Room : Modifier les actions, la caméra et plus" },
            { ELanguage::Spanish, "Game Room: Cambia movimientos, cámara y más" },
            { ELanguage::Italian, "Game Room: Cambia mosse, telecamera e altro" }
        }
    },
    {
        "GameRoom_Category_Moves",
        {
            { ELanguage::English,  "Moves" },
            { ELanguage::Japanese, "アクション" },
            { ELanguage::German,   "Aktionen" },
            { ELanguage::French,   "Actions" },
            { ELanguage::Spanish,  "Movimientos" },
            { ELanguage::Italian,  "Mosse" }
        }
    },
    {
        "GameRoom_Desc_Category_Moves",
        {
            { ELanguage::English,  "How everyone moves and attacks." },
            { ELanguage::Japanese, "キャラクターのアクションを変更します" },
            { ELanguage::German,   "Ändere, wie sich die Charaktere bewegen und angreifen." },
            { ELanguage::French,   "Modifier les mouvements et les attaques des personnages." },
            { ELanguage::Spanish,  "Cambia cómo se mueven y atacan los personajes." },
            { ELanguage::Italian,  "Cambia come i personaggi si muovono e attaccano." }
        }
    },
    {
        "GameRoom_Category_Style",
        {
            { ELanguage::English,  "Camera and Tools" },
            { ELanguage::Japanese, "カメラとツール" },
            { ELanguage::German,   "Kamera und Werkzeuge" },
            { ELanguage::French,   "Caméra et outils" },
            { ELanguage::Spanish,  "Cámara y herramientas" },
            { ELanguage::Italian,  "Telecamera e strumenti" }
        }
    },
    {
        "GameRoom_Desc_Category_Style",
        {
            { ELanguage::English,  "Camera, text and helpers." },
            { ELanguage::Japanese, "カメラや字幕の設定" },
            { ELanguage::German,   "Kamera, Text und Helfer." },
            { ELanguage::French,   "Caméra, texte et aides." },
            { ELanguage::Spanish,  "Cámara, texto y ayudas." },
            { ELanguage::Italian,  "Telecamera, testo e aiuti." }
        }
    },
    {
        "GameRoom_Category_Credits",
        {
            { ELanguage::English,  "Credits" },
            { ELanguage::Japanese, "クレジット" },
            { ELanguage::German,   "Mitwirkende" },
            { ELanguage::French,   "Crédits" },
            { ELanguage::Spanish,  "Créditos" },
            { ELanguage::Italian,  "Riconoscimenti" }
        }
    },
    {
        "GameRoom_Desc_Category_Credits",
        {
            { ELanguage::English,  "Everyone who made this possible. Thank you!" },
            { ELanguage::Japanese, "スタッフクレジット" },
            { ELanguage::German,   "Alle, die das hier möglich gemacht haben. Danke!" },
            { ELanguage::French,   "Tous ceux qui ont rendu ce projet possible. Merci !" },
            { ELanguage::Spanish,  "Todos los que hicieron esto posible. ¡Gracias!" },
            { ELanguage::Italian,  "Tutti coloro che hanno reso possibile tutto questo. Grazie!" }
        }
    },
    {
        "Episode_BossAttack",
        {
            { ELanguage::English, "Fight every boss from the {} episode in a row" },
            { ELanguage::Japanese, "{}のボスと連続で戦う" },
            { ELanguage::German, "Kämpfe gegen alle Bosse von {} am Stück" },
            { ELanguage::French, "Affrontez tous les boss de {} à la suite" },
            { ELanguage::Spanish, "Lucha contra todos los jefes de {} seguidos" },
            { ELanguage::Italian, "Affronta tutti i boss di {} di fila" }
        }
    },
    {
        "Episode_Extras",
        {
            { ELanguage::English, "EXTRAS" },
            { ELanguage::Japanese, "EXTRAS" },
            { ELanguage::German, "EXTRAS" },
            { ELanguage::French, "EXTRAS" },
            { ELanguage::Spanish, "EXTRAS" },
            { ELanguage::Italian, "EXTRA" }
        }
    },
    {
        "Episode_Extras_Description",
        {
            { ELanguage::English, "Extras: Boss Attack and Team Attack Amigo" },
            { ELanguage::Japanese, "エクストラ：ボスアタックとチームアタック" },
            { ELanguage::German, "Extras: Boss Attack und Team Attack Amigo" },
            { ELanguage::French, "Extras : Boss Attack et Team Attack Amigo" },
            { ELanguage::Spanish, "Extras: Boss Attack y Team Attack Amigo" },
            { ELanguage::Italian, "Extra: Boss Attack e Team Attack Amigo" }
        }
    },
    {
        "Episode_Locked",
        {
            { ELanguage::English, "Finish this story first: {}" },
            { ELanguage::Japanese, "先にクリアするストーリー：{}" },
            { ELanguage::German, "Beende zuerst diese Story: {}" },
            { ELanguage::French, "Terminez d'abord cette histoire : {}" },
            { ELanguage::Spanish, "Termina antes esta historia: {}" },
            { ELanguage::Italian, "Finisci prima questa storia: {}" }
        }
    },
    {
        "Episode_Main",
        {
            { ELanguage::English, "MAIN STORY" },
            { ELanguage::Japanese, "MAIN STORY" },
            { ELanguage::German, "HAUPTSTORY" },
            { ELanguage::French, "HISTOIRE" },
            { ELanguage::Spanish, "HISTORIA" },
            { ELanguage::Italian, "STORIA" }
        }
    },
    {
        "Episode_Main_Description",
        {
            { ELanguage::English, "Main Story: Sonic, Shadow, Silver and the last episode" },
            { ELanguage::Japanese, "メインストーリー：ソニック、シャドウ、シルバー" },
            { ELanguage::German, "Hauptstory: Sonic, Shadow, Silver und die letzte Episode" },
            { ELanguage::French, "Histoire : Sonic, Shadow, Silver et le dernier épisode" },
            { ELanguage::Spanish, "Historia: Sonic, Shadow, Silver y el último episodio" },
            { ELanguage::Italian, "Storia: Sonic, Shadow, Silver e l'ultimo episodio" }
        }
    },
    {
        "Episode_News",
        {
            { ELanguage::English, "{}'s story is complete!\nYou unlocked:{}" },
            { ELanguage::Japanese, "{}のストーリーをクリア！\n遊べるようになりました：{}" },
            { ELanguage::German, "Die Story von {} ist geschafft!\nFreigeschaltet:{}" },
            { ELanguage::French, "L'histoire de {} est terminée !\nDébloqué :{}" },
            { ELanguage::Spanish, "¡Has terminado la historia de {}!\nDesbloqueado:{}" },
            { ELanguage::Italian, "La storia di {} è completa!\nSbloccato:{}" }
        }
    },
    {
        "Episode_PlayAs",
        {
            { ELanguage::English, "Play the {} episode" },
            { ELanguage::Japanese, "{}のエピソードをプレイ" },
            { ELanguage::German, "Spiele die Episode von {}" },
            { ELanguage::French, "Jouer l'épisode de {}" },
            { ELanguage::Spanish, "Juega el episodio de {}" },
            { ELanguage::Italian, "Gioca l'episodio di {}" }
        }
    },
    {
        "Episode_Side",
        {
            { ELanguage::English, "SIDE STORY" },
            { ELanguage::Japanese, "SIDE STORY" },
            { ELanguage::German, "NEBENSTORY" },
            { ELanguage::French, "HISTOIRES ANNEXES" },
            { ELanguage::Spanish, "HISTORIAS EXTRA" },
            { ELanguage::Italian, "STORIE EXTRA" }
        }
    },
    {
        "Episode_Side_Description",
        {
            { ELanguage::English, "Side Story: Episodes of their friends" },
            { ELanguage::Japanese, "サイドストーリー：仲間たちのエピソード" },
            { ELanguage::German, "Nebenstory: Die Episoden ihrer Freunde" },
            { ELanguage::French, "Histoires annexes : les épisodes de leurs amis" },
            { ELanguage::Spanish, "Historias extra: los episodios de sus amigos" },
            { ELanguage::Italian, "Storie extra: gli episodi dei loro amici" }
        }
    },
    {
        "Episode_TeamAttack",
        {
            { ELanguage::English, "A relay with Tails, Blaze and Omega" },
            { ELanguage::Japanese, "テイルス、ブレイズ、オメガのリレー" },
            { ELanguage::German, "Eine Staffel mit Tails, Blaze und Omega" },
            { ELanguage::French, "Un relais avec Tails, Blaze et Omega" },
            { ELanguage::Spanish, "Un relevo con Tails, Blaze y Omega" },
            { ELanguage::Italian, "Una staffetta con Tails, Blaze e Omega" }
        }
    },
    {
        "Episode_Title",
        {
            { ELanguage::English,  "EPISODE SELECT" },
            { ELanguage::Japanese, "EPISODE SELECT" },
            { ELanguage::German,   "EPISODENAUSWAHL" },
            { ELanguage::French,   "CHOIX D'ÉPISODE" },
            { ELanguage::Spanish,  "ELEGIR EPISODIO" },
            { ELanguage::Italian,  "SCEGLI EPISODIO" }
        }
    },
    {
        "MainMenu_Theater_Empty",
        {
            { ELanguage::English,  "Finish a story first.\nThen you can watch its scenes here." },
            { ELanguage::Japanese, "ストーリーをクリアすると、\nここでイベントを見られます。" },
            { ELanguage::German,   "Schließe zuerst eine Story ab.\nDann kannst du ihre Szenen hier ansehen." },
            { ELanguage::French,   "Terminez d'abord une histoire.\nVous pourrez ensuite revoir ses scènes ici." },
            { ELanguage::Spanish,  "Primero termina una historia.\nLuego podrás ver sus escenas aquí." },
            { ELanguage::Italian,  "Completa prima una storia.\nPoi potrai rivedere qui le sue scene." }
        }
    },
    {
        "MainMenu_Multiplayer_NotYet",
        {
            { ELanguage::English,  "Multiplayer isn't ready yet.\nWe're working on it!" },
            { ELanguage::Japanese, "マルチプレイヤーはまだ利用できません。\n現在制作中です！" },
            { ELanguage::German,   "Der Mehrspielermodus ist noch nicht fertig.\nWir arbeiten daran!" },
            { ELanguage::French,   "Le mode multijoueur n'est pas encore prêt.\nNous y travaillons !" },
            { ELanguage::Spanish,  "El modo multijugador aún no está listo.\n¡Estamos trabajando en ello!" },
            { ELanguage::Italian,  "La modalità multigiocatore non è ancora pronta.\nCi stiamo lavorando!" }
        }
    },
    {
        "Options_Category_Input",
        {
            { ELanguage::English,  "Input settings" },
            { ELanguage::Japanese, "入力設定" },
            { ELanguage::German,   "Eingabe-Einstellungen" },
            { ELanguage::French,   "Paramètres d'entrée" },
            { ELanguage::Spanish,  "Configuración de entrada" },
            { ELanguage::Italian,  "Impostazioni input" }
        }
    },
    {
        "Options_Desc_Category_Input",
        {
            { ELanguage::English,  "Adjust input settings." },
            { ELanguage::Japanese, "入力の設定を変更します" },
            { ELanguage::German,   "Verändere Eingabe-Einstellungen." },
            { ELanguage::French,   "Modifier les paramètres d'entrée." },
            { ELanguage::Spanish,  "Ajustar la configuración de entrada." },
            { ELanguage::Italian,  "Modifica le impostazioni input." }
        }
    },
    {
        "Options_Category_Audio",
        {
            { ELanguage::English,  "Audio settings" },
            { ELanguage::Japanese, "オーディオ設定" },
            { ELanguage::German,   "Audio-Einstellungen" },
            { ELanguage::French,   "Paramètres audio" },
            { ELanguage::Spanish,  "Configuración de audio" },
            { ELanguage::Italian,  "Impostazioni audio" }
        }
    },
    {
        "Options_Desc_Category_Audio",
        {
            { ELanguage::English,  "Adjust audio settings." },
            { ELanguage::Japanese, "オーディオの設定を変更します" },
            { ELanguage::German,   "Verändere Audio-Einstellungen." },
            { ELanguage::French,   "Modifier les paramètres audio." },
            { ELanguage::Spanish,  "Ajustar la configuración de audio." },
            { ELanguage::Italian,  "Modifica le impostazioni audio." }
        }
    },
    {
        "Options_Category_Video",
        {
            { ELanguage::English,  "Video settings" },
            { ELanguage::Japanese, "ビデオ設定" },
            { ELanguage::German,   "Video-Einstellungen" },
            { ELanguage::French,   "Paramètres vidéo" },
            { ELanguage::Spanish,  "Configuración de vídeo" },
            { ELanguage::Italian,  "Impostazioni video" }
        }
    },
    {
        "Options_Desc_Category_Video",
        {
            { ELanguage::English,  "Adjust video settings." },
            { ELanguage::Japanese, "ビデオの設定を変更します" },
            { ELanguage::German,   "Verändere Video-Einstellungen." },
            { ELanguage::French,   "Modifier les paramètres vidéo." },
            { ELanguage::Spanish,  "Ajustar la configuración de vídeo." },
            { ELanguage::Italian,  "Modifica le impostazioni video." }
        }
    },
    {
        "Options_Category_Debug",
        {
            { ELanguage::English,  "Debug settings" },
            { ELanguage::Japanese, "デバッグ設定" },
            { ELanguage::German,   "Debug-Einstellungen" },
            { ELanguage::French,   "Paramètres de débogage" },
            { ELanguage::Spanish,  "Configuración de depuración" },
            { ELanguage::Italian,  "Impostazioni debug" }
        }
    },
    {
        "Options_Desc_Category_Debug",
        {
            { ELanguage::English,  "Adjust debug settings." },
            { ELanguage::Japanese, "デバッグの設定を変更します" },
            { ELanguage::German,   "Verändere Debug-Einstellungen." },
            { ELanguage::French,   "Modifier les paramètres de débogage." },
            { ELanguage::Spanish,  "Ajustar la configuración de depuración." },
            { ELanguage::Italian,  "Modifica le impostazioni debug." }
        }
    },
    {
        // Notes: integer values in the options menu (e.g. FPS) when at their maximum value.
        "Options_Value_Max",
        {
            { ELanguage::English,  "MAX" },
            { ELanguage::Japanese, "MAX" },
            { ELanguage::German,   "MAX" },
            { ELanguage::French,   "MAX" },
            { ELanguage::Spanish,  "MÁX" },
            { ELanguage::Italian,  "MAX" }
        }
    },
    {
        "Options_Name_WindowSize",
        {
            { ELanguage::English,  "Window Size" },
            { ELanguage::Japanese, "ウィンドウサイズ" },
            { ELanguage::German,   "Fenstergröße" },
            { ELanguage::French,   "Taille de la fenêtre" },
            { ELanguage::Spanish,  "Tamaño de ventana" },
            { ELanguage::Italian,  "Dimensioni della finestra" }
        }
    },
    {
        "Options_Desc_WindowSize",
        {
            { ELanguage::English,  "Adjust the size of the game window in windowed mode." },
            { ELanguage::Japanese, "ゲームのウィンドウサイズを設定できます" },
            { ELanguage::German,   "Passe die Fenstergröße des Spiels im Fenstermodus an." },
            { ELanguage::French,   "Définir la résolution de jeu en mode fenêtré." },
            { ELanguage::Spanish,  "Ajusta el tamaño de la ventana de juego en modo ventana." },
            { ELanguage::Italian,  "Regola la dimensione della finestra del gioco in modalità finestra." }
        }
    },
    {
        // Notes: description for options that cannot be accessed during gameplay (e.g. Language).
        "Options_Desc_NotAvailable",
        {
            { ELanguage::English,  "This option is not available during gameplay." },
            { ELanguage::Japanese, "このオプションはゲームプレイ中は使用できません" },
            { ELanguage::German,   "Diese Einstellung kann während des Spiels nicht verändert werden." },
            { ELanguage::French,   "Cette option est indisponible en cours de jeu." },
            { ELanguage::Spanish,  "Esta opción no está disponible durante la partida." },
            { ELanguage::Italian,  "Questa opzione non è disponibile durante il gioco." }
        }
    },
    {
        // Notes: description for options that are not implemented yet in development builds.
        "Options_Desc_NotImplemented",
        {
            { ELanguage::English,  "This option is not implemented yet." },
            { ELanguage::Japanese, "このオプションはまだ実装されていません" },
            { ELanguage::German,   "Diese Einstellung wurde noch nicht implementiert." },
            { ELanguage::French,   "Cette option n'est pas encore implémentée." },
            { ELanguage::Spanish,  "Esta opción aún no está implementada." },
            { ELanguage::Italian,  "Questa opzione non è ancora implementata." }
        }
    },
    {
        // Notes: currently the description for Window Size when in fullscreen.
        "Options_Desc_NotAvailableFullscreen",
        {
            { ELanguage::English,  "This option is not available in fullscreen mode." },
            { ELanguage::Japanese, "このオプションはフルスクリーンモードでは変更できません" },
            { ELanguage::German,   "Diese Option ist im Vollbildmodus nicht verfügbar." },
            { ELanguage::French,   "Cette option n'est pas disponible en mode plein écran." },
            { ELanguage::Spanish,  "Esta opción no está disponible en modo pantalla completa." },
            { ELanguage::Italian,  "Questa opzione non è disponibile in modalità schermo pieno." }
        }
    },
    {
        // Notes: currently the description for Monitor when in fullscreen.
        "Options_Desc_NotAvailableWindowed",
        {
            { ELanguage::English,  "This option is not available in windowed mode." },
            { ELanguage::Japanese, "このオプションはウィンドウモードでは変更できません" },
            { ELanguage::German,   "Diese Option ist im Fenstermodus nicht verfügbar." },
            { ELanguage::French,   "Cette option n'est pas disponible en mode fenêtré." },
            { ELanguage::Spanish,  "Esta opción no está disponible en modo ventana." },
            { ELanguage::Italian,  "Questa opzione non è disponibile in modalità finestra." }
        }
    },
    {
        // Notes: currently the description for Monitor when the user only has one display connected.
        "Options_Desc_NotAvailableHardware",
        {
            { ELanguage::English,  "This option is not available with your current hardware configuration." },
            { ELanguage::Japanese, "このオプションは現在のハードウェア構成で変更できません" },
            { ELanguage::German,   "Diese Option ist mit der momentanen Hardwarekonfiguration nicht verfügbar." },
            { ELanguage::French,   "Cette option n'est pas disponible avec votre configuration matérielle actuelle." },
            { ELanguage::Spanish,  "Esta opción no está disponible con tu configuración actual de hardware." },
            { ELanguage::Italian,  "Questa opzione non è disponibile con l'hardware in tuo possesso." }
        }
    },
    {
        // Notes: description for Transparency Anti-Aliasing when MSAA is disabled.
        "Options_Desc_NotAvailableMSAA",
        {
            { ELanguage::English,  "This option is not available without MSAA." },
            { ELanguage::Japanese, "このオプションはMSAAなしで変更できません" },
            { ELanguage::German,   "Diese Option ist ohne MSAA nicht verfügbar." },
            { ELanguage::French,   "Cette option n'est pas disponible sans MSAA." },
            { ELanguage::Spanish,  "Esta opción no está disponible sin MSAA." },
            { ELanguage::Italian,  "Questa opzione non è disponibile senza MSAA." }
        }
    },
    {
        // Notes: description for Music Attenuation when the user is not running a supported OS.
        "Options_Desc_OSNotSupported",
        {
            { ELanguage::English,  "This option is not supported by your operating system." },
            { ELanguage::Japanese, "このオプションは現在のOSで変更できません" },
            { ELanguage::German,   "Diese Option wird von diesem Betriebssystem nicht unterstützt." },
            { ELanguage::French,   "Cette option n'est pas prise en charge par votre système d'exploitation." },
            { ELanguage::Spanish,  "Esta opción no es compatible con tu sistema operativo." },
            { ELanguage::Italian,  "Questa opzione non è disponibile con il tuo sistema operativo." }
        }
    },
    {
        "Options_Message_Restart",
        {
            { ELanguage::English,  "The game needs to restart to apply\nthe following changes. OK?\n" },
            { ELanguage::Japanese, "以下の変更を適用するには\nゲームを再起動する必要があります\nよろしいですか？\n" },
            { ELanguage::German,   "Das Spiel muss neu gestartet werden um die\nfolgenden Änderungen zu speichern. OK?\n" },
            { ELanguage::French,   "Le jeu doit redémarrer pour appliquer\nles modifications suivantes. OK ?\n" },
            { ELanguage::Spanish,  "Se necesita reiniciar el juego para\naplicar los siguientes cambios. ¿OK?\n" },
            { ELanguage::Italian,  "Il gioco deve essere riavviato per\napplicare le seguenti modifiche. OK?\n" }
        }
    },
    {
        "MainMenu_GoldMedalResults_Name",
        {
            { ELanguage::English,  "STATISTICS" },
            { ELanguage::Japanese, "STATISTICS" },
            { ELanguage::German,   "STATISTIKEN" },
            { ELanguage::French,   "STATISTIQUES" },
            { ELanguage::Spanish,  "ESTADÍSTICAS" },
            { ELanguage::Italian,  "STATISTICHE" }
        }
    },
    {
        "MainMenu_GoldMedalResults_Description",
        {
            { ELanguage::English,  "Statistics: Displays lists of Gold Medals and Achievements" },
            { ELanguage::Japanese, "スタティスティックス: ゴールドメダルと実績のリストを表示する" },
            { ELanguage::German,   "Statistiken: Zeigt eine Liste von Gold Medaillen und Erfolgen an" },
            { ELanguage::French,   "Statistiques : Affiche une liste des Médailles d'Or et des Accomplissements" },
            { ELanguage::Spanish,  "Estadísticas: Muestra los listados de las medallas y los logros" },
            { ELanguage::Italian,  "Statistiche: mostra gli elenchi delle medaglie d'oro e gli obiettivi" }
        }
    },
    {
        "Achievements_Title",
        {
            { ELanguage::English,  "Achievements" },
            { ELanguage::Japanese, "実績" },
            { ELanguage::German,   "Erfolge" },
            { ELanguage::French,   "Accomplissements" },
            { ELanguage::Spanish,  "Logros" },
            { ELanguage::Italian,  "Obiettivi" }
        }
    },
    {
        "Achievements_Title_Uppercase",
        {
            { ELanguage::English,  "ACHIEVEMENTS" },
            { ELanguage::Japanese, "実績" },
            { ELanguage::German,   "ERFOLGE" },
            { ELanguage::French,   "ACCOMPLISSEMENTS" },
            { ELanguage::Spanish,  "LOGROS" },
            { ELanguage::Italian,  "OBIETTIVI" }
        }
    },
    {
        "Achievements_GoldMedals",
        {
            { ELanguage::English,  "Gold Medals" },
            { ELanguage::Japanese, "ゴールドメダル" },
            { ELanguage::German,   "Gold Medaillen" },
            { ELanguage::French,   "Médailles d'or" },
            { ELanguage::Spanish,  "Medallas de oro" },
            { ELanguage::Italian,  "Medaglie d'oro" }
        }
    },
    {
        "Achievements_GoldMedals_Uppercase",
        {
            { ELanguage::English,  "GOLD MEDALS" },
            { ELanguage::Japanese, "ゴールドメダル" },
            { ELanguage::German,   "GOLD MEDAILLEN" },
            { ELanguage::French,   "MÉDAILLES D'OR" },
            { ELanguage::Spanish,  "MEDALLAS DE ORO" },
            { ELanguage::Italian,  "MEDAGLIE D'ORO" }
        }
    },
    {
        "Achievements_Unlock",
        {
            { ELanguage::English,  "Achievement Unlocked!" },
            { ELanguage::Japanese, "実績のロックが解除されました" },
            { ELanguage::German,   "Erfolg Freigeschaltet!" },
            { ELanguage::French,   "Succès déverrouillé !" },
            { ELanguage::Spanish,  "¡Logro desbloqueado!" },
            { ELanguage::Italian,  "Obiettivo sbloccato!" }
        }
    },
    {
        "Achievements_Progress",
        {
            { ELanguage::English,  "PROGRESS %d/%d" },
            { ELanguage::Japanese, "PROGRESS %d/%d" },
            { ELanguage::German,   "FORTSCHRITT %d/%d" },
            { ELanguage::French,   "PROGRESSION %d/%d" },
            { ELanguage::Spanish,  "PROGRESO %d/%d" },
            { ELanguage::Italian,  "PROGRESSI %d/%d" }
        }
    },
    {
        // Locale required for font atlas generation.
        "Installer_MusicCredits",
        {
            { ELanguage::English,  "♬ Result & Chill Lofi - Hotline Sehwani & SilverIceSound" },
        },
    },
    {
        "Installer_Page_Scanning",
        {
            { ELanguage::English,  "Looking through your files..." },
            { ELanguage::Japanese, "ファイルを確認しています..." },
            { ELanguage::German,   "Deine Dateien werden durchsucht..." },
            { ELanguage::French,   "Recherche dans vos fichiers..." },
            { ELanguage::Spanish,  "Buscando en tus archivos..." },
            { ELanguage::Italian,  "Ricerca nei tuoi file..." }
        }
    },
    {
        "Installer_Page_AllFound",
        {
            { ELanguage::English,  "Everything is there!" },
            { ELanguage::Japanese, "すべて揃いました！" },
            { ELanguage::German,   "Alles ist da!" },
            { ELanguage::French,   "Tout est là !" },
            { ELanguage::Spanish,  "¡Está todo!" },
            { ELanguage::Italian,  "C'è tutto!" }
        }
    },
    {
        "Installer_Page_GetMods",
        {
            { ELanguage::English,  "Choose a mod to open its download page." },
            { ELanguage::Japanese, "Modのダウンロードページを表示します" },
            { ELanguage::German,   "Wähle eine Mod, um ihre Download-Seite zu öffnen." },
            { ELanguage::French,   "Choisissez un mod pour ouvrir sa page de téléchargement." },
            { ELanguage::Spanish,  "Elige un mod para abrir su página de descarga." },
            { ELanguage::Italian,  "Scegli una mod per aprire la pagina di download." }
        }
    },
    {
        "Installer_Optional",
        {
            { ELanguage::English,  "optional" },
            { ELanguage::Japanese, "オプション" },
            { ELanguage::German,   "optional" },
            { ELanguage::French,   "facultatif" },
            { ELanguage::Spanish,  "opcional" },
            { ELanguage::Italian,  "facoltativi" }
        }
    },
    {
        "Installer_Button_GetMods",
        {
            { ELanguage::English,  "Need the mods?" },
            { ELanguage::Japanese, "Modを入手" },
            { ELanguage::German,   "Mods herunterladen" },
            { ELanguage::French,   "Obtenir les mods" },
            { ELanguage::Spanish,  "Conseguir los mods" },
            { ELanguage::Italian,  "Scarica le mod" }
        }
    },
    {
        "Installer_Button_Close",
        {
            { ELanguage::English,  "Close" },
            { ELanguage::Japanese, "終了" },
            { ELanguage::German,   "Schließen" },
            { ELanguage::French,   "Fermer" },
            { ELanguage::Spanish,  "Cerrar" },
            { ELanguage::Italian,  "Chiudi" }
        }
    },
    {
        "Installer_Button_Back",
        {
            { ELanguage::English,  "Back" },
            { ELanguage::Japanese, "戻る" },
            { ELanguage::German,   "Zurück" },
            { ELanguage::French,   "Retour" },
            { ELanguage::Spanish,  "Atrás" },
            { ELanguage::Italian,  "Indietro" }
        }
    },
    {
        "Installer_Message_NothingFound",
        {
            { ELanguage::English,  "Nothing for installation was found." },
            { ELanguage::Japanese, "必要なファイルが見つかりませんでした。" },
            { ELanguage::German,   "Nichts für die Installation gefunden." },
            { ELanguage::French,   "Rien à installer n'a été trouvé." },
            { ELanguage::Spanish,  "No se encontró nada para instalar." },
            { ELanguage::Italian,  "Non è stato trovato nulla da installare." }
        }
    },
    {
        "Installer_Message_Cancelled",
        {
            { ELanguage::English,  "The installation was cancelled." },
            { ELanguage::Japanese, "インストールをキャンセルしました。" },
            { ELanguage::German,   "Die Installation wurde abgebrochen." },
            { ELanguage::French,   "L'installation a été annulée." },
            { ELanguage::Spanish,  "La instalación se ha cancelado." },
            { ELanguage::Italian,  "L'installazione è stata annullata." }
        }
    },
    {
        "Installer_Music",
        {
            { ELanguage::English,  "Music" },
            { ELanguage::Japanese, "音楽" },
            { ELanguage::German,   "Musik" },
            { ELanguage::French,   "Musique" },
            { ELanguage::Spanish,  "Música" },
            { ELanguage::Italian,  "Musica" }
        }
    },
    {
        "Installer_Header_Installer",
        {
            { ELanguage::English,  "INSTALLER" },
            { ELanguage::Japanese, "INSTALL" },
            { ELanguage::German,   "INSTALLATION" },
            { ELanguage::French,   "INSTALLATEUR" },
            { ELanguage::Spanish,  "INSTALADOR" },
            { ELanguage::Italian,  "INSTALLATORE" },
        },
    },
    {
        "Installer_Header_Installing",
        {
            { ELanguage::English,  "INSTALLING" },
            { ELanguage::Japanese, "INSTALL" },
            { ELanguage::German,   "INSTALLATION" },
            { ELanguage::French,   "INSTALLATION" },
            { ELanguage::Spanish,  "INSTALANDO" },
            { ELanguage::Italian,  "INSTALLANDO" },
        }
    },
    {
        "Installer_Page_SelectLanguage",
        {
            { ELanguage::English,  "Please select a language." },
            { ELanguage::Japanese, "言語を選択してください" },
            { ELanguage::German,   "Bitte eine Sprache auswählen." },
            { ELanguage::French,   "Choisissez une langue." },
            { ELanguage::Spanish,  "Selecciona un idioma." },
            { ELanguage::Italian,  "Seleziona una lingua." }
        }
    },
    {
        "Installer_Page_Introduction",
        {
            { ELanguage::English,  "Welcome to Legend of Soleanna!\n\nYou will need:\nYour Xbox 360 dump (.ISO)\nLegacy of Solaris mods (.RAR / .ZIP)\nDLC (files)\n\nPut them all in one folder." },
            { ELanguage::Japanese, "Legend of Soleannaへようこそ！\n\n必要なもの：\nXbox 360版のゲーム (.ISO)\nLegacy of SolarisのMod (.RAR / .ZIP)\nDLC (ファイル)\n\n一つのフォルダに入れてください" },
            { ELanguage::German,   "Willkommen bei Legend of Soleanna!\n\nDu brauchst:\ndeinen Xbox 360-Dump (.ISO)\nLegacy of Solaris (.RAR / .ZIP)\ndie DLCs (Dateien)\n\nLege alles in einen Ordner." },
            { ELanguage::French,   "Bienvenue dans Legend of Soleanna !\n\nIl te faut :\nton dump Xbox 360 (.ISO)\nLegacy of Solaris (.RAR / .ZIP)\nles DLC (fichiers)\n\nMets tout dans un seul dossier." },
            { ELanguage::Spanish,  "¡Te damos la bienvenida!\n\nNecesitas:\ntu volcado de Xbox 360 (.ISO)\nLegacy of Solaris (.RAR / .ZIP)\nlos DLC (archivos)\n\nPonlo todo en una sola carpeta." },
            { ELanguage::Italian,  "Ti diamo il benvenuto!\n\nTi servono:\nil tuo dump Xbox 360 (.ISO)\nLegacy of Solaris (.RAR / .ZIP)\ni DLC (file)\n\nMetti tutto in una sola cartella." }
        }
    },
    {
        "Installer_Page_SelectGame",
        {
            { ELanguage::English,  "Add the folder or files." },
            { ELanguage::Japanese, "フォルダかファイルを追加" },
            { ELanguage::German,   "Füge Ordner oder Dateien hinzu." },
            { ELanguage::French,   "Ajoute le dossier ou les fichiers." },
            { ELanguage::Spanish,  "Añade la carpeta o los archivos." },
            { ELanguage::Italian,  "Aggiungi la cartella o i file." }
        }
    },
    {
        "Installer_Page_SelectDLC",
        {
            { ELanguage::English,  "Add the sources for the DLC." },
            { ELanguage::Japanese, "DLCのソースを追加" },
            { ELanguage::German,   "Füge die Quellen für die Erweiterungen des Spiels hinzu." },
            { ELanguage::French,   "Ajouter les fichiers pour les DLCs." },
            { ELanguage::Spanish,  "Añade las fuentes para el DLC." },
            { ELanguage::Italian,  "Aggiungi le fonti per i DLC." }
        }
    },
    {
        "Installer_Page_CheckSpace",
        {
            { ELanguage::English,  "The content will be installed to the program's folder.\n\n" },
            { ELanguage::Japanese, "コンテンツはプログラムのフォルダに\nインストールされます\n\n" },
            { ELanguage::German,   "Der Inhalt wird in dem Ordner des Programms installiert.\n\n" },
            { ELanguage::French,   "Le contenu sera installé dans le même dossier que le programme.\n\n" },
            { ELanguage::Spanish,  "El contenido será instalado a la carpeta del programa.\n\n" },
            { ELanguage::Italian,  "Il contenuto verrà installato nella cartella di questo programma.\n\n" }
        }
    },
    {
        "Installer_Page_Installing",
        {
            { ELanguage::English,  "Please wait while the content is being installed..." },
            { ELanguage::Japanese, "コンテンツのインストール中はお待ち\nください" },
            { ELanguage::German,   "Bitte warten. Der Inhalt wird installiert..." },
            { ELanguage::French,   "Veuillez patienter pendant l'installation du contenu..." },
            { ELanguage::Spanish,  "Por favor, espera mientras el contenido se instala... " },
            { ELanguage::Italian,  "Attendi mentre il contenuto viene installato... " }
        }
    },
    {
        "Installer_Page_InstallSucceeded",
        {
            { ELanguage::English,  "Installation complete!\n\nRun Legend of Soleanna to play.\n\nBuilt off Marathon Recompiled by:" },
            { ELanguage::Japanese, "インストール完了！\n\nLegend of Soleannaを起動してください\n\nMarathon Recompiled 制作：" },
            { ELanguage::German,   "Installation abgeschlossen!\n\nStarte jetzt Legend of Soleanna!\n\nBasiert auf Marathon Recompiled von:" },
            { ELanguage::French,   "Installation terminée !\n\nLance Legend of Soleanna pour jouer.\n\nBasé sur Marathon Recompiled par :" },
            { ELanguage::Spanish,  "¡Instalación completada!\n\nAbre Legend of Soleanna para jugar.\n\nBasado en Marathon Recompiled de:" },
            { ELanguage::Italian,  "Installazione completata!\n\nAvvia Legend of Soleanna per giocare.\n\nBasato su Marathon Recompiled di:" }
        }
    },
    {
        "Installer_Page_InstallFailed",
        {
            { ELanguage::English,  "Installation failed.\n\n" },
            { ELanguage::Japanese, "インストールに失敗しました\n\n" },
            { ELanguage::German,   "Installation fehlgeschlagen.\n\n" },
            { ELanguage::French,   "L'installation a échoué.\n\n" },
            { ELanguage::Spanish,  "La instalación falló.\n\n" },
            { ELanguage::Italian,  "Installazione fallita.\n\n" }
        }
    },
    {
        "Installer_Step_Game",
        {
            { ELanguage::English,  "Game Data" },
            { ELanguage::Japanese, "ゲームデータ" },
            { ELanguage::German,   "Spieldaten" },
            { ELanguage::French,   "Fichiers du jeu" },
            { ELanguage::Spanish,  "Archivos del juego" },
            { ELanguage::Italian,  "Dati del gioco" }
        }
    },
    {
        "Installer_Step_RequiredSpace",
        {
            { ELanguage::English,  "Required space: %s" },
            { ELanguage::Japanese, "必要な容量: %s" },
            { ELanguage::German,   "Benötigter Speicherplatz:\n%s\n" },
            { ELanguage::French,   "Espace nécessaire : %s" },
            { ELanguage::Spanish,  "Espacio necesario: %s" },
            { ELanguage::Italian,  "Spazio necessario: %s" }
        }
    },
    {
        "Installer_Step_AvailableSpace",
        {
            { ELanguage::English,  "Available space: %s" },
            { ELanguage::Japanese, "使用可能な容量: %s" },
            { ELanguage::German,   "Verfügbarer Speicherplatz:\n%s\n" },
            { ELanguage::French,   "Espace disponible : %s" },
            { ELanguage::Spanish,  "Espacio disponible: %s" },
            { ELanguage::Italian,  "Spazio disponibile: %s" }
        }
    },
    {
        "Installer_Button_Next",
        {
            { ELanguage::English,  "Next" },
            { ELanguage::Japanese, "次へ" },
            { ELanguage::German,   "Weiter" },
            { ELanguage::French,   "Suivant" },
            { ELanguage::Spanish,  "Siguiente" },
            { ELanguage::Italian,  "Continua" }
        }
    },
    {
        "Installer_Button_Skip",
        {
            { ELanguage::English,  "Skip" },
            { ELanguage::Japanese, "スキップ" },
            { ELanguage::German,   "Überspringen" },
            { ELanguage::French,   "Ignorer" },
            { ELanguage::Spanish,  "Saltar" },
            { ELanguage::Italian,  "Salta" }
        }
    },
    {
        "Installer_Button_AddFiles",
        {
            { ELanguage::English,  "Add Files" },
            { ELanguage::Japanese, "ファイルを追加" },
            { ELanguage::German,   "Dateien hinzufügen" },
            { ELanguage::French,   "Ajouter des fichiers" },
            { ELanguage::Spanish,  "Añadir archivos" },
            { ELanguage::Italian,  "Aggiungi file" }
        }
    },
    {
        "Installer_Button_AddFolder",
        {
            { ELanguage::English,  "Add Folder" },
            { ELanguage::Japanese, "フォルダを追加" },
            { ELanguage::German,   "Ordner hinzufügen" },
            { ELanguage::French,   "Ajouter un dossier" },
            { ELanguage::Spanish,  "Añadir carpeta" },
            { ELanguage::Italian,  "Aggiungi cartella" }
        }
    },
    {
        // Notes: message appears when using the "Add Files" option and choosing any file that is not an Xbox 360 game dump.
        "Installer_Message_InvalidFilesList",
        {
            { ELanguage::English,  "The following selected files are invalid:" },
            { ELanguage::Japanese, "選択した次のファイルは無効です：" },
            { ELanguage::German,   "Die folgenden Dateien sind ungültig:" },
            { ELanguage::French,   "Les fichiers suivants ne sont pas valides :" },
            { ELanguage::Spanish,  "Los siguientes archivos no son válidos:" },
            { ELanguage::Italian,  "I seguenti file non sono validi:" }
        }
    },
    {
        // Notes: message appears in the event there are some invalid files after adding the DLC and moving onto the next step.
        "Installer_Message_InvalidFiles",
        {
            { ELanguage::English,  "Some of the files that have been provided are not valid. Please make sure all the specified files are correct and try again." },
            { ELanguage::Japanese, "提供されたファイルの一部が有効ではありません指定されたファイルがすべて正しいことを確認してもう一度お試しください" },
            { ELanguage::German,   "Einige Dateien, die bereitgestellt wurden sind ungültig. Bitte stelle sicher, dass die angegebenen Dateien korrekt sind und versuche es erneut." },
            { ELanguage::French,   "Certains fichiers fournis ne sont pas valides. Veuillez vous assurer que tous les fichiers spécifiés sont corrects et réessayez." },
            { ELanguage::Spanish,  "Algunos de los archivos seleccionados no son válidos. Por favor, asegúrate de que todos los archivos son correctos e inténtalo de nuevo." },
            { ELanguage::Italian,  "Alcuni dei file che sono stati selezionati non sono validi. Assicurati che tutti i file sono quelli corretti e riprova." }
        }
    },
    {
        // Notes: message appears when clicking the "Add Files" option for the first time.
        "Installer_Message_FilePickerTutorial",
        {
            { ELanguage::English,  "Select a digital dump with content from the game.\n\nThese files can be obtained from your Xbox 360 hard drive by following the instructions on the GitHub page.\n\nFor choosing a folder with extracted and unmodified game files, use the \"Add Folder\" option instead." },
            { ELanguage::Japanese, "ゲームのコンテンツを含む デジタルダンプを選択してください\n\nこれらのファイルは GitHubページの指示に従って\nXbox 360ハードドライブから取得できます\n\n抽出された変更されていないゲームファイルを含むフォルダーを選択するには代わりに「フォルダの追加」オプションを使用してください" },
            { ELanguage::German,   "Wähle einen digitalen Dump von dem Spiel.\n\nDie Dateien können über die Festplatte deiner\nXbox 360 erlangt werden. Folge hierfür den Anweisungen auf der GitHub Seite.\n\nUm einen Ordner mit unmodifizierten Spieldateien auszuwählen, benutze die \"Ordner hinzufügen\" Option stattdessen." },
            { ELanguage::French,   "Sélectionnez une copie dématérialisée avec le contenu du jeu de base.\n\nCes fichiers peuvent être obtenus à partir du disque dur de votre Xbox 360 en suivant les instructions de la page GitHub.\n\nPour choisir un dossier contenant les fichiers de jeu extraits et non modifiés, utilisez plutôt l'option \"Ajouter un dossier\"." },
            { ELanguage::Spanish,  "Selecciona una copia digital con contenido del juego.\n\nPuedes obtener los archivos de tu disco duro de\nXbox 360 siguiendo las instrucciones de la página de GitHub.\n\nPara elegir una carpeta con archivos extraídos sin modificar, utiliza la opción \"Añadir carpeta\"." },
            { ELanguage::Italian,  "Seleziona una copia digitale con i contenuti del gioco.\n\nQuesti file possono essere ottenuti dall'hard drive della tua Xbox 360 seguendo le istruzioni sulla pagina GitHub.\n\nPer selezionare una cartella con file estratti e non modificati usa l'opzione \"Aggiungi cartella\"." }
        }
    },
    {
        // Notes: message appears when clicking the "Add Folder" option for the first time.
        "Installer_Message_FolderPickerTutorial",
        {
            { ELanguage::English,  "Select a folder that contains the unmodified files that have been extracted from the game.\n\nThese files can be obtained from your Xbox 360 hard drive by following the instructions on the GitHub page.\n\nFor choosing a digital dump, use the \"Add Files\" option instead." },
            { ELanguage::Japanese, "ゲームから抽出された変更されていないファイルを含むフォルダを選択してください\n\nこれらのファイルは GitHubページの指示に従って\nXbox 360ハードドライブから取得できます\n\nデジタルダンプを選択するには\n代わりに「ファイルの追加」オプションを使用してください" },
            { ELanguage::German,   "Wähle einen Ordner, der unmodifizierte Dateien, die vom Spiel extrahiert wurden enthält.\n\nDie Dateien können über die Festplatte deiner\nXbox 360 erlangt werden. Folge hierfür den Anweisungen auf der GitHub Seite.\n\nUm einen digitalen Dump auszuwählen, benutze die \"Dateien hinzufügen\" Option stattdessen." },
            { ELanguage::French,   "Sélectionnez un dossier contenant les fichiers extraits du jeu de base.\n\nCes fichiers peuvent être obtenus à partir du disque dur de votre Xbox 360 en suivant les instructions de la page GitHub.\n\nPour choisir une copie dématérialisée, utilisez plutôt l'option \"Ajouter des fichiers\"." },
            { ELanguage::Spanish,  "Selecciona una carpeta que contenga los archivos sin modificar extraídos del juego.\n\nPuedes obtener los archivos de tu disco duro de\nXbox 360 siguiendo las instrucciones de la página de GitHub.\n\nPara elegir una copia digital, utiliza la opción \"Añadir archivos\"." },
            { ELanguage::Italian,  "Seleziona una cartella che contiene i file non modificati che sono stati estratti dal gioco.\n\nQuesti file possono essere ottenuti dall'hard drive della tua Xbox 360 seguendo le istruzioni sulla pagina GitHub.\n\nPer selezionare una copia digitale usa l'opzione \"Aggiungi file\"." }
        }
    },
    {
        // Notes: message appears when choosing the Install option at the title screen when the user is missing DLC content.
        // TODO: adjust line breaks for new message window.
        "Installer_Message_TitleMissingDLC",
        {
            { ELanguage::English,  "This will restart the game to\nallow you to install any DLC\nthat you are missing.\n\nWould you like to install missing\ncontent?" },
            { ELanguage::Japanese, "これによりゲームが再起動し不足しているDLCを\nインストールできるようになります\n\n不足しているコンテンツを\nインストールしますか？" },
            { ELanguage::German,   "Das Spiel wird neu gestartet\num die Installation einer fehlenden\nErweiterung zu ermöglichen.\n\nMöchtest du den fehlenden\nInhalt installieren?" },
            { ELanguage::French,   "Cela redémarrera le jeu pour vous\npermettre d'installer les DLC\nmanquants.\n\nSouhaitez-vous installer le\ncontenu manquant ?" },
            { ELanguage::Spanish,  "Esta opción reiniciará el juego\npara permitirte instalar los DLC\nque falten.\n\n¿Quieres instalar el contenido\nque falta?" },
            { ELanguage::Italian,  "Questa opzione riavviera il gioco\nper farti installare qualsiasi DLC\nche non hai installato.\n\nVuoi installare i DLC mancanti?" }
        }
    },
    {
        // Notes: message appears when choosing the Install option at the title screen when the user is not missing any content.
        // TODO: adjust line breaks for new message window.
        "Installer_Message_Title",
        {
            { ELanguage::English,  "This restarts the game to\nallow you to install any DLC\nthat you may be missing.\n\nYou are not currently\nmissing any DLC.\n\nWould you like to proceed\nanyway?" },
            { ELanguage::Japanese, "これによりゲームが再起動され\n不足しているDLCを\nインストールできるようになります\n\n現在 不足しているDLCはありません\n\nそれでも続行しますか？" },
            { ELanguage::German,   "Das Spiel wird neu gestartet\num die Installation einer fehlenden\nErweiterung zu ermöglichen.\n\nEs kann keine weitere Erweiterung\ninstalliert werden.\n\nMöchtest du trotzdem fortfahren?" },
            { ELanguage::French,   "Cela redémarrera le jeu pour vous\npermettre d'installer les DLC\nmanquants.\n\nIl ne vous manque aucun DLC.\n\nVoulez-vous quand même continuer ?" },
            { ELanguage::Spanish,  "Esto reiniciará el juego\npara permitirte instalar\nlos DLC que falten.\n\nActualmente, no falta ningún\nDLC por instalarse.\n\n¿Quieres continuar de todos\nmodos?" },
            { ELanguage::Italian,  "Questa opzione riavviera il gioco\nper farti installare qualsiasi DLC\nche non hai installato.\n\nHai già installato tutti i DLC.\n\nVuoi procedere comunque?" }
        }
    },
    {
        // Notes: message appears when user chooses "Quit" on the first available installation screen.
        "Installer_Message_Quit",
        {
            { ELanguage::English,  "Exit the installer.\nOK?" },
            { ELanguage::Japanese, "インストーラーを終了します\nよろしいですか？" },
            { ELanguage::German,   "Die Installation verlassen.\nOK?" },
            { ELanguage::French,   "Quitter l'installateur.\nOK ?" },
            { ELanguage::Spanish,  "¿Salir del instalador?" },
            { ELanguage::Italian,  "Esci dall'installatore.\nOK?" }
        }
    },
    {
        // Notes: message appears when user chooses "Cancel" during installation.
        "Installer_Message_Cancel",
        {
            { ELanguage::English,  "Cancel the installation.\nOK?" },
            { ELanguage::Japanese, "インストールをキャンセルします\nよろしいですか？" },
            { ELanguage::German,   "Die Installation abbrechen.\nOK?" },
            { ELanguage::French,   "Annuler l'installation.\nOK ?" },
            { ELanguage::Spanish,  "¿Cancelar la instalación?" },
            { ELanguage::Italian,  "Annulla l'installazione.\nOK?" }
        }
    },
    {
        // Notes: message appears when pressing B at the title screen.
        "Title_Message_Quit",
        {
            { ELanguage::English,  "Exit the game.\nOK?" },
            { ELanguage::Japanese, "ゲームを終了します\nよろしいですか？" },
            { ELanguage::German,   "Das Spiel verlassen.\nOK?" },
            { ELanguage::French,   "Quitter le jeu.\nOK ?" },
            { ELanguage::Spanish,  "¿Salir del juego?" },
            { ELanguage::Italian,  "Esci dal gioco.\nOK?" }
        }
    },
    {
        // Notes: message appears when SonicNextAchievementData.bin is corrupted (mismatching file size, bad signature, incorrect version or invalid checksum) upon loading save data.
        // To make this occur, open the file in any editor and just remove a large chunk of data.
        "Title_Message_LoadAchievementDataCorrupt",
        {
            { ELanguage::English,  "Load failed. Achievement data is corrupted.\nIf you continue your achievement progress will\nbe lost." },
            { ELanguage::Japanese, "ロード失敗。業績のデータが破損している。\nセーブしていない進行状況は失われます" },
            { ELanguage::German,   "Laden fehlgeschlagen. Erfolgs dateien sind\nkorrupt. Wenn du fortfährst wird dein Erfolgs\nfortschritt gelöscht." },
            { ELanguage::French,   "Chargement échoué. Les données d'Accomplissements\nsont corrompus. Si vous continuez, vos\naccomplissements seront perdus." },
            { ELanguage::Spanish,  "Error al cargar. Los datos de los logros están\ndañados. Si continúas, se perderá el progreso\nde tus logros." },
            { ELanguage::Italian,  "Caricamento fallito. I dati degli obiettivi\nsono danneggiati. Se continui perderai tutti\ni tuoi obiettivi." }
        }
    },
    {
        // Notes: message appears when SonicNextAchievementData.bin cannot be loaded upon loading save data.
        // To make this occur, lock the SonicNextAchievementData.bin file using an external program so that it cannot be accessed by the game.
        "Title_Message_LoadAchievementDataIOError",
        {
            { ELanguage::English,  "Load failed. Achievement data cannot be loaded.\nIf you continue you will not be able to save\nyour achievement progress." },
            { ELanguage::Japanese, "ロード失敗。業績のデータがロードできません。\n進行状況は失われますセーブしません" },
            { ELanguage::German,   "Laden fehlgeschlagen. Erfolgs dateien können nicht\ngeladen werden. Wenn du fortfährst wirst du deinen\nErfolgs fortschritt nicht speichern können." },
            { ELanguage::French,   "Chargement échoué. Les données d'Accomplissements\nn'ont pas pu être chargé. Si vous continuez, vous ne\npourrez pas sauvegarder vos accomplissements." },
            { ELanguage::Spanish,  "Error al cargar. No se pueden cargar los datos\nde los logros. Si continúas, no podrás guardar\nel progreso de tus logros." },
            { ELanguage::Italian,  "Caricamento fallito. Impossibile caricare i dati\ndegli obiettivi. Se continui non potrai salvare\ni tuoi obiettivi." }
        }
    },
    {
        // Notes: message appears when SonicNextAchievementData.bin cannot be saved upon saving save data.
        // To make this occur, lock the SonicNextAchievementData.bin file using an external program so that it cannot be accessed by the game.
        "Title_Message_SaveAchievementDataIOError",
        {
            { ELanguage::English,  "Save failed. Achievement data cannot be saved.\nIf you continue you will not be able to save\nyour achievement progress." },
            { ELanguage::Japanese, "セーブ失敗。業績のデータがセーブできません。\n進行状況は失われますセーブしません" },
            { ELanguage::German,   "Speichern fehlgeschlagen. Erfolgs dateien können\nnicht gespeichert werden. Wenn du fortfährst wirst\ndu deinen Erfolgs fortschritt nicht speichern können." },
            { ELanguage::French,   "Sauvegarde échoué. Les données d'Accomplissements\nn'ont pas pu être sauvegardé. Si vous continuez, vous ne\npourrez pas sauvegarder vos accomplissements." },
            { ELanguage::Spanish,  "Error al guardar. No se pueden guardar los datos\nde los logros. Si continúas, no podrás guardar\ntu progreso en los logros." },
            { ELanguage::Italian,  "Salvataggio fallito. Impossibile salvare i dati\ndegli obiettivi. Se continui non potrai salvare\ni tuoi obiettivi." }
        }
    },
    {
        "Title_Message_UpdateAvailable",
        {
            { ELanguage::English,  "An update is available!\nWould you like to visit the releases page\nto download it?" },
            { ELanguage::Japanese, "アップデートが利用可能です\nリリースページにアクセスしてダウンロードしますか？" },
            { ELanguage::German,   "Ein Update ist verfügbar!\nMöchtest du die Release-Seite besuchen um\nes herunterzuladen?" },
            { ELanguage::French,   "Une mise à jour est disponible !\nVoulez-vous visiter la page des mises à jour pour\nla télécharger ?" },
            { ELanguage::Spanish,  "¡Hay una actualización disponible!\n¿Quieres ir a la página para descargarla?" },
            { ELanguage::Italian,  "È disponibile un aggiornamento!\nVuoi visitare la pagina releases per scaricarlo?" }
        }
    },
    {
        "Video_BackendError",
        {
            { ELanguage::English,  "Unable to create a D3D12 (Windows) or Vulkan backend.\n\nPlease make sure that:\n\n- Your system meets the minimum requirements.\n- Your GPU drivers are up to date.\n- Your operating system is on the latest version available." },
            { ELanguage::Japanese, "D3D12 (Windows)または\nVulkanバックエンドを作成できません\n\n次の点を確認してください：\n\n※システムが最小要件を満たしている\n※GPUドライバーが最新である\n※オペレーティングシステムが最新バージョンである" },
            { ELanguage::German,   "Es ist nicht möglich, ein D3D12 (Windows) oder Vulkan-Backend zu erstellen.\n\nBitte stelle sicher, dass:\n\n- Dein System die Mindestanforderungen erfüllt.\n- Deine GPU-Treiber auf dem neuesten Stand sind.\n- Dein Betriebssystem auf der neuesten verfügbaren Version ist." },
            { ELanguage::French,   "Impossible de créer un backend D3D12 (Windows) ou Vulkan.\n\nVeuillez vous assurer que :\n\n- Votre système répond aux critères minimums requis.\n- Les pilotes de votre processeur graphique sont à jour.\n- Votre système d'exploitation est à jour." },
            { ELanguage::Spanish,  "No se puede crear un entorno de D3D12 (Windows) o de Vulkan.\n\nPor favor, asegúrate de que:\n\n- Tu equipo cumple con los requisitos mínimos.\n- Los drivers de tu tarjeta gráfica están actualizados.\n- Tu sistema operativo está actualizado a la última versión.\n" },
            { ELanguage::Italian,  "Impossibile creare un backend D3D12 (Windows) o Vulkan.\n\nAssicurati che:\n\n- Il tuo sistema soddisfi i requisiti minimi.\n- I driver della scheda grafica siano aggiornati.\n- Il tuo sistema operativo sia aggiornato." }
        }
    },
    {
        "System_Win32_MissingDLLs",
        {
            { ELanguage::English,  "The module \"%s\" could not be found.\n\nPlease make sure that:\n\n- You extracted this copy of Marathon Recompiled fully and not just the *.exe file.\n- You are not running Marathon Recompiled from a *.zip file." },
            { ELanguage::Japanese, "モジュール\"%s\"が見つかりませんでした\n\n次の点を確認してください：\n\n※Marathon Recompiledの*.exeファイルだけを抽出していなく、 コピーを完全に抽出してること\n※Marathon Recompiledを*.zipファイルから実行していないこと" },
            { ELanguage::German,   "Das Modul \"%s\" konnte nicht gefunden werden.\n\nBitte stelle sicher, dass:\n\n- Diese Kopie von Marathon Recompiled vollständig entpackt wurde und nicht nur die *.exe-Datei.\n- Marathon Recompiled nicht direkt aus einer *.zip-Datei ausgeführt wird." },
            { ELanguage::French,   "Le module \"%s\" n'a pas pu être trouvé.\n\nVeuillez vous assurer que :\n\n- Vous avez extrait Marathon Recompiled dans son entièreté et pas seulement le fichier *.exe.\n- Vous n'exécutez pas Marathon Recompiled à partir d'un fichier *.zip." },
            { ELanguage::Spanish,  "No se pudo encontrar el módulo \"%s\".\n\nAsegúrese de que:\n\n- Ha extraido esta copia de Marathon Recompiled por completo y no solo el archivo *.exe.\n- No está ejecutando Marathon Recompiled desde un archivo *.zip." },
            { ELanguage::Italian,  "Impossibile trovare il modulo \"%s\".\n\nAssicurati che:\n\n- Hai estratto questa copia di Marathon Recompiled correttamente e non solo il file *.exe.\n- Non stai eseguendo Marathon Recompiled da un file *.zip." }
        }
    },
    {
        "System_MemoryAllocationFailed",
        {
            { ELanguage::English,  "Failed to allocate game memory.\n\nPlease make sure that:\n\n- You meet the minimum system requirements (8 GB).\n- Your page file is configured with at least 4-8 GB of virtual memory." },
            { ELanguage::Japanese, "ゲームメモリの割り当てに失敗しました\n\n次の点を確認してください：\n\n※最小システム要件（8 GB）を満たしていること\n※ページファイルに少なくとも4～8 GBの仮想メモリが設定されていること" },
            { ELanguage::German,   "Fehler beim Zuweisen des Spielspeichers.\n\nBitte stelle sicher, dass:\n\n- Die Mindestanforderungen für das System erfüllt sind (8 GB).\n- Die Auslagerungsdatei mit mindestens 4-8 GB virtuellem Speicher konfiguriert ist." },
            { ELanguage::French,   "Échec d'allocation de la mémoire du jeu.\n\nVeuillez vous assurer que :\n\n- Vous disposez de la configuration minimale requise (8 Go).\n- Votre fichier d'échange est configuré avec au moins 4 à 8 Go de mémoire virtuelle." },
            { ELanguage::Spanish,  "Fallo al asignar memoria del juego.\n\nPor favor, asegúrate de que:\n\n- Cumples los requisitos mínimos del sistema (8 GB).\n- Tu archivo de páginación está configurado con al menos 4 u 8 GB de memoria virtual." },
            { ELanguage::Italian,  "Impossibile allocare la memoria per il gioco.\n\nAssicurati che:\n\n- Soddisfi i requisiti minimi di sistema (8 GB).\n- Il tuo file di paging sia configurato con almeno 4 o 8 GB di memoria virtuale." }
        }
    },
    {
        "IntegrityCheck_GameError",
        {
            { ELanguage::English,  "An error occurred while reading game data. The installed data will now be validated." },
            { ELanguage::Japanese, "ゲームデータの読み込み中にエラーが発生しました。インストール済みのデータを検証します。" },
            { ELanguage::German,   "Beim Einlesen der Spieldaten ist ein Fehler aufgetreten. Die installierten Daten werden nun überprüft." },
            { ELanguage::French,   "Une erreur s'est produite lors de la lecture des données du jeu. Les données installées vont maintenant être validées." },
            { ELanguage::Spanish,  "Se ha producido un error al leer los datos del juego. Se procederá a validar los datos instalados ahora." },
            { ELanguage::Italian,  "Si è verificato un errore durante la lettura dei dati di gioco. I dati installati verranno verificati." }
        }
    },
    {
        "IntegrityCheck_DLCError",
        {
            { ELanguage::English,  "An error occurred while reading DLC data. The installed data will now be validated." },
            { ELanguage::Japanese, "DLCデータの読み込み中にエラーが発生しました。インストール済みのデータを検証します。" },
            { ELanguage::German,   "Beim Einlesen der DLC-Daten ist ein Fehler aufgetreten. Die installierten Daten werden nun überprüft." },
            { ELanguage::French,   "Une erreur s'est produite lors de la lecture des données DLC. Les données installées vont maintenant être validées." },
            { ELanguage::Spanish,  "Se ha producido un error al leer los datos del DLC. Se procederá a validar los datos instalados ahora." },
            { ELanguage::Italian,  "Si è verificato un errore durante la lettura dei dati dei DLC. I dati installati verranno verificati." }
        }
    },
    {
        "IntegrityCheck_Success",
        {
            { ELanguage::English,  "Installation check has passed.\n\nAll files seem to be correct. Please check your system if you are experiencing issues.\n\nThe game will now close." },
            { ELanguage::Japanese, "インストールチェックに合格しました。\n\nすべてのファイルは正しいようです。問題が発生している場合は、システムを確認してください。\n\nこれでゲームは終了します。" },
            { ELanguage::German,   "Die Installationsprüfung wurde erfolgreich abgeschlossen.\n\nAlle Dateien scheinen in Ordnung zu sein. Bitte überprüfen Sie Ihr System, falls Probleme auftreten sollten.\n\nDas Spiel wird nun geschlossen." },
            { ELanguage::French,   "La vérification de l'installation s'est terminée avec succès. \n\nTous les fichiers semblent corrects. Veuillez vérifier votre système si vous rencontrez des problèmes.\n\nLe jeu va maintenant se fermer." },
            { ELanguage::Spanish,  "La verificación de la instalación ha terminado.\n\nTodos los archivos parecen correctos. Por favor, revisa tu sistema si tienes problemas.\n\nEl juego se cerrará ahora." },
            { ELanguage::Italian,  "Il controllo dell'installazione è stato superato.\n\nTutti i file sembrano essere corretti. Se riscontri dei problemi, controlla il tuo sistema.\n\nIl gioco verrà chiuso ora." }
        }
    },
    {
        "IntegrityCheck_Failed",
        {
            { ELanguage::English,  "Installation check has failed.\n\nError: %s\n\nThe damaged files must be reinstalled.\n\nWould you like to launch the installer?" },
            { ELanguage::Japanese, "インストールチェックに失敗しました。\n\nエラー： %s\n\n破損したファイルは再インストールする必要があります。\n\nインストーラーを起動しますか？" },
            { ELanguage::German,   "Die Installationsprüfung ist fehlgeschlagen.\n\nFehler: %s\n\nDie beschädigten Dateien müssen neu installiert werden.\n\nMöchten Sie das Installationsprogramm starten?" },
            { ELanguage::French,   "La vérification de l'installation a échoué.\n\nErreur : %s\n\nLes fichiers endommagés doivent être réinstallés.\n\nSouhaitez-vous lancer le programme d'installation ?" },
            { ELanguage::Spanish,  "La verificación de la instalación ha fallado.\n\nError: %s\n\nLos archivos dañados deben ser reinstalados.\n\n¿Quieres iniciar el instalador?" },
            { ELanguage::Italian,  "Il controllo dell'installazione è fallito.\n\nErrore: %s\n\nI file danneggiati dovranno essere reinstallati.\n\nVuoi aprire l'installatore?" }
        }
    },
    {
        "Common_OK",
        {
            { ELanguage::English,  "OK" },
            { ELanguage::Japanese, "OK" },
            { ELanguage::German,   "OK" },
            { ELanguage::French,   "OK" },
            { ELanguage::Spanish,  "OK" },
            { ELanguage::Italian,  "OK" }
        }
    },
    {
        "Common_On",
        {
            { ELanguage::English,  "On" },
            { ELanguage::Japanese, "オン" },
            { ELanguage::German,   "An" },
            { ELanguage::French,   "Oui" },
            { ELanguage::Spanish,  "Act." },
            { ELanguage::Italian,  "Sì" }
        }
    },
    {
        "Common_Off",
        {
            { ELanguage::English,  "Off" },
            { ELanguage::Japanese, "オフ" },
            { ELanguage::German,   "Aus" },
            { ELanguage::French,   "Non" },
            { ELanguage::Spanish,  "Desact." },
            { ELanguage::Italian,  "No" }
        }
    },
    {
        "Save_Title_New",
        {
            { ELanguage::English,  "NEW GAME" },
            { ELanguage::Japanese, "ニューゲーム" },
            { ELanguage::German,   "NEUES SPIEL" },
            { ELanguage::French,   "NOUVELLE PARTIE" },
            { ELanguage::Spanish,  "NUEVA PARTIDA" },
            { ELanguage::Italian,  "NUOVA PARTITA" }
        }
    },
    {
        "Save_Title_Continue",
        {
            { ELanguage::English,  "CONTINUE" },
            { ELanguage::Japanese, "コンティニュー" },
            { ELanguage::German,   "FORTSETZEN" },
            { ELanguage::French,   "CONTINUER" },
            { ELanguage::Spanish,  "CONTINUAR" },
            { ELanguage::Italian,  "CONTINUA" }
        }
    },
    {
        "Save_Description_New",
        {
            { ELanguage::English,  "Choose where to save your new game." },
            { ELanguage::Japanese, "セーブデータを選んでください" },
            { ELanguage::German,   "Wähle einen Platz für dein neues Spiel." },
            { ELanguage::French,   "Choisis où enregistrer ta nouvelle partie." },
            { ELanguage::Spanish,  "Elige dónde guardar tu nueva partida." },
            { ELanguage::Italian,  "Scegli dove salvare la nuova partita." }
        }
    },
    {
        "Save_Description_Continue",
        {
            { ELanguage::English,  "Choose the save you want to play." },
            { ELanguage::Japanese, "プレイするセーブデータを選んでください" },
            { ELanguage::German,   "Wähle den Spielstand, den du spielen willst." },
            { ELanguage::French,   "Choisis la partie à reprendre." },
            { ELanguage::Spanish,  "Elige la partida que quieres jugar." },
            { ELanguage::Italian,  "Scegli la partita da giocare." }
        }
    },
    {
        "Save_Replace",
        {
            { ELanguage::English,  "There's already a save here.\nReplace it with a new game?" },
            { ELanguage::Japanese, "すでにセーブデータがあります\n新しいゲームにしますか？" },
            { ELanguage::German,   "Hier gibt es schon einen Spielstand.\nDurch ein neues Spiel ersetzen?" },
            { ELanguage::French,   "Il y a déjà une partie ici.\nLa remplacer par une nouvelle ?" },
            { ELanguage::Spanish,  "Ya hay una partida aquí.\n¿Cambiarla por una nueva?" },
            { ELanguage::Italian,  "C'è già una partita qui.\nSostituirla con una nuova?" }
        }
    },
    {
        "Save_Empty",
        {
            { ELanguage::English,  "Empty" },
            { ELanguage::Japanese, "データなし" },
            { ELanguage::German,   "Leer" },
            { ELanguage::French,   "Vide" },
            { ELanguage::Spanish,  "Vacía" },
            { ELanguage::Italian,  "Vuoto" }
        }
    },
    {
        "Save_NotStarted",
        {
            { ELanguage::English,  "No story played yet" },
            { ELanguage::Japanese, "ストーリーはまだありません" },
            { ELanguage::German,   "Noch keine Story gespielt" },
            { ELanguage::French,   "Aucune histoire commencée" },
            { ELanguage::Spanish,  "Ninguna historia empezada" },
            { ELanguage::Italian,  "Nessuna storia iniziata" }
        }
    },
    {
        "Save_Story_Sonic",
        {
            { ELanguage::English,  "Sonic's Story" },
            { ELanguage::Japanese, "ソニック" },
            { ELanguage::German,   "Sonics Story" },
            { ELanguage::French,   "Histoire de Sonic" },
            { ELanguage::Spanish,  "Historia de Sonic" },
            { ELanguage::Italian,  "Storia di Sonic" }
        }
    },
    {
        "Save_Story_Shadow",
        {
            { ELanguage::English,  "Shadow's Story" },
            { ELanguage::Japanese, "シャドウ" },
            { ELanguage::German,   "Shadows Story" },
            { ELanguage::French,   "Histoire de Shadow" },
            { ELanguage::Spanish,  "Historia de Shadow" },
            { ELanguage::Italian,  "Storia di Shadow" }
        }
    },
    {
        "Save_Story_Silver",
        {
            { ELanguage::English,  "Silver's Story" },
            { ELanguage::Japanese, "シルバー" },
            { ELanguage::German,   "Silvers Story" },
            { ELanguage::French,   "Histoire de Silver" },
            { ELanguage::Spanish,  "Historia de Silver" },
            { ELanguage::Italian,  "Storia di Silver" }
        }
    },
    {
        "Save_Story_Last",
        {
            { ELanguage::English,  "Last Story" },
            { ELanguage::Japanese, "ラストストーリー" },
            { ELanguage::German,   "Letzte Story" },
            { ELanguage::French,   "Dernière histoire" },
            { ELanguage::Spanish,  "Última historia" },
            { ELanguage::Italian,  "Ultima storia" }
        }
    },
    {
        "Save_Rings",
        {
            { ELanguage::English,  "Rings" },
            { ELanguage::Japanese, "リング" },
            { ELanguage::German,   "Ringe" },
            { ELanguage::French,   "Anneaux" },
            { ELanguage::Spanish,  "Anillos" },
            { ELanguage::Italian,  "Anelli" }
        }
    },
    {
        "Save_Lives",
        {
            { ELanguage::English,  "Lives" },
            { ELanguage::Japanese, "ライフ" },
            { ELanguage::German,   "Leben" },
            { ELanguage::French,   "Vies" },
            { ELanguage::Spanish,  "Vidas" },
            { ELanguage::Italian,  "Vite" }
        }
    },
    {
        "Common_Yes",
        {
            { ELanguage::English,  "Yes" },
            { ELanguage::Japanese, "はい" },
            { ELanguage::German,   "Ja" },
            { ELanguage::French,   "Oui" },
            { ELanguage::Spanish,  "Sí" },
            { ELanguage::Italian,  "Sì" }
        }
    },
    {
        "Common_No",
        {
            { ELanguage::English,  "No" },
            { ELanguage::Japanese, "いいえ" },
            { ELanguage::German,   "Nein" },
            { ELanguage::French,   "Non" },
            { ELanguage::Spanish,  "No" },
            { ELanguage::Italian,  "No" }
        }
    },
    {
        "Common_Next",
        {
            { ELanguage::English,  "Next" },
            { ELanguage::Japanese, "次へ" },
            { ELanguage::German,   "Weiter" },
            { ELanguage::French,   "Suivant" },
            { ELanguage::Spanish,  "Siguiente" },
            { ELanguage::Italian,  "Avanti" }
        }
    },
    {
        "Common_Select",
        {
            { ELanguage::English,  "Select" },
            { ELanguage::Japanese, "決定" },
            { ELanguage::German,   "Auswählen" },
            { ELanguage::French,   "Sélectionner" },
            { ELanguage::Spanish,  "Seleccionar" },
            { ELanguage::Italian,  "Seleziona" }
        }
    },
    {
        "Common_Back",
        {
            { ELanguage::English,  "Back" },
            { ELanguage::Japanese, "戻る" },
            { ELanguage::German,   "Zurück" },
            { ELanguage::French,   "Retour" },
            { ELanguage::Spanish,  "Atrás" },
            { ELanguage::Italian,  "Indietro" }
        }
    },
    {
        "Common_Quit",
        {
            { ELanguage::English,  "Quit" },
            { ELanguage::Japanese, "やめる" },
            { ELanguage::German,   "Abbrechen" },
            { ELanguage::French,   "Annuler" },
            { ELanguage::Spanish,  "Cancelar" },
            { ELanguage::Italian,  "Annulla" }
        }
    },
    {
        "Common_Cancel",
        {
            { ELanguage::English,  "Cancel" },
            { ELanguage::Japanese, "キャンセル" },
            { ELanguage::German,   "Abbrechen" },
            { ELanguage::French,   "Annuler" },
            { ELanguage::Spanish,  "Cancelar" },
            { ELanguage::Italian,  "Annulla" }
        }
    },
    {
        "Common_Reset",
        {
            { ELanguage::English,  "Reset" },
            { ELanguage::Japanese, "リセット" },
            { ELanguage::German,   "Zurücksetzen" },
            { ELanguage::French,   "Par défaut" },
            { ELanguage::Spanish,  "Restablecer" },
            { ELanguage::Italian,  "Ripristina" }
        }
    },
    {
        "Common_Switch",
        {
            { ELanguage::English,  "Switch" },
            { ELanguage::Japanese, "きりかえ" },
            { ELanguage::German,   "Wechseln" },
            { ELanguage::French,   "Changer" },
            { ELanguage::Spanish,  "Cambiar" },
            { ELanguage::Italian,  "Cambia" }
        }
    },
    {
        "Common_Retry",
        {
            { ELanguage::English,  "Retry" },
            { ELanguage::Japanese, "リトライ" },
            { ELanguage::German,   "Wiederholen" },
            { ELanguage::French,   "Réessayer" },
            { ELanguage::Spanish,  "Reintentar" },
            { ELanguage::Italian,  "Riprova" }
        }
    },
    {
        "Common_ContinueWithoutSaving",
        {
            { ELanguage::English,  "Continue without saving." },
            { ELanguage::Japanese, "セーブせずにゲームを続けます" },
            { ELanguage::German,   "Fortsetzen ohne zu speichern." },
            { ELanguage::French,   "Continuer sans sauvegarder." },
            { ELanguage::Spanish,  "Continuar sin guardar." },
            { ELanguage::Italian,  "Continua senza salvare." }
        }
    },
    {
        "Common_Kibibyte",
        {
            { ELanguage::English, "%2.2f KiB" },
            { ELanguage::French,  "%2.2f Kio" }
        }
    },
    {
        "Common_Mebibyte",
        {
            { ELanguage::English, "%2.2f MiB" },
            { ELanguage::French,  "%2.2f Mio" }
        }
    },
    {
        "Common_Gibibyte",
        {
            { ELanguage::English, "%2.2f GiB" },
            { ELanguage::French,  "%2.2f Gio" }
        }
    },
    {
        "Button_Cancel",
        {
            { ELanguage::English, "${picture(button_b)}${locale(Common_Cancel)}" },
            { ELanguage::Spanish, "${picture(button_b)} ${locale(Common_Cancel)}" }
        }
    },
    {
        "Button_Back",
        {
            { ELanguage::English, "${picture(button_b)}${locale(Common_Back)}" },
            { ELanguage::Spanish, "${picture(button_b)} ${locale(Common_Back)}" }
        }
    },
    {
        "Button_Select",
        {
            { ELanguage::English, "${picture(button_a)}${locale(Common_Select)}" },
            { ELanguage::Spanish, "${picture(button_a)} ${locale(Common_Select)}" },
        }
    },
    {
        "Button_SelectQuit",
        {
            { ELanguage::English, "${picture(button_a)}${locale(Common_Select)}  ${picture(button_b)}${locale(Common_Quit)}" },
            { ELanguage::German,  "${picture(button_a)}${locale(Common_Select)}　　${picture(button_b)}${locale(Common_Quit)}" },
            { ELanguage::Spanish, "${picture(button_a)} ${locale(Common_Select)}  ${picture(button_b)} ${locale(Common_Quit)}" },
        }
    },
    {
        "Button_SelectBack",
        {
            { ELanguage::English, "${picture(button_a)}${locale(Common_Select)}  ${picture(button_b)}${locale(Common_Back)}" },
            { ELanguage::German,  "${picture(button_a)}${locale(Common_Select)}　　${picture(button_b)}${locale(Common_Back)}" },
            { ELanguage::Spanish, "${picture(button_a)} ${locale(Common_Select)}  ${picture(button_b)} ${locale(Common_Back)}" },
        }
    },
    {
        "Button_ResetSelectBack",
        {
            { ELanguage::English, "${picture(button_x)}${locale(Common_Reset)}  ${picture(button_a)}${locale(Common_Select)}  ${picture(button_b)}${locale(Common_Back)}" },
            { ELanguage::German,  "${picture(button_x)}${locale(Common_Reset)}　　${picture(button_a)}${locale(Common_Select)}　　${picture(button_b)}${locale(Common_Back)}" },
            { ELanguage::Spanish, "${picture(button_x)} ${locale(Common_Reset)}  ${picture(button_a)} ${locale(Common_Select)}  ${picture(button_b)} ${locale(Common_Back)}" },
        }
    },
    {
        "Button_GoldMedalsBack",
        {
            { ELanguage::English, "${picture(button_y)}${locale(Achievements_GoldMedals)}  ${picture(button_b)}${locale(Common_Back)}" },
            { ELanguage::German,  "${picture(button_y)}${locale(Achievements_GoldMedals)}　　${picture(button_b)}${locale(Common_Back)}" },
            { ELanguage::Spanish, "${picture(button_y)} ${locale(Achievements_GoldMedals)}  ${picture(button_b)} ${locale(Common_Back)}" }
        }
    },
    {
        "Button_AchievementsBack",
        {
            { ELanguage::English, "${picture(button_y)}${locale(Achievements_Title)}  ${picture(button_b)}${locale(Common_Back)}" },
            { ELanguage::German,  "${picture(button_y)}${locale(Achievements_Title)}　　${picture(button_b)}${locale(Common_Back)}" },
            { ELanguage::Spanish, "${picture(button_y)} ${locale(Achievements_Title)}  ${picture(button_b)} ${locale(Common_Back)}" }
        }
    },
    // The following messages are corrections made in the PS3 version, and should not be changed.
    {
        "PS3_msg_unlock_battle",
        {
            { ELanguage::English,  "Last Episode is now unlocked.\nPlease select the Episode from Single Player." },
            { ELanguage::Japanese, "ラストエピソードが遊べるようになりました！\nシングルプレイヤーからエピソードを選択してください" },
            { ELanguage::German,   "Letzte Episode freigeschaltet.\nBitte wähle die Episode aus dem\nModus Einzelspieler." },
            { ELanguage::French,   "Le Dernier Episode est désormais\ndéverrouillé. Sélectionner l'épisode\ndans le mode Un joueur." },
            { ELanguage::Spanish,  "El Último Episodio ha sido desbloqueado.\nSelecciona el episodio en el modo Un jugador." },
            { ELanguage::Italian,  "Ultimo episodio sbloccato.\nSeleziona l'episodio da Giocatore singolo." }
        }
    },
    {
        "PS3_msg_makenewdata",
        {
            { ELanguage::English,  "Create new Save Data." },
            { ELanguage::Japanese, "新規作成" },
            { ELanguage::German,   "Neue Speicherdaten erstellen." },
            { ELanguage::French,   "Créer des nouvelles données de sauvegarde." },
            { ELanguage::Spanish,  "Crear nuevos datos guardados." },
            { ELanguage::Italian,  "Crea nuovi dati di salvataggio." }
        }
    },
    {
        "PS3_staff0308",
        {
            { ELanguage::English,  "Katsunori Kosuge" }
        }
    },
    {
        "PS3_staff0320",
        {
            { ELanguage::English,  "Digital Media Labo.,inc" }
        }
    },
    {
        "PS3_staff0321",
        {
            { ELanguage::English,  "Polygon Magic,inc." }
        }
    },
    {
        "PS3_staff0709",
        {
            { ELanguage::English,  "Dubbing Production Manager" }
        }
    }
};

std::string& Localise(const std::string_view& key)
{
    auto localeFindResult = g_locale.find(key);

    if (localeFindResult != g_locale.end())
    {
        auto languageFindResult = localeFindResult->second.find(Config::Language);

        if (languageFindResult == localeFindResult->second.end())
            languageFindResult = localeFindResult->second.find(ELanguage::English);

        if (languageFindResult != localeFindResult->second.end())
            return languageFindResult->second;
    }

    return g_localeMissing;
}
