# 1.17.1 – Lokaler Server-Fallback

- Die Firmware verwendet `http://192.168.178.225:8080` als lokalen Fallback,
  auch bei bereits gespeicherten Netzwerkprofilen.

# 1.17.0 – Elternaufsicht

- Tägliche Gerätesperre in Berliner Zeit mit Hinweisen im Avatarbereich
  15, 5 und 1 Minute vor dem Wechsel in den Chill-Modus.
- Manuelle Sofortsperre bis zur Entriegelung im Homeserver. Sobald keine
  Sperre mehr greift, zeigt LEAP den Home-Bildschirm.
- Zuerst den Homeserver mit der Elternaufsicht aktualisieren.

# 1.16.1 – Roulette mit LEAP-Seitenleiste

- Avatar und Uhr bleiben beim Roulette sichtbar. Der Radausschnitt zeigt eine Kugellaufbahn.
- Ein einzelnes LEAP kann am Online-Tisch ab Home Server 1.15.1 direkt spielen.

# 1.16.0 – Roulette

- Europäisches Roulette mit kompaktem Radausschnitt links, Setzfeld und Chipwahl.
- Solo funktioniert offline. Das lokale Guthaben lässt sich per Menü zurücksetzen.
- Zwei bis vier LEAPs teilen einen Tisch. Der Home Server bestimmt die Gewinnzahl und rechnet die Einsätze ab.
- Freigabe pro Gerät ab Home Server 1.15.0.

# 1.15.0 – Kipp & Kork

- Offline-Wassersortierspiel mit drei Schwierigkeitsgraden und je 30 Rätseln.
- Gießen und Verkorken sind animiert. Die Steuerung nutzt den rechten Schalter.
- Laufende Runden und Rückgängig-Schritte werden je Schwierigkeit lokal gespeichert.
- Freigabe pro Gerät ab Home Server 1.14.0.

# 1.14.0 – Würfeln

- Offline unter „Spiele“ mit ein bis fünf W6, W3, Lotti Karotti, Münze,
  sechs Farben sowie W4, W8, W10, W12 und W20.
- Ein Tastendruck startet den Wurf. Die Würfel rollen wie in Pfützenpost aus
  und halten nacheinander an. Ab zwei Würfeln lassen sich einzelne Ergebnisse
  festhalten und die übrigen beliebig oft erneut würfeln. Die Anzeige zeigt
  die Summe aller Würfel.
- Freigabe pro Gerät ab Homeserver 1.13.0.

# 1.12.0 – Minesweeper und Breakout

- Minesweeper mit drei Feldgrößen, sicherem ersten Zug und Fahnen am linken Schalter.
- Breakout mit drei ansteigenden Tempostufen, drei Leben und Pause.
- Beide Einzelspiele lassen sich ab Homeserver 1.11.0 pro Gerät aktivieren und
  sind nach der Synchronisierung offline spielbar.

# 1.11.1 – Übersichtlicher Netzplan für Rangierwerk

- Ruhige Kartenansicht mit horizontalen Hauptgleisen, diagonalen Abzweigen und runden Kehrschleifen.
- Eng gekuppelte Züge mit Wagen und Lokomotiven, die sich entlang der dargestellten Gleise drehen.
- Güter, Ziele und Weichen sind mit einfachen Formen und dezenten Farben markiert.

# 1.11.0 – Rangierwerk

- Neuer Güterbahnhof mit Offline-Einzelspiel, vier Schwierigkeitsstufen und frei wählbarer Dauer.
- Kooperativer Bahnhof für vier Loks mit Gerätefarben, gemeinsamen Aufträgen und Kartenwechsel über den Homeserver.
- Prozedurale Gleispläne, Schieben und Ziehen, gezieltes Entkuppeln und Nachschub.

# 1.10.0 – Fallblöcke im Hochformat

- Offline-Einzelspiel auf 10 × 20 Feldern mit Stein-Vorschau, Landemarkierung,
  steigendem Tempo und lokalem Rekord.
