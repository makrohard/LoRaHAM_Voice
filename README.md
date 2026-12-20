![LoRaHAM_Pi](https://github.com/LoRaHAM/LoRaHAM_Pi/blob/main/LoRaHAM_logo.png?raw=true)

# LoRaHAM_Voice (english) - Speech over LoRa (Codec 2)

LoRaHAM_Voice is a software for the LoRaHAM_Pi hardware upgrade project and LoRaHAM modules for amateur radio operators, enabling high-power LoRa operation with long range on a single-board computer. The daemon is a device driver that allows users (without any hardware programming knowledge) to easily operate the system.

First code for the LoRaHAM Pi hardware | https://www.loraham.de/produkt/loraham-pi/

U need an Audio-Adapter with Microphone and Speaker or an BT-Headset! Not all Headsets will support bei RPi OS. ML18 works, EOTE14 not (both tested)

<img src="https://github.com/LoRaHAM/LoRaHAM_Pi/blob/main/LoRaHAM_P1_3.jpg" alt="LoRaHAM_Pi" width="300" height="auto"><img src="https://github.com/LoRaHAM/LoRaHAM_Ressources/blob/main/LoRaHAM_Cartridge_for_pi500.png" alt="LoRaHAM Cartridge" width="300" height="auto">

* Raspberry Pi 3/4/5
* Raspbian Image on RPi
* LoRaHAM_Daemon | https://github.com/LoRaHAM/LoRaHAM_Daemon

# Need follow parts on the Raspberry Pi image:

    1st: The Daemon:
    https://github.com/LoRaHAM/LoRaHAM_Daemon

    2nd:
    sudo apt update
    sudo apt install libcodec2-dev -y
    sudo apt install libasound2-dev -y
    sudo apt install libgtk-3-dev -y
    sudo apt install libncurses5-dev -y
     
    git clone https://github.com/LoRaHAM/LoRaHAM_Voice ~/LoRaHAM/voice


# Compile instruction
loraham_voice:

    cd ~/LoRaHAM/voice
    gcc -o loraham_voice loraham_voice.c `pkg-config --cflags --libs gtk+-3.0` -lcodec2 -lasound -lncurses -lpthread -lm


# Use instructions:
1. first run the LoRaHAM Daemon because this is the interface between hardware (LoRaHAM_Pi HAT or LoRaHAM Cartridge) and users programm
2. then the LoRaHAM Voice 

1. ./loraham_daemon
2. ./loraham_voice

Daemon can also run as real daemon (parameter -d):
1. ./loraham_daemon -d

if you dont run loraham_daemon as a daemon, you see all traffic on your terminal!

Voice options:

     ./loraham_voice        (Auto: GUI wenn DISPLAY gesetzt)
     ./loraham_voice --cli   (CLI erzwingen)
     ./loraham_voice --gui   (GUI erzwingen)
     ./loraham_voice --data-socket PATH --conf-socket PATH
     ./loraham_voice --help

## Usage
`--data-socket PATH` and `--conf-socket PATH` give the daemon's data and CONF socket. A given path is used as is;
without it, the socket of `active_band` in `/run/loraham` is used (`lora433.sock`, `loraconf433.sock` and the 868
names), no longer one in `/tmp`: for a daemon started by hand in another folder (its `LORAHAM_SOCKET_DIR`), name both.
With either option the band is fixed by its sockets: the band toggle in the settings is off, and `active_band` only
selects the LoRa parameter set, so give the band of those sockets. An empty or missing path, a path of 108 bytes or
more and an unknown argument are refused with exit 1. That includes GTK's own options such as `--display=:0`: the GUI
finds its display through `DISPLAY` or `WAYLAND_DISPLAY`, as before.

If the daemon is not reachable at start, the app says so and does not connect later: start the daemon, then the app.

Opening the settings or quitting while talking ends the transmission first. Both can take a moment while the remaining
packets are handed to the daemon on a best-effort basis.

### 868 MHz band
The app runs on 433 MHz only unless it is built with `-DLORAHAM_VOICE_868` (add it to the `gcc` line). Without it the
band is fixed to 433 (`active_band` is 0 after loading, even if the file says 1), the `868_*` keys are neither read nor
written, and the settings show no 868 rows or tab. With it, both bands work as before.

Tests: `./run_tests.sh` (needs the build packages above; no display, terminal or audio device: the socket-option test
with `-DLORAHAM_VOICE_868`, `tests/test_868_off.c` without it, and both binaries built both ways), and the GUI's
test (band combo, talk key, settings while talking) `xvfb-run -a ./run_tests.sh gui` (needs a display: Xvfb; it runs in
both builds).
 
Example:

     ./loraham_voice 
 
# Background information
loraham_voice uses 4 IPC (inter process communication) UNIX-Sockets for two LoRa-Bands:

    - DATA868_SOCKET "/run/loraham/lora868.sock"
    - DATA433_SOCKET "/run/loraham/lora433.sock"
    - CONF868_SOCKET "/run/loraham/loraconf868.sock"
    - CONF433_SOCKET "/run/loraham/loraconf433.sock"
    
After start, you will see an overview of usable audio devices. 
Use "pulse" for pulse-audio

<img src="https://github.com/LoRaHAM/LoRaHAM_Voice/blob/main/Screenshot_LoRaHAM_Voice.png" alt="LoRaHAM_Voice mainscreen" width="300" height="auto"><img src="https://github.com/LoRaHAM/LoRaHAM_Voice/blob/main/Screenshot_LoRaHAM_Voice_devices.png" alt="LoRaHAM_Voice audio" width="300" height="auto">

# Warnings
This code is provided at your own risk and responsibility. This code is experimental.
For radio amateur or laboratory use only.

# Credits and license

    Copyright (c) 2020-2026 Alexander Walter
    Licensed under GPL v3 (text)
    Maintained by Alexander Walter 
    
This project is licensed under the **GNU General Public License v3**. See
[the licence text](https://www.gnu.org/licenses/gpl-3.0.html).

    * **Warranty:** Software is provided "as is", without warranty of any kind.

![LoRaHAM_Pi](https://github.com/LoRaHAM/LoRaHAM_Pi/blob/main/LoRaHAM_logo.png?raw=true)

# LoRaHAM_Voice (deutsch) - Speech over LoRa (Codec 2)

LoRaHAM_Voice ist eine Software für das LoRaHAM_Pi-Hardware-Upgrade-Projekt und LoRaHAM-Module für Funkamateure, die einen leistungsstarken LoRa-Betrieb mit großer Reichweite auf einem Einplatinencomputer ermöglicht. Der Daemon ist ein Gerätetreiber, der es Benutzern (ohne jegliche Kenntnisse in der Hardwareprogrammierung) ermöglicht, das System einfach zu bedienen.

Erster Code für die LoRaHAM Pi Hardware | https://www.loraham.de/produkt/loraham-pi/

Sie benötigen einen Audioadapter mit Mikrofon und Lautsprecher oder ein Bluetooth-Headset! Nicht alle Headsets werden von RPi OS unterstützt. Das ML18 funktioniert, das EOTE14 hingegen nicht (beide getestet).

<img src="https://github.com/LoRaHAM/LoRaHAM_Pi/blob/main/LoRaHAM_P1_3.jpg" alt="LoRaHAM_Pi" width="300" height="auto"><img src="https://github.com/LoRaHAM/LoRaHAM_Ressources/blob/main/LoRaHAM_Cartridge_for_pi500.png" alt="LoRaHAM Cartridge" width="300" height="auto">

* Raspberry Pi 3/4/5
* Raspbian Image auf RPi
* LoRaHAM_Daemon | https://github.com/LoRaHAM/LoRaHAM_Daemon
 
    
# Anderenfalls werden folgende Pakete auf dem Raspberry Pi Image benötigt:

    1.:
    https://github.com/LoRaHAM/LoRaHAM_Daemon
    
    2.:
    sudo apt update
    sudo apt install libcodec2-dev -y
    sudo apt install libasound2-dev -y
    sudo apt install libgtk-3-dev -y
    sudo apt install libncurses5-dev -y
     
    git clone https://github.com/LoRaHAM/LoRaHAM_Voice ~/LoRaHAM/voice
    

# Kompilieranweisung
loraham_voice:

    cd ~/LoRaHAM/voice
    gcc -o loraham_voice loraham_voice.c `pkg-config --cflags --libs gtk+-3.0` -lcodec2 -lasound -lncurses -lpthread -lm

    
# Bedienungsanleitung:
1. Zuerst den LoRaHAM Daemon starten, da dies die Schnittstelle zwischen der Hardware (LoRaHAM_Pi HAT oder LoRaHAM Cartridge) und dem Benutzerprogramm ist.
2. Dann das LoRaHAM Voice 

1. ./loraham_daemon
2. ./loraham_voice

Daemon kann auch als echter Daemon laufen (Parameter -d):

1. ./loraham_daemon -d

Wenn Sie loraham_daemon nicht als Daemon ausführen, sehen Sie den gesamten Datenverkehr in Ihrem Terminal!

Voice Optionen:

     ./loraham_voice        (Auto: GUI wenn DISPLAY gesetzt)
     ./loraham_voice --cli   (CLI erzwingen)
     ./loraham_voice --gui   (GUI erzwingen)
     ./loraham_voice --data-socket PFAD --conf-socket PFAD
     ./loraham_voice --help

`--data-socket` und `--conf-socket` geben den Daten- und den CONF-Socket des Daemons vor; ohne sie gilt der Socket von
`active_band` in `/run/loraham`, nicht mehr in `/tmp`: Für einen von Hand gestarteten Daemon in einem anderen Ordner
(sein `LORAHAM_SOCKET_DIR`) beide angeben. Mit einer der beiden Optionen ist das Band durch die Sockets fest: der Band-Wechsel in den
Einstellungen ist aus. Ein leerer oder fehlender Pfad, ein Pfad ab 108 Bytes und ein unbekanntes Argument enden mit
Exit 1, auch GTK-eigene Optionen wie `--display=:0` (das Display kommt wie bisher aus `DISPLAY` oder
`WAYLAND_DISPLAY`). Ist der Daemon beim Start nicht erreichbar, meldet die App das und verbindet sich nicht später neu: erst den
Daemon, dann die App starten.

Wer beim Sprechen die Einstellungen öffnet oder die App beendet, beendet zuerst die Aussendung. Beides kann einen Moment
dauern, während die verbleibenden Pakete nach Möglichkeit an den Daemon übergeben werden.

Das 868-MHz-Band ist nur mit `-DLORAHAM_VOICE_868` in der `gcc`-Zeile eingebaut. Ohne den Schalter läuft die App nur
auf 433 MHz: `active_band` ist nach dem Laden 0, die `868_*`-Schlüssel werden weder gelesen noch geschrieben, und die
Einstellungen zeigen keine 868-Zeilen und keinen 868-Reiter. Mit dem Schalter arbeiten beide Bänder wie bisher.

Beispiel:

     ./loraham_voice
 
# Hintergrundinformationen
loraham_voice verwendet 4 IPC (Inter-Process Communication) UNIX-Sockets für zwei LoRa-Bänder:

    - DATA868_SOCKET "/run/loraham/lora868.sock"
    - DATA433_SOCKET "/run/loraham/lora433.sock"
    - CONF868_SOCKET "/run/loraham/loraconf868.sock"
    - CONF433_SOCKET "/run/loraham/loraconf433.sock"

    
Nach dem Start sehen Sie die Auswahl der Audiogeräte.
Verwenden Sie "pulse" für pulse-audio

<img src="https://github.com/LoRaHAM/LoRaHAM_Voice/blob/main/Screenshot_LoRaHAM_Voice.png" alt="LoRaHAM_Voice mainscreen" width="300" height="auto"><img src="https://github.com/LoRaHAM/LoRaHAM_Voice/blob/main/Screenshot_LoRaHAM_Voice_devices.png" alt="LoRaHAM_Voice audio" width="300" height="auto">
    

# Warnungen
Dieser Code wird auf eigenes Risiko und eigene Verantwortung zur Verfügung gestellt. Dieser Code ist experimentell.
Er ist nur für Funkamateure oder Labore geeignet.

# Credits und Lizenz

    Copyright (c) 2020-2025 Alexander Walter
    Licensed under GPL v3 (text)
    Maintained by Alexander Walter 
    
Dieses Projekt steht unter der **GNU General Public License v3**. Siehe
[den Lizenztext](https://www.gnu.org/licenses/gpl-3.0.html).

    * **Haftung:** Die Software wird "wie besehen" bereitgestellt, ohne jegliche Gewährleistung.
