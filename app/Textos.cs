// Textos.cs: everything the window and the GamePad's logo say, in the four languages of GreenU, UForce and WiiForce.
using System;
using System.Collections.Generic;
using System.Globalization;

static class T
{
    public static readonly string[] Codigos = { "es", "en", "pt", "fr" }, Nombres = { "Español", "English", "Português", "Français" };
    public static int Idioma = DeWindows();

    static int DeWindows()
    {
        int i = Array.IndexOf(Codigos, CultureInfo.InstalledUICulture.TwoLetterISOLanguageName);
        return i >= 0 ? i : 1;
    }

    public static string S(string key, params object[] with)
    {
        string s = Todos[key][Idioma];
        return with.Length == 0 ? s : string.Format(CultureInfo.InvariantCulture, s, with);
    }

    public static readonly Dictionary<string, string[]> Todos = new Dictionary<string, string[]>
    {
        // the window
        { "uso", new[] { "Uso", "Use", "Uso", "Utilisation" } },
        { "pantalla", new[] { "Pantalla y mando", "Screen and controller", "Tela e controle", "Écran et manette" } },
        { "pantalla_nota", new[] { "Imagen y sonido de la PC. La pantalla táctil es el ratón.", "The PC's picture and sound. The touch screen is the mouse.", "Imagem e som do PC. A tela de toque é o mouse.", "Image et son du PC. L'écran tactile sert de souris." } },
        { "solo", new[] { "Solo mando", "Controller only", "Só controle", "Manette seule" } },
        { "solo_nota", new[] { "El GamePad muestra el logo del mando. Tócalo para ocultarlo o mostrarlo.", "The GamePad shows the controller's logo. Touch it to hide or show it.", "O GamePad mostra o logo do controle. Toque para ocultar ou mostrar.", "Le GamePad affiche le logo de la manette. Touchez-le pour le masquer ou l'afficher." } },
        { "mando", new[] { "Mando que verán tus juegos", "Controller your games will see", "Controle que seus jogos verão", "Manette que verront vos jeux" } },
        { "giro", new[] { "Con giroscopio", "With gyroscope", "Com giroscópio", "Avec gyroscope" } },
        { "botones", new[] { "Distribución de los botones", "Button layout", "Disposição dos botões", "Disposition des boutons" } },
        { "botones_xbox", new[] { "Por posición: el botón de abajo del GamePad es A.", "By position: the GamePad's bottom button is A.", "Por posição: o botão de baixo do GamePad é A.", "Par position : le bouton du bas du GamePad est A." } },
        { "botones_nintendo", new[] { "Por letra: el botón A del GamePad es A.", "By letter: the GamePad's A button is A.", "Por letra: o botão A do GamePad é A.", "Par lettre : le A du GamePad est A." } },
        { "nombre_xbox", new[] { "Distribución Xbox", "Xbox layout", "Disposição Xbox", "Disposition Xbox" } },
        { "nombre_nintendo", new[] { "Distribución Nintendo", "Nintendo layout", "Disposição Nintendo", "Disposition Nintendo" } },
        { "botones_ps4", new[] { "En PS4 los botones van por posición: B es ✕, A es ○, Y es □ y X es △. El botón TV es el panel táctil.", "On PS4 the buttons go by position: B is ✕, A is ○, Y is □ and X is △. The TV button is the touchpad.", "No PS4 os botões vão por posição: B é ✕, A é ○, Y é □ e X é △. O botão TV é o touchpad.", "Sur PS4, les boutons vont par position : B est ✕, A est ○, Y est □ et X est △. Le bouton TV est le pavé tactile." } },
        { "ip", new[] { "IP del GamePad", "GamePad IP", "IP do GamePad", "IP du GamePad" } },
        { "cambiar_idioma", new[] { "Cambiar idioma", "Change language", "Mudar idioma", "Changer de langue" } },
        // the button
        { "conectar", new[] { "Conectar", "Connect", "Conectar", "Connecter" } },
        { "cancelar", new[] { "Cancelar", "Cancel", "Cancelar", "Annuler" } },
        { "desconectar", new[] { "Desconectar", "Disconnect", "Desconectar", "Déconnecter" } },
        { "desconectando", new[] { "Desconectando…", "Disconnecting…", "Desconectando…", "Déconnexion…" } },
        // the GamePad's state
        { "escribir_ip", new[] { "Escribir la IP", "Enter the IP", "Digitar o IP", "Saisir l'IP" } },
        { "buscar_solo", new[] { "Buscar automáticamente", "Search automatically", "Buscar automaticamente", "Rechercher automatiquement" } },
        { "ip_mal", new[] { "Escribe una IP como 192.168.1.50", "Enter an IP like 192.168.1.50", "Digite um IP como 192.168.1.50", "Saisissez une IP comme 192.168.1.50" } },
        { "ip_otra_red", new[] { "Esa IP no es de la red de esta PC. Revisa que los dos usen el mismo router.", "That IP is not on this PC's network. Check that both use the same router.", "Esse IP não é da rede deste PC. Verifique se os dois usam o mesmo roteador.", "Cette IP n'est pas sur le réseau de ce PC. Vérifiez que les deux utilisent le même routeur." } },
        { "conectando", new[] { "Conectando con {0}…", "Connecting to {0}…", "Conectando a {0}…", "Connexion à {0}…" } },
        { "conectado", new[] { "Conectado", "Connected", "Conectado", "Connecté" } },
        { "logo_visible", new[] { "El GamePad muestra el logo. Tócalo para ocultarlo.", "The GamePad shows the logo. Touch it to hide it.", "O GamePad mostra o logo. Toque para ocultar.", "Le GamePad affiche le logo. Touchez-le pour le masquer." } },
        { "logo_oculto", new[] { "Logo oculto. Toca el GamePad para mostrarlo.", "Logo hidden. Touch the GamePad to show it.", "Logo oculto. Toque no GamePad para mostrar.", "Logo masqué. Touchez le GamePad pour l'afficher." } },
        { "sin_sonido", new[] { "Sin sonido: pon la salida de audio de Windows en 2 canales, 48000 Hz.", "No sound: set the Windows audio output to 2 channels, 48000 Hz.", "Sem som: configure a saída de áudio do Windows em 2 canais, 48000 Hz.", "Pas de son : réglez la sortie audio de Windows sur 2 canaux, 48000 Hz." } },
        { "en_pantalla", new[] { "El GamePad muestra la pantalla de esta PC.", "The GamePad shows this PC's screen.", "O GamePad mostra a tela deste PC.", "Le GamePad affiche l'écran de ce PC." } },
        { "por_ip", new[] { "Conexión por IP", "Connect by IP", "Conexão por IP", "Connexion par IP" } },
        { "por_ip_nota", new[] { "Normalmente no hace falta: el programa encuentra el GamePad solo. Si no lo encuentra, mira su IP en el GamePad: Settings > Network > Wi-Fi y abre tu red. Los dos tienen que estar en la misma red.", "Usually not needed: the program finds the GamePad by itself. If it does not, see its IP on the GamePad: Settings > Network > Wi-Fi, then open your network. Both must be on the same network.", "Normalmente não é preciso: o programa encontra o GamePad sozinho. Se não encontrar, veja o IP no GamePad: Settings > Network > Wi-Fi e abra a sua rede. Os dois precisam estar na mesma rede.", "Normalement inutile : le programme trouve le GamePad tout seul. Sinon, son IP est sur le GamePad : Settings > Network > Wi-Fi, puis ouvrez votre réseau. Les deux doivent être sur le même réseau." } },
        { "encontrado", new[] { "GamePad encontrado", "GamePad found", "GamePad encontrado", "GamePad trouvé" } },
        { "buscando", new[] { "Buscando el GamePad…", "Looking for the GamePad…", "Procurando o GamePad…", "Recherche du GamePad…" } },
        { "abre", new[] { "En el GamePad, abre Stream (botón − del Homebrew Menu) o la app WUP Stream.", "On the GamePad, open Stream (− button in the Homebrew Menu) or the WUP Stream app.", "No GamePad, abra o Stream (botão − do Homebrew Menu) ou o app WUP Stream.", "Sur le GamePad, ouvrez Stream (bouton − du Homebrew Menu) ou l'application WUP Stream." } },
        { "no_detecta", new[] { "No se detecta el GamePad", "GamePad not detected", "GamePad não detectado", "GamePad non détecté" } },
        { "misma_red", new[] { "Asegúrate de que el GamePad y la PC estén en la misma red.", "Make sure the GamePad and the PC are on the same network.", "Verifique se o GamePad e o PC estão na mesma rede.", "Vérifiez que le GamePad et le PC sont sur le même réseau." } },
        { "misma_red_ip", new[] { "Asegúrate de que el GamePad y la PC estén en la misma red (esta PC es {0}).", "Make sure the GamePad and the PC are on the same network (this PC is {0}).", "Verifique se o GamePad e o PC estão na mesma rede (este PC é {0}).", "Vérifiez que le GamePad et le PC sont sur le même réseau (ce PC est {0})." } },
        { "sigo", new[] { "Sigo buscando; también puedes escribir su IP (en el GamePad: Settings > Network > Wi-Fi, abre tu red).", "Still looking; you can also enter its IP (on the GamePad: Settings > Network > Wi-Fi, open your network).", "Ainda procurando; você também pode digitar o IP dele (no GamePad: Settings > Network > Wi-Fi, abra a sua rede).", "La recherche continue ; vous pouvez aussi saisir son IP (sur le GamePad : Settings > Network > Wi-Fi, ouvrez votre réseau)." } },
        // how a session ended
        { "falta_motor", new[] { "Falta wup_motor.exe. Tiene que estar en la misma carpeta que esta aplicación.", "wup_motor.exe is missing. It must be in the same folder as this application.", "Falta o wup_motor.exe. Ele precisa estar na mesma pasta que este aplicativo.", "Il manque wup_motor.exe. Il doit être dans le même dossier que cette application." } },
        { "motor_no_abre", new[] { "No se pudo abrir wup_motor.exe: {0}", "Could not open wup_motor.exe: {0}", "Não foi possível abrir o wup_motor.exe: {0}", "Impossible d'ouvrir wup_motor.exe : {0}" } },
        { "no_responde", new[] { "El GamePad no respondió en {0}.", "The GamePad did not answer at {0}.", "O GamePad não respondeu em {0}.", "Le GamePad n'a pas répondu à {0}." } },
        { "perdido", new[] { "Se perdió la conexión con el GamePad. Vuelve a abrir Stream en él si se cerró.", "The connection to the GamePad was lost. Open Stream on it again if it closed.", "A conexão com o GamePad foi perdida. Abra o Stream nele de novo se ele fechou.", "La connexion au GamePad a été perdue. Rouvrez Stream dessus s'il s'est fermé." } },
        { "perdido_listo", new[] { "Se perdió la conexión, pero el GamePad ya está listo otra vez.", "The connection was lost, but the GamePad is ready again.", "A conexão foi perdida, mas o GamePad já está pronto de novo.", "La connexion a été perdue, mais le GamePad est de nouveau prêt." } },
        { "sin_mando", new[] { "No se pudo crear el mando virtual. Reinicia la PC y conecta otra vez.", "The virtual controller could not be created. Restart the PC and connect again.", "Não foi possível criar o controle virtual. Reinicie o PC e conecte de novo.", "Impossible de créer la manette virtuelle. Redémarrez le PC et reconnectez." } },
        { "mando_quitado", new[] { "Windows quitó el mando virtual. Conecta otra vez.", "Windows removed the virtual controller. Connect again.", "O Windows removeu o controle virtual. Conecte de novo.", "Windows a retiré la manette virtuelle. Reconnectez." } },
        { "sin_pantalla", new[] { "No se pudo capturar la pantalla de la PC. Comprueba que el monitor principal esté encendido y conecta otra vez.", "The PC's screen could not be captured. Check that the main monitor is on and connect again.", "Não foi possível capturar a tela do PC. Verifique se o monitor principal está ligado e conecte de novo.", "Impossible de capturer l'écran du PC. Vérifiez que l'écran principal est allumé et reconnectez." } },
        { "motor_cerrado", new[] { "El motor se cerró de repente (código {0}). El detalle está en «WUP Stream PC.log».", "The engine closed unexpectedly (code {0}). The details are in “WUP Stream PC.log”.", "O motor fechou de repente (código {0}). Os detalhes estão em “WUP Stream PC.log”.", "Le moteur s'est fermé subitement (code {0}). Les détails sont dans « WUP Stream PC.log »." } },
        // ViGEmBus
        { "v_instalar", new[] { "Instalar ViGEmBus", "Install ViGEmBus", "Instalar o ViGEmBus", "Installer ViGEmBus" } },
        { "v_no", new[] { "No instalar", "Don't install", "Não instalar", "Ne pas installer" } },
        { "v_cerrar", new[] { "Cerrar el programa", "Close the program", "Fechar o programa", "Fermer le programme" } },
        { "v_de_nuevo", new[] { "Instalar de nuevo", "Install again", "Instalar de novo", "Réinstaller" } },
        { "v_otra_vez", new[] { "Intentar otra vez", "Try again", "Tentar de novo", "Réessayer" } },
        { "v_falta", new[] { "Falta ViGEmBus", "ViGEmBus is missing", "Falta o ViGEmBus", "ViGEmBus est absent" } },
        { "v_falta_nota", new[] {
            "WUP Stream PC necesita este controlador gratuito para crear el mando de Xbox o PS4 que verán tus juegos.\n\n¿Quieres instalarlo? Se descargará de su página oficial en GitHub (6 MB) y Windows te pedirá permiso de administrador.",
            "WUP Stream PC needs this free driver to create the Xbox or PS4 controller your games will see.\n\nDo you want to install it? It will be downloaded from its official GitHub page (6 MB) and Windows will ask for administrator permission.",
            "O WUP Stream PC precisa deste driver gratuito para criar o controle de Xbox ou PS4 que seus jogos verão.\n\nQuer instalá-lo? Ele será baixado da página oficial no GitHub (6 MB) e o Windows pedirá permissão de administrador.",
            "WUP Stream PC a besoin de ce pilote gratuit pour créer la manette Xbox ou PS4 que verront vos jeux.\n\nVoulez-vous l'installer ? Il sera téléchargé depuis sa page officielle sur GitHub (6 Mo) et Windows demandera l'autorisation d'administrateur." } },
        { "v_sin", new[] { "No se puede usar sin ViGEmBus", "It can't be used without ViGEmBus", "Não dá para usar sem o ViGEmBus", "Inutilisable sans ViGEmBus" } },
        { "v_sin_nota", new[] {
            "Sin este controlador, WUP Stream PC no puede crear el mando y no funciona ninguno de sus modos.\n\nPuedes instalarlo ahora o volver a abrir el programa cuando quieras hacerlo.",
            "Without this driver, WUP Stream PC can't create the controller and none of its modes work.\n\nYou can install it now, or open the program again whenever you want to.",
            "Sem este driver, o WUP Stream PC não consegue criar o controle e nenhum dos modos funciona.\n\nVocê pode instalá-lo agora ou abrir o programa de novo quando quiser.",
            "Sans ce pilote, WUP Stream PC ne peut pas créer la manette et aucun de ses modes ne fonctionne.\n\nVous pouvez l'installer maintenant ou rouvrir le programme quand vous le voudrez." } },
        { "v_mudo", new[] { "ViGEmBus no responde", "ViGEmBus is not responding", "O ViGEmBus não responde", "ViGEmBus ne répond pas" } },
        { "v_mudo_nota", new[] {
            "Está instalado, pero no funciona, y sin él no se puede usar WUP Stream PC. Reinicia la PC. Si sigue igual, instálalo de nuevo.",
            "It is installed but not working, and WUP Stream PC can't be used without it. Restart the PC. If nothing changes, install it again.",
            "Ele está instalado, mas não funciona, e sem ele não dá para usar o WUP Stream PC. Reinicie o PC. Se continuar assim, instale-o de novo.",
            "Il est installé mais ne fonctionne pas, et WUP Stream PC est inutilisable sans lui. Redémarrez le PC. Si rien ne change, réinstallez-le." } },
        { "v_no_instalado", new[] { "ViGEmBus no se instaló", "ViGEmBus was not installed", "O ViGEmBus não foi instalado", "ViGEmBus n'a pas été installé" } },
        { "v_no_instalado_nota", new[] { "{0}\n\nSin ViGEmBus no se puede usar el programa.", "{0}\n\nThe program can't be used without ViGEmBus.", "{0}\n\nSem o ViGEmBus não dá para usar o programa.", "{0}\n\nLe programme est inutilisable sans ViGEmBus." } },
        { "v_descargando", new[] { "Descargando ViGEmBus…", "Downloading ViGEmBus…", "Baixando o ViGEmBus…", "Téléchargement de ViGEmBus…" } },
        { "v_desde", new[] { "Desde github.com/nefarius/ViGEmBus", "From github.com/nefarius/ViGEmBus", "De github.com/nefarius/ViGEmBus", "Depuis github.com/nefarius/ViGEmBus" } },
        { "v_instalando", new[] { "Instalando ViGEmBus…", "Installing ViGEmBus…", "Instalando o ViGEmBus…", "Installation de ViGEmBus…" } },
        { "v_instalando_nota", new[] { "Acepta el permiso que pide Windows y espera a que termine.", "Accept the permission Windows asks for and wait until it finishes.", "Aceite a permissão que o Windows pede e espere terminar.", "Acceptez l'autorisation demandée par Windows et attendez la fin." } },
        { "v_permiso", new[] { "Windows necesita tu permiso de administrador para instalarlo.", "Windows needs your administrator permission to install it.", "O Windows precisa da sua permissão de administrador para instalá-lo.", "Windows a besoin de votre autorisation d'administrateur pour l'installer." } },
        { "v_descarga_mal", new[] { "No se pudo descargar. Revisa la conexión a internet. ({0})", "It could not be downloaded. Check the internet connection. ({0})", "Não foi possível baixar. Verifique a conexão com a internet. ({0})", "Téléchargement impossible. Vérifiez la connexion à Internet. ({0})" } },
        { "v_no_oficial", new[] { "El archivo descargado no coincide con el oficial, así que no lo abrí.", "The downloaded file does not match the official one, so it was not opened.", "O arquivo baixado não é igual ao oficial, por isso não foi aberto.", "Le fichier téléchargé ne correspond pas à l'officiel ; il n'a pas été ouvert." } },
        { "v_error", new[] { "El instalador terminó con un error ({0}).", "The installer ended with an error ({0}).", "O instalador terminou com um erro ({0}).", "Le programme d'installation s'est terminé avec une erreur ({0})." } },
        { "v_grande", new[] { "El archivo es demasiado grande.", "The file is too large.", "O arquivo é grande demais.", "Le fichier est trop volumineux." } },
        { "v_cortada", new[] { "La descarga se cortó.", "The download was interrupted.", "O download foi interrompido.", "Le téléchargement a été interrompu." } },
        { "v_reinicia", new[] { "Reinicia la PC", "Restart the PC", "Reinicie o PC", "Redémarrez le PC" } },
        { "v_reinicia_nota", new[] {
            "ViGEmBus se instaló, pero Windows necesita reiniciar para terminar. Después abre WUP Stream PC de nuevo.",
            "ViGEmBus was installed, but Windows needs to restart to finish. Then open WUP Stream PC again.",
            "O ViGEmBus foi instalado, mas o Windows precisa reiniciar para terminar. Depois abra o WUP Stream PC de novo.",
            "ViGEmBus a été installé, mais Windows doit redémarrer pour terminer. Rouvrez ensuite WUP Stream PC." } },
        { "v_aun_no", new[] { "ViGEmBus todavía no responde", "ViGEmBus is not responding yet", "O ViGEmBus ainda não responde", "ViGEmBus ne répond pas encore" } },
        { "v_aun_no_nota", new[] {
            "El instalador terminó, pero el controlador no funciona todavía. Reinicia la PC y abre WUP Stream PC de nuevo. Si sigue igual, instálalo otra vez.",
            "The installer finished, but the driver is not working yet. Restart the PC and open WUP Stream PC again. If nothing changes, install it again.",
            "O instalador terminou, mas o driver ainda não funciona. Reinicie o PC e abra o WUP Stream PC de novo. Se continuar assim, instale-o outra vez.",
            "L'installation est terminée, mais le pilote ne fonctionne pas encore. Redémarrez le PC et rouvrez WUP Stream PC. Si rien ne change, réinstallez-le." } },
        // on the GamePad
        { "g_xbox", new[] { "Mando de Xbox 360", "Xbox 360 controller", "Controle de Xbox 360", "Manette Xbox 360" } },
        { "g_ps4", new[] { "Mando de PS4", "PS4 controller", "Controle de PS4", "Manette PS4" } },
        { "g_toca", new[] { "Toca la pantalla para ocultar o mostrar el logo", "Touch the screen to hide or show the logo", "Toque na tela para ocultar ou mostrar o logo", "Touchez l'écran pour masquer ou afficher le logo" } },
    };
}