- Beim Öffnen wechselt die Anzeige ins Hochformat mit Uhrzeit und Avatar oben.
  Der rechte Schalter liegt unten. Seine bisherige Richtung Unten schiebt
  den Stein nach links. Beim Verlassen erscheint wieder das Querformat.
- Freigabe pro Gerät über die Spiele-Rubrik im Homeserver 1.9.0.

# 1.9.3 – Seitenavatare und Ruhezeit

- Die Lernwelt lädt `data/pet/pagestatics/learning.png` aus dem ausgewählten
  Avatarpaket. Mein Zimmer, Radio und Podcasts verwenden eigene Seitenbilder.
- Die Vollbildszene der Ruhezeit zeigt keinen Avatar. Benachrichtigungen werden
  weiterhin eingeblendet.

# 1.9.2 – Deutlich größerer Lesekatalog

- 271 Silben und 349 explizit gegliederte Wörter statt 72 Silben und 29 Wörtern.
  Alle bisherigen Einträge behalten ihre Schwierigkeitsstufe. Neue Inhalte aus
  Alltag, Familie, Schule, Natur, Tierwelt, Essen und Verkehr.
- Weitere Runden führen bei fester Reihenfolge durch den gesamten Katalog;
  getrennte Positionen je Modus/Stufe und normaler/Wiederholungsrunde.
- Statische Worttabelle im Flash und reservierte Übungslisten vermeiden eine
  große temporäre Objektliste auf dem ESP32-Taskstack. Merkliste und eigene
  Inhalte nutzen weiterhin die vorhandenen Mechanismen.

# 1.9.1 – Glattere Übungsschrift im SilbenTrainer

- Große Silben und Wörter verwenden Noto Sans Regular als native Schriftbitmaps
  statt der vergrößerten 6×8-Pixelschrift. Die maximale Großbuchstabenhöhe bleibt
  42 Pixel; lange Wörter nutzen die größte passende vorbereitete Größe.
- Silbenfarben, Trennstriche und Umlaute bleiben erhalten. Die UI-Schrift bleibt
  für Menüs und Hinweise aktiv. Keine neue Gerätebibliothek nötig.
- Geprüfte Schriftquelle, Lizenz und reproduzierbarer Generator liegen bei.

# 1.9.0 – Lernwelt und SilbenTrainer

- Neue konfigurierbare Lernwelt mit Buchsymbol; Mathe-Labor aus Spiele verschoben,
  bestehende Engine, Zielzahlen und gespeicherte Daten bleiben erhalten.
- SilbenTrainer mit drei Lesemodi, expliziten deutschen Silbendaten, großen
  Buchstaben, sichtbarer/farbiger Trennung, Aufgabengeschichte und 10/15er-Runden.
- Zufall/feste Reihenfolge, optional 5/10/15 Sekunden Wechsel, bis 32 persistente
  Merkeinträge und eigene Inhalte über den bestehenden Konfigurations-Sync.
- Homeserver 1.8.0 (Migration 0026) zuerst aktualisieren. Keine neuen Libraries.

# 1.7.1 – Große Podcast-Metadaten und leise Lautstärke

- Deklariertes ID3v2.2/v2.3/v2.4 vor Audio schrittweise überspringen, inklusive
  großer Coverbilder, weiterer führender Tags und optionalem v2.4-Footer.
  Die 128-KiB-Grenze für unerkannte Daten bleibt; ungültige/trunkierte Metadaten
  erhalten einen eigenen Status. Byte-Offsets für Seek bleiben korrekt.
- Reale CheckPod-Dateien besitzen etwa 164–249 kB ID3-Metadaten; logo! etwa 45 B.
  Regressionen prüfen große Tags, eingebettete MP3-Muster, langsame Übertragung,
  Seek, Abbruch und unvollständige Daten.
- Lautstärke 0–10 in Einerschritten, darüber fünf; beide Audioseiten und
  Einstellungen teilen sich die Regelung. 0 bleibt aus, NVS-Werte bleiben erhalten.

# 1.7.0 – Podcasts Stufe 1 und gemeinsame Audiosteuerung

- Podcast-Kanäle, seitenweise Episodenlisten und Wiedergabe auf einer LEAP-Seite;
  Gerätefreigaben, Resume, Pause, ±15/30 Sekunden, Folgenwechsel und Auto-Weiter.
- Gemeinsamer MP3-/I²S-Pfad, persistente Lautstärke links Hoch/Runter und identischer
  vertikaler Balken; Radio-Sender rechts Hoch/Runter, Mitte Pause/Weiter.
- Lokales Fortschrittsjournal, wiederholbare Uploads und begrenzter Metadaten-Cache.
- Samplebasierte VBR-Sprünge mit geprüftem HTTP Range und Decode-Fallback,
  reguläres EOF mit Puffer-Ausgabe und Schutz vor Abschluss durch Sprung ans Ende.
- Host-/Serververtragstests, echte MP3-Fixtures und ESP32-S3-Builds;
  Details und Hardware-Abnahme in docs/podcasts-validation.md.

# 1.6.4 – Radio nach 30 Minuten Inaktivität beenden

- Radio bleibt bis zu 30 Minuten ohne Bedienung geöffnet. Danach Wechsel zur
  Home-Seite und Stop über den bestehenden Radio-Seitenlebenszyklus.
- Eigene Frist ab Öffnen der Radio-Seite; Tastenbedienung startet sie neu.
  Benachrichtigungen verlängern die Radio-Frist nicht und wechseln die Seite
  während Radio nicht automatisch. Die normale Display-Abdunklung bleibt aktiv.
- Die automatische Drei-Minuten-Sperre gilt für andere Seiten weiter. Ist Home
  für das Gerät deaktiviert, endet Radio im Menü statt eine gesperrte Seite zu öffnen.
- Native Grenz-/Überlauf-/Wiedereintrittstests und Regressionen der bisherigen
  Ruhezeit-/Benachrichtigungspolitik.

# 1.6.3 – Internen RAM für Netzwerk freihalten

- PNG-/JPEG-Arbeitsbereiche nach PSRAM verschieben und erst nach PSRAM-Start
  initialisieren. Mutex und permanente Wiederverwendung bleiben erhalten;
  unvollständige Allokation wird freigegeben und als Speicherfehler gemeldet.
- Chat-Empfangsqueue mit 16 Einträgen in PSRAM; passende FreeRTOS-Caps-Freigabe
  bei fehlgeschlagenem Start. Queue-Kapazität und Backpressure bleiben erhalten.
- TLS-Client nur für HTTPS erzeugen, damit reine HTTP-Aufrufe weniger internen
  Heap benötigen. HEALTH zeigt zusätzlich den größten freien internen Block.
- Build: statische RAM-Belegung 165.708 → 96.020 B (−69.688 B); zusätzlich
  16.640 B Queue-Nutzdaten aus dem internen Heap verlagert. Firmware-Binary
  1.782.272 B (+752 B gegenüber 1.6.2).
- Native Regressionen einschließlich echter PNGdec-/JPEGDEC-Dekodierung,
  transparenter Avatare, Speicherfehler, Chat-Backpressure und TLS-Lebensdauer.

# 1.6.2 – Firmwaremeldung vor Sync-Wiederaufnahme

- Check-in mit der tatsächlich laufenden Firmware vor ausstehenden OTA-/Sync-
  Meldungen; ein alter Lauf blockiert die Versionsanzeige nicht mehr zusätzlich.
- Asset-Sync nach einem USB-Versionswechsel durch einen frischen Plan ersetzen.
  Gleiche Firmware und passendes Inventar dürfen weiterhin wiederaufnehmen;
  Aufräumen und OTA-Bestätigung benötigen unverändert Serverfreigaben.
- HTTP-Logs zeigen Zielhost/Port/TLS, API-Pfad, Laufzeit und bei Fehlern
  HTTPClient-Text, Socket-errno, TLS-Code, Gerätezeit und Heap. Query-Parameter
  werden ausgelassen. Negative Verbindungsfehler werden nicht mehr als
  vermeintliches JSON-Größenproblem beschrieben.
- Exponentiellen Sync-Backoff auch beim Wechsel des Server-Kandidaten erhalten.
- Bei bereits in 1.6.0 blockiertem OTA ist einmaliges Flashen per USB nötig,
  damit das Gerät den korrigierten Ablauf verwenden kann.

# 1.6.1 – Radio-Verbindungsdiagnose

- Serielle `[RADIO]`-Diagnosen bei normalem Core-Debug-Level: DNS, HTTP-Status,
  TLS-Fehler, Gerätezeit, Speicher, Redirects, Daten-/Frame-Zähler und Abbruchgrund.
  URL-Pfade und Query-Parameter werden nicht ausgegeben.
- Radio meldet DNS-, TLS- und HTTP-Fehler getrennt; HTTP-Statuscode am Display.
- Verbindungs-/HTTP-Antwortbudget 8 Sekunden und TLS-Handshake 10 Sekunden statt
  1,5/0,5/2 Sekunden. Verarbeitung bleibt im separaten Radio-Task.
- Tests des tatsächlichen Streaming-Workers mit deterministischen HTTP-/TLS-/DNS-
  Fakes prüfen Fehler, verzögerte Antworten, Sitzungswechsel und Freigabe aller Puffer.
- Eine konkrete Ursache des gemeldeten Ausfalls ist ohne Geräte-Log noch nicht
  bestätigt; die neue Version macht sie nachvollziehbar. Zertifikatsprüfung bleibt aktiv.

# 1.6.0 – Internetradio

- Radio-Seite mit unverändertem Avatar-/Statusbereich, Senderwahl und Lautstärke.
- MP3-only minimp3, HTTP/HTTPS, Redirects, ICY und PSRAM-Audiopuffer.
- Wiedergabe nur auf der sichtbaren Radio-Seite; sofortige Sitzungsinvalidierung
  bei Seitenwechsel, Sperre, Freigabeänderung und OTA.
- Zentrale Sender und gerätespezifische Freigaben über die bestehende Konfiguration
  des Homeservers 1.6.0 (Migration 0024). Zuerst Server aktualisieren.
- Native MP3-/Transport-/Snapshot-Regressionen; Speicher- und Buildvergleich in
  `docs/radio-validation.md`.

# 1.5.2 – Vier Gewinnt im Multiplayer

- Multiplayer zusätzlich zu den bisherigen Solo-Schwierigkeitsstufen.
- Mehrere gleichzeitige Zweierpartien, automatische Suche für 30 Sekunden und
  Rückkehr ins Spielemenü ohne Mitspieler. 30 Sekunden pro Zug.
- Geräteakzentfarben mit Punkt/Kreuz; serverbestätigtes Feld, Verbindungsprüfung,
  30 Sekunden Pause bei Abbruch und gemeinsame Revanche mit Startspielerwechsel.
- Benötigt den Vier-Gewinnt-Endpunkt im Homeserver; zuerst Server aktualisieren
  und danach die Gerätekonfiguration synchronisieren. Keine Datenbankmigration.

# 1.5.1 – Bunte Kachel für Home-Assistant-Szenen

- Optionale Szene pro Lampe im Homeserver pflegen; bei Zuordnung erscheint eine
  bunte Kachel in der direkten Links-/Rechts-Farbwahl, ebenfalls mit 1 s Pause.
- Der Server ruft ausschließlich die zugeordnete Szene über `scene.turn_on` auf.
  Annas Lichterkette erhält `scene.anna_lichterkette_szene`; bestehende eigene
  Szenenzuordnungen, Lampen und Temperaturgrenzen bleiben erhalten.
- Rückkehr zu einer festen Farbe oder Aus sendet einen expliziten Lichtbefehl,
  auch wenn HA noch den Zustand von vor der Szene meldet. Keine Szenenwiederholung.
- Die Anzeige „Szene gesendet“ bestätigt den Aufruf, keinen aus HA ausgelesenen
  Tuya-Modus. Zuerst Homeserver 1.5.1 mit Migration 0023, dann Firmware 1.5.1.

# 1.5.0-beta.2 – Zimmerauswahl mit einer Sekunde Eingabepause

- Temperatur lokal in 1-°C-Schritten vorwählen; nach einer Sekunde ohne weitere
  Änderung wird ein absoluter Sollwert gesendet. Zwischenabfragen und laufende
  Übertragungen überschreiben die neue Auswahl nicht.
- Direkte Farbkachel je Lampe: links/rechts wechselt zwischen Schwarz (Aus) und
  zehn Farben, darunter neu Orange, Rosa, Türkis und Hellblau. Keine Bestätigung
  per Mitteltaste nötig; auch Lichtauswahl wird nach einer Sekunde übernommen.
- Vorschau und unbestätigte Werte bleiben sichtbar; Offline-Änderungen werden
  verworfen, fehlgeschlagene Befehle nicht automatisch wiederholt.
- Benötigt Homeserver und Firmware 1.5.0-beta.2; zuerst den Server aktualisieren.
  Keine Datenbankmigration erforderlich.

# 1.5.0-beta.1 – Home Assistant: Mein Zimmer

- Neue Seite „Mein Zimmer“: Heizung −/+1 °C, bis zu zwei Lampen einzeln aus/an
  und feste RGB-Farben über die vorhandenen Richtungsschalter.
- Live-Zustand im RAM, Offline-/Frischesperre, ein ausstehender Befehl ohne
  Wiederholung und ohne gespeicherte Offline-Aufträge.
- Erfordert die neue Zimmer-API des Homeservers. Gemeinsame Heizungen und
  Temperaturgrenzen werden dort geprüft; HA-Zugangsdaten bleiben am Server.

# 1.4.1 – OTA-Dateiversion verbindlich prüfen

- Eindeutige eingebettete LEAP-Dateiversion aus derselben Quelle wie Bootbanner
  und Sync-Reports. Download-Versionsabgleich vor Wechsel des Boot-Slots.
- Pending-Image wird bei abweichender Journal-Zielversion nicht bestätigt;
  bereits gültige Fallback-Firmware bleibt startfähig.
- Build prüft die eingebettete Version und erzeugt ein versioniertes Paket mit
  `firmware.json` und SHA-256-Datei; OTA-Logs zeigen laufende und erwartete Version.
- Native Tests führen den echten OTA-Ablauf mit Partition-/Transport-Fakes aus.

# 1.4.0 – Größeres Snake-Spielfeld und Spielestatus

- Solo- und Multiplayer-Snake auf 53×16 Felder mit quadratischen 6-Pixel-Zellen
  vergrößert. Gemeinsame Geometriekonstanten für Regeln, Decoder und Zeichnung.
- Decoder und Zustandsspeicher unterstützen 848 Felder; Randpositionen, volle
  Arena und Displaygrenzen sind getestet. Kopfmarkierungen bleiben unterscheidbar.
- Beim Beitritt wird die neue Spielfeldversion bestätigt. Ältere Homeserver mit
  40×13 Feldern bleiben während des Umstiegs unterstützt.
- Zum Umstieg zuerst diese Firmware, danach Homeserver 1.4.0 installieren.

# 1.4.0-beta.2 – Snake-Verbindung und Akzentfarbe

- Behebt „Homeserver nicht erreichbar“ unmittelbar nach einer gültigen
  Multiplayer-Antwort: Die Timeout-Prüfung verwendet jetzt die Uhrzeit nach
  `socket.loop()`, damit ein späterer Callback-Zeitstempel nicht unterläuft.
- Die Snake-Modus-/Geschwindigkeitswahl nutzt die konfigurierte Akzentfarbe
  und die gemeinsame Kontrastfunktion für lesbare Schrift.
- Regressionstests für verzögerte Netzwerk-Callbacks, fortlaufende Zustände,
  echte Inaktivität, `millis()`-Überlauf und alle vier Menüoptionen bei drei Farben.
- Kompatibel mit Homeserver 1.4.0-beta.1; keine Server- oder NVS-Änderung.

# 1.4.0-beta.1 – Kooperatives Multiplayer-Snake

- Zusätzliche Multiplayer-Auswahl im vorhandenen Snake-Menü; Solo-Geschwindigkeiten
  und Rekord bleiben erhalten. Benötigt Homeserver 1.4.0-beta.1.
- Lobby mit lokalen 80px-Spieleavataren und Akzentlinien; gemeinsame Arena,
  Teamziel, Restzeit, markierte Köpfe und gemeinsame Ergebnisse.
- Separater WLAN/WebSocket-Worker mit begrenzten Queues, vollständiger
  Neusynchronisierung, Eingabesequenzen, Reconnect und verständlichem Timeout.
- Keine zusätzliche Bibliothek und keine Änderung der Geräte-NVS-Konfiguration.
- Protokoll und noch erforderliche Hardware-Abnahme: `docs/snake-multiplayer.md`.

# 1.3.3 – Seitenavatare für Finanzen und Zeit

- Die Seiten `finance` (Finanzen) und `time` (Zeit) verwenden jetzt
  `data/pet/pagestatics/finanzen.png` bzw. `data/pet/pagestatics/zeit.png`
  aus dem zugewiesenen Avatarpaket, analog zu den anderen Seiten.
- Äußere Uploadordner und der Rückfall auf `home.png` bzw. einen statischen
  Idle-Frame bei älteren Paketen bleiben unterstützt.

# 1.3.2 – OTA-Erststart mit fehlendem Netzwerk-Namespace

- Behebt sofortigen Rollback beim OTA-Update von 1.2.x: Der neue Namespace
  `leap-network` wird vor der ersten Profilmigration lesend/schreibend geöffnet.
  ESP-IDF kann einen noch fehlenden Namespace nicht nur lesend öffnen.
- Ursprüngliche Gerätekonfiguration und vorhandene Netzwerkprofile bleiben
  erhalten. Ungültige bestehende Profile werden weiterhin nicht überschrieben;
  fehlgeschlagene Erst-Speicherung wird beim nächsten Start erneut versucht.
- Getrennte CONFIG-Diagnosen für Geräte- und Netzwerkeinstellungen; kein
  irreführender USB-/NVS-Löschhinweis bei einem Netzwerkfehler.
- Regressionstest bildet den fehlenden Namespace des ESP32 nach und prüft
  Erststart, Neustart ohne erneute Migration sowie Erhalt der Provisionierung.

# 1.3.0-beta.1 – WLAN, externer Server und Zahlenzerlegung

- Externer HTTP-Server `http://ndk.tstromi.de:8080` mit der bisherigen
  Serveradresse als Rückweg; HTTP und Chat verwenden dieselbe aktive Adresse.
- Vier lokale und vier serverseitige WLAN-Profile je Gerät; Eingabe, Änderung
  und Löschen lokaler Profile unter Einstellungen → WLAN einrichten.
  Getrennte NVS-Speicherung erhält die ursprüngliche OTA-Gerätekonfiguration.
- Mathe-Labor: „Fehlenden Teil finden“ mit Zielzahlen je Gerät als Liste oder
  Bereich (1–100), einschließlich 0 als vorgegebenem oder fehlendem Summanden.
- Finanzanzeige und Vorschau zeigen kurze Symbole und Handelsplätze für die
  optionalen Frankfurter EUR-Notierungen des Homeservers.
- Benötigt Homeserver 1.3.0-beta.1 mit Migration 0020. ESP32-Build und Hosttests
  bestanden; reale OTA-/WLAN-Abnahme und Live-Kursprüfung stehen noch aus.

# 1.1.4 – Zeit-Modul

- Zeit-Modul: Hintergrundtimer mit Akzentfarben-Ring, 1/3/10/60 Minuten und
  eigener Zeit, Stoppuhr mit 20 Zwischenzeiten, priorisierter Ablaufhinweis und
  vierfacher Warnton. Benötigt Homeserver-Migration 0018 für die Seitenfreigabe.

# 1.1.3 – Größere Helvetica-Bold-Überschriften

- Helvetica Bold von 8 auf 10 pt für News-Titel, Flugzeugkennungen und Quizfragen
  vergrößert (innerhalb 11 ±1 pt); echte Bitmap-Glyphen ohne Skalierung.
- Quizantworten beginnen passend zu den größeren Fragezeilen bei y=52.
- Deutsche Glyphen, Umbrüche, Schriftmetriken und alle vier Antwortzeilen geprüft.

# 1.1.2 – Farben, kompakte Überschriften, eigene Chill-Bilder und Chatavatare

- Mathe-Labor verwendet die Geräteakzentfarbe für Menü, Mengen, Bauwerke und Markierungen.
  Kontrastabhängige Menüs und dunkelviolette Würfelaugen ersetzen Gelb auf Weiß.
- Helvetica Bold 8 für News-Titel, Flugzeugkennungen und Quizfragen: kleinere, echte fette Glyphen.
- Eigene Offline-Chill-Alben verwenden die normale Asset-Verteilung und bestehende
  Überblendungs-/Musiklogik; höchstens zwei dekodierte Fotos gleichzeitig im RAM.
- Rechtsbündige 48px-Absenderbilder im Chat; neues gemeinsames Paket mit unveränderlichen
  Porträts statt vollständiger fremder Avatarpakete. Ältere Nachrichten/Server bleiben nutzbar.

# 1.1.1 – Mathe-Labor

- Ein Spieleintrag mit vier offline verfügbaren Lernaktivitäten und frei wählbaren Stufen.
- Würfelbilder, unabhängige Zufallswürfe, Häufigkeiten, Mengenfelder, Zahlzerlegung,
  Mengenvergleich und Stellenwertbaukasten bis 100.
- Isometrische Bauwerke zum Nachbauen, Merken und Wiederansehen; Vergleich der Stapelhöhen.
- Geometrische Kantenrätsel und eindeutig passende Draufsichten mit visuellen Hilfen.
- Gemeinsame mathematische Logik, prozedurale Grafik und Host-Tests inklusive Bildschirmgrenzen.

# 1.1.0

- Gemeinsame regelbasierte Chill-Komposition mit acht Synthesizer-Stimmen, vier
  Profilen, Motivgedächtnis, ADSR, Instrumentenpegeln und weichen Profilwechseln.
- LoremFlickr über den Homeserver, Prefetch und persistentes letztes Bild,
  Übergänge 1,5 s → 0,3 s Schwarz → 1,5 s mit harmonischen Ereignissen.
- Pro Szene gespeicherter Slider; für Fotos linear 30–300 s, initial 120 s.
- Gemeinsame überprüfbare Idle-Ausnahme für den gesamten Chill-Bereich.
- WAV- und Benachrichtigungs-Mixing bleiben im vorhandenen I2S-Task verfügbar.

# Changelog

## 1.0.11 – 2026-10-14
- News-Titel, Flugzeugkennungen, Quizfragen und Mathe-Aufgaben nutzen Helvetica Regular 10 ohne Fettzeichnung oder Pixelverdopplung.
- Proportionaler Zeilenumbruch mit Umlauten, ß, é, è und °; lange Quizfragen bleiben in der scrollbaren Vollansicht lesbar.
- Schrift direkt in der Firmware enthalten, ohne zusätzliche Library oder Download am Gerät.

## 1.0.10 – 2026-10-13
- Kommunikationsverlauf zeichnet Absender, Text und Icon in der Absenderfarbe.
- News- und Flugzeughinweise dauern 10 Sekunden, Kommunikation weiterhin 5 Sekunden.
- Benachrichtigungen öffnen bei abgedunkeltem Display das Modul und wählen den Artikel beziehungsweise das Flugzeug per stabiler ID.
- Optionale Nachtruhe für Benachrichtigungstöne nach lokaler Gerätezeit, auch über Mitternacht.
- Homeserver 1.0.6 mit Migration 0015 für die Nachtruhe erforderlich.

## 1.0.9 – 2026-10-12
- Gemeinsame 5-Sekunden-Benachrichtigungen im Avatarbereich mit Warteschlange und News-Bündelung.
- Modul-Markierungen bis zum Öffnen ersetzen den gelben Brief; Kommunikation zeigt Absenderfarbe.
- Pling, Plong und Zisch; pro Dienst im Homeserver abschaltbar.
- Räumliche Flugzeugnähe bis 3 km, Standorthöhe, 3,5-km-Pufferzone und stille Startbestände.
- Radarabfrage alle 15 Sekunden im Hintergrund und sekündliche begrenzte Positionsvorhersage.
- Homeserver 1.0.5 mit Migration 0014 erforderlich.

## 1.0.8
- Chat über WebSocket-Push, Cursor-Nachladen, idempotente Bestätigungen und begrenzte Queues; Homeserver 1.0.4 erforderlich.
- WLAN-Minimum-Modem-Sleep, Keepalive alle 30 Sekunden und Wiederverbindung mit Backoff.
- Akzentfarbe pro Gerät vom Homeserver; bisheriges Türkis bleibt Standard.
- Künstliche Fettzeichnung und verzerrte Skalierung der Überschriften/Flugzeugkennungen entfernt.
- Regen- und Flugradar auf 60 × 60 km mit drei Ringen bei 10/20/30 km; N oben mittig.


## 1.0.7 – 2026-10-10

- ä, ö, ü, Ä, Ö, Ü und ß werden als echte Zeichen der eingebauten Displayschrift dargestellt.
- Deutsche Menü-, Spiel-, Status- und Küchentexte verwenden normale Umlaute und ß.
- UTF-8-Inhalte vom Homeserver werden erst für die Anzeige in Schriftzeichen umgewandelt;
  Zeilenumbruch, Kürzung und vergrößerte Artikelüberschriften zählen sichtbare Zeichen.
- Auch é, è und ° nutzen vorhandene Glyphen; unbekannte Unicode-Zeichen bleiben ein einzelnes Fragezeichen.

## 1.0.6 – 2026-10-10

- Flugradarringe alle 10 km: 10/20 km bei gleicher 50-km-Kartenbreite wie Regenradar.
- Kommunikation: 48 Kinder-Icons als 3×16-Raster, über rechts HOCH/RUNTER erreichbar; LINKS/RECHTS wählt die Spalte, MITTE sendet ein einzelnes Icon.
- Vergrößerte Einzel-Icons im Verlauf, lokale Glyphen ohne zusätzliche Assets.
- Kipp-Labyrinth mit 9 Zeilen × 21 Spalten, entsprechend größerem Generatorstack und Ziel unten rechts.
- Homeserver 1.0.3 ergänzt Einzel-Icon-Relay und korrigierte Regenradarringe; zuerst den Server aktualisieren.

## 1.0.5 – 2026-10-10

- **Dragon Run** heißt jetzt **Drachenrennen**. Spiel-ID und gespeicherter Rekord bleiben erhalten.
- Sprünge dauern 1,6 statt 1,2 Sekunden, bei unveränderter Höhe von 72 Pixeln.
- Feuer reicht 64 statt 48 Pixel weit und brennt 0,42 statt 0,24 Sekunden.
- Ruhigerer Start mit 60 statt 78 Pixel/s; die Höchstgeschwindigkeit bleibt 150 Pixel/s.
- Hindernisabstände berücksichtigen die längere Sprungdauer; Zeichen- und Kollisionsfläche des Feuers passen zusammen.

## 1.0.4 – 2026-10-10

- Neues Offline-Einzelspielerspiel **Dragon Run** im konfigurierten Spielemenü.
- Rechter Schalter: HOCH springt, RUNTER duckt beim Halten, MITTE speit Feuer
  oder startet nach Game Over erneut. Sprung und Feuer funktionieren gleichzeitig.
- Felsen, feuerfeste Säulen, Fledermäuse, zwei Holzbarrikadengrößen, Münzen und
  Edelsteine; zufällige Folgen mit geschwindigkeitsabhängigen Sicherheitsabständen.
- Programmatisch gezeichneter Drache, Lauf-/Flügel-/Schwanz-/Feueranimation,
  Treffer- und Schatzpartikel sowie drei Landschaften mit Parallax-Scrolling.
- Entfernungspunkte, Schatz-/Feuerboni und dauerhafter lokaler Highscore mit
  Wiederholung fehlgeschlagener NVS-Schreibvorgänge.
- Vollständiger 342×142-Spielbereich neben der bestehenden 86-Pixel-Sidebar,
  Canvas-Rendering mit Zielintervall 33 ms und begrenztem Simulationsspeicher.
