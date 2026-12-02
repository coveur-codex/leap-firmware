# Abgleich mit dem Homeserver

Referenz: `leap-homeserver` Commit `8175c9f`, insbesondere `app/api/routes.py`,
`app/api/distribution.py`, `app/services/distribution.py`, `app/services/communication.py`,
`app/core/pages.py`, `app/core/layout.py`, `app/templates/device_edit.html`, Modelle
und die Distributions-/Kommunikationstests. Keine zugängliche alte Firmware oder
weitere LEAP-Chats lagen vor. Die ergänzende Nutzer-Pinliste ist die Hardwarequelle.
Die nachgereichte Nutzerbestätigung legt MPU6050 (GPIO17/18) und 80×80-PNG-Avatare fest.

| Bereich | Vertrag und Firmwareverwendung |
| --- | --- |
| Identität | Lokale provisionierte `deviceId`; kein erfundener Registrierungsendpunkt |
| Konfiguration | `POST /api/v1/devices/{id}/sync` → `configUrl`, danach gleiche `configVersion` prüfen |
| Inventar | `installedAssets` enthält ausschließlich lokal vollständig validierte Versionen |
| Auswahl | `desiredAssets`/`assetUpdates` vom Server, inklusive Common, Quiz und Kommunikation |
| Manifest | `schemaVersion=1`, `packageId`, `version`, `type`, `definition`, `files` |
| Dateien | Versionierte URLs, exakte Größe und SHA-256; Definition muss heruntergeladenem JSON entsprechen |
| Voraussetzungen | `minFirmware` mit numerischem Stable/Beta-Vergleich, kein lexikografischer Vergleich |
| Bereinigung | Erst `boot_success` → `cleanupAllowed` und konkrete `{packageId,version}`; aktive Version nie entfernen |
| OTA | Angebot aus gerätespezifischem Stable/Beta-Kanal; `download_started`, `firmware_installed`, nach lokalem Selbsttest `firmware_confirmed` |
| Recovery | NVS hält OTA-Sync und Zielversion; abweichende laufende Version meldet `rollback` |
| Content | GET `/sync` als Versionsübersicht, `/news`, `/weather`, `/aircraft`, `/quiz`; Offline-Snapshots |
| Zeit | `POST /checkin` → UTC `serverTime`; Batterie wird ausgelassen |
| Elternaufsicht | `GET /parental-controls` → `scheduleEnabled`, `start`, `end` (Europe/Berlin), `manualLock`, `serverTime` (Unix-Sekunden in UTC). Eigener Abruf alle zwei Sekunden bei erreichbarem Homeserver. |
| Wissen | `/knowledge/search`, `/knowledge/random`, `/knowledge/article/{articleRef}`; Referenz nicht doppelt URL-kodieren |
| Quiz | Katalogauswahl über `definition.name` bzw. `/quiz.catalogs` und `questions[].catalogId`; `config.mathQuiz` (`operation`, `limit`) für lokale Zufallsaufgaben; `questionsFile`, `q`, vier `a`, `minAge`, `explanation`; Antwort 0 korrekt, UI mischt |
| Gruppenchat | `communicationEnabled`, Paket `communication-messages`, `messagesFile`; nur freigegebene Vorlagen |

Konfiguration wird getrennt von einer Pakettransaktion gespeichert. So greift eine
Kommunikationssperre, auch wenn ein neues Avatarpaket nicht passt. Das Inventar
wechselt erst nach Prüfung des vollständigen gewünschten Paketbestands. Ein
verlorenes Bestätigungs-HTTP führt nicht zu einer vorschnellen Löschung. Der
persistierte letzte Asset-Plan wird vor einem neuen Plan nochmals bestätigt, wenn
sein Inventar aktiv ist; HTTP 404/409 beendet dieses Wiederaufnehmen.

Die Firmware speichert den letzten gültigen Sperrstatus lokal. Bei einem
aktiven Zeitplan wechselt sie nach einem Neustart ohne bestätigte Uhrzeit
in den Chill-Modus, bis die Uhrzeit synchronisiert ist. Die Warnungen
erscheinen im Avatarbereich 15, 5 und 1 Minute vor der geplanten Sperre.
Eine Sofortsperre greift beim nächsten erfolgreichen Abruf. Sobald keine
Sperre mehr greift, zeigt die Firmware den Home-Bildschirm.

## Bewusste Grenzen und konkrete Ergänzungsvorschläge

1. **Keine definierte Bindung generischer Assets an UI-Funktionen.** `preview`,
   `animations.idle`, `questionsFile`, `messagesFile` sind klar verwendbar. Für
   Wetter-Symbole, UI-Icons, Spiellevel, Soundereignisse und weitere Avatarzustände
   fehlt ein einheitliches Schema. Vorschlag: versioniertes `bindings`-Objekt,
   z. B. `weatherCodes`, `uiIcons`, `soundEvents`, `engine` und `engineVersion`.
   Bis dahin werden ausgewählte unterstützte Pakete gespeichert; unbekannte
   Metadaten lösen keine erfundene Interpretation aus.
2. **Spiel-IDs ohne Engine-Spezifikation.** Die drei gelieferten IDs sind feste
   Serverwerte. Diese Firmware definiert einfache Schaltervarianten und verwendet
   den bestätigten MPU6050 zusätzlich zu den Schaltern. Für austauschbare Level braucht es ein Schema
   und Engine-Kompatibilitätsangaben, nicht nur Asset-Dateien.
3. **Chill ist Asset-Typ, keine PageRegistry-Seite.** Lokale Ruhezeit erscheint bei
   ausgewähltem Chill-Paket. Vorschlag: eigene `chill`-Seite mit Reihenfolge,
   Sessiondauer und optionaler Sound-/Animationsreferenz.
4. **Beliebige `pages[].settings`/`avatarConfig` ohne belegte Schlüssel.** Werden
   gespeichert, aber nicht als erfundene Helligkeits-/Schlafregeln interpretiert.
   Helligkeit/Lautstärke sind derzeit lokal. Vorschlag: typisierte Geräteeinstellungen
   inklusive Zeitzone, Display-Timeout, Lautstärkelimit und Funkkanal.
5. **Wetter-/Flugversionen sind kein zuverlässiger Frischeindikator.** Diese Daten
   werden bei jedem regelmäßigen Sync abgefragt. Vorschlag: separate serverseitige
   Cache-Revision oder ETag, das bei tatsächlich erneuerten Providerdaten wechselt.
6. **Große Pakete / Medientypen.** Der Server akzeptiert wesentlich mehr Daten und
   Formate als in Flash passen. Vorschlag: Gerätemeldung `capabilities` mit
   Formaten, Bildmaßen, `maxJsonBytes`, `maxPackageBytes`, Engines, Displaygeometrie;
   Angebote serverseitig passend filtern und nicht renderbare Pakete sichtbar markieren.
7. **Kommunikation ab 1.0.2.** Ein eigener HTTP-Relay-Task ersetzt ESP-NOW.
   Der Server validiert Gerätefreigabe und Vorlagen-ID und liefert unveränderliche
   Namen/Text-/Symbol-Snapshots. Eine fortlaufende ID und idempotente Sende-ID
   vermeiden Wiederholungen; acht lokale RAM-Chatzeilen bleiben erhalten.
8. **Zeit und Batteriemessung.** `serverTime` ist UTC, aber eine Gerätezonenangabe
   fehlt. Ohne belegte ADC-Schaltung weder Spannung noch Prozent liefern.
   Vorschlag: typisierte Zeitzone sowie explizites Hardwareprofil, falls später
   ein kalibrierter Spannungsteiler tatsächlich verbaut wird.
9. **Knowledge-Bibliothek.** Aktuell zuletzt geladener Artikel und Suche offline,
   nicht ein vollständiger Klexikon-Spiegel. Vorschlag: kuratierte Offline-Artikelpakete
   mit Bild-, Lizenz- und Linkreferenzen. Der Client bewahrt Quelle/URL/Lizenz.
10. **Sync-Status nach unterbrochener Bereinigung.** Der Server bestätigt nur den
    neuesten Plan und kennt alte Versionen über `previousAssets`. Ältere, vor einem
    Planwechsel nicht freigegebene Staging-Manifeste werden konservativ behalten.
    Ein explizites Geräte-Inventar aller vorhandenen Versionen plus versionierte
    Cleanup-Autorisierung würde dauerhaftes Aufräumen nach langen Fehlerfolgen
    ermöglichen. Aktive Daten werden niemals zur Platzbeschaffung geopfert.

Keine dieser Lücken wurde durch umfangreiche Homeserver-Änderungen verdeckt.

## Avatar-Geräterepräsentation

Die Server-Defaults sind noch SVG-Vorschauen. Nach der ausdrücklichen
Nutzerfestlegung überträgt die Firmware bei Typ `avatar` nur PNG und JSON.
Alle übertragenen PNGs müssen 80×80 sein und vollständig dekodierbar; Hashes und
Längen bleiben verbindlich. Das gesamte Originalmanifest wird unverändert
aufbewahrt, nicht benötigte Webdateien sind durch die deterministische
`requiredAssetFile`-Regel vom lokalen Vollständigkeitstest ausgeschlossen.
Animation/Preview oder der bestätigte `data/pet/idle/frame_01.png`-Pfad muss auf
ein enthaltenes PNG zeigen. Ein Paket ohne passenden PNG-Einstieg wird nicht
als installiert gemeldet. Dies unterstützt vorhandene gemischte Serverpakete,
ohne ein SVG herunterzuladen oder eine zusätzliche Konvertierungs-API zu erfinden.

## Fortlaufendes Flugradar

Die neue Radarseite verwendet `typeName`, `originName`, `destinationName`,
`ageSeconds` und `positionAgeSeconds` des Homeservers. Höhe, Geschwindigkeit und
Radius erscheinen in m, km/h und km. Unbekannte Werte bleiben „?“; ein alter
Server ohne `typeName` zeigt „Unbekannter Flugzeugtyp“.
Bei sichtbarer, entsperrter Radarseite erfolgt alle 30 Sekunden ein einzelner
`GET /aircraft` im bestehenden Netzwerktask. Antworten bleiben mutexgeschützt
im RAM; nur der reguläre Inhalts-Sync schreibt weiterhin den Offline-Snapshot.
Die UI berechnet alle zwei Sekunden aus der ursprünglichen Beobachtung eine
Großkreisposition sowie die Entfernung zum Mittelpunkt. Als Alter zählen
Server-Cache-Alter, ADS-B-Positionsalter und seit dem Empfang vergangene Zeit
(`millis`, unabhängig von NTP). Fehlendes Tempo oder fehlende Richtung verhindert
Fortschreibung. Nach 120 Sekunden friert die Schätzung ein und heißt „Alte
Position“. Offline-Snapshots ohne Empfangszeit werden als alt angezeigt.
Die Seite behält beim Abruf ihre Flugzeugauswahl; lange Texte sind scrollbar.

## Wetterdarstellung ab beta.14

`current.isDay` steuert die Tag-/Nacht-Icons. Das zusätzliche `tomorrow`-Objekt
enthält `date`, `weatherCode`, `min`, `max`, `precipitationProbability`.
Die Seite zeigt neben dem unveränderten Regenradar einen großen aktuellen
Wetterzustand und eine kleinere Morgen-Karte. `WeatherIcon.h` zeichnet alle
WMO-Zustände aus Display-Primitiven; Bildpakete und Downloads sind unnötig.
Unbekannte Codes erhalten ein Fragezeichen. Fehlendes `tomorrow` bleibt sichtbar
als „Vorhersage fehlt“, fehlende Messwerte als „?“ statt als Null. Datum und
Stand-Zeile helfen beim Einordnen gespeicherter Vorhersagen. Die bisherige
Wetter-/Regenradar-Synchronisation bleibt erhalten.

## Speicherwerte

`POST /checkin` sendet zusätzlich `memory` mit `flash`, `littlefs` und `psram`.
Jeder Eintrag enthält `used` und `total` in Bytes. Flash bezeichnet das laufende
Firmware-Image und die Kapazität seines OTA-Slots; LittleFS ist eine separate
Partition desselben Flash-Chips. PSRAM wird zum Abfragezeitpunkt gemessen.
`total: 0` bedeutet nicht verfügbar. `freeFlash` bleibt aus Kompatibilitätsgründen
der freie LittleFS-Platz für Asset-Downloads.

Die Einstellungen zeigen unter „Speicher“ alle drei Werte als belegt / gesamt
mit einer Nachkommastelle und Dezimalkomma. Anzeigeeinheit MB entspricht
1.048.576 Bytes. LittleFS-Werte werden nach Schreibvorgängen zwischengespeichert;
die UI führt keine Dateisystem-Scans aus. Der Homeserver zeigt den Stand des
letzten Check-ins (beim Sync, regulär alle 15 Minuten), keine Live-Messung.

## Quiz-Tracking (beta.20)

Die Firmware sendet endgültige Antworten an
`POST /api/v1/devices/{device_id}/quiz-attempts`. Der Snapshot enthält eine
zufällige 128-Bit-`eventId`, `kind` (`catalog`/`math`), `quizSetId`,
`quizSetName`, `quizSetVersion`, optionale `questionId`, `questionIndex`,
`question`, vier `answers` in der tatsächlichen Anzeige-Reihenfolge,
`selectedIndex`, `correctIndex`, `elapsedMs` und `firmwareVersion`.
Diese Auswahlfelder gelten für Kataloge und ältere Mathe-Firmware.
Ab Firmware 1.0.3 überträgt Mathe stattdessen `answerMode: "numeric"`,
`enteredAnswer` (1–4 Ziffern als String, einschließlich führender Nullen) und
`correctAnswer` (nicht negative Ganzzahl). Auswahlfelder entfallen vollständig.
Der Homeserver vergleicht den Zahlenwert der Eingabe mit `correctAnswer` und
zeigt Eingabe sowie richtiges Ergebnis an. Leere Eingaben sind nicht bestätigbar.
Zuerst den kompatiblen Homeserver installieren; bisherige Auswahl-Snapshots
und deren Wiederholungen bleiben unverändert gültig.

Beide Antwortindizes sind nullbasiert. Kataloge verwenden die installierte
Paketversion oder im Legacy-Fallback die Quiz-Version; Mathe verwendet die
Konfigurationsversion und zusätzlich `mathOperation` und `mathLimit`.
Neue Homeserver-Publikationen liefern Frage-IDs auch in `questions.json`.
Ältere Pakete werden durch Paketversion, Text und geladenen Poolindex beschrieben.

Die Zeitmessung beginnt nach der ersten Displayübertragung der neuen Aufgabe.
Neuzeichnen, Auswahlwechsel und Detailansichten starten sie nicht neu. Ende ist
der Zeitstempel des entprellten endgültigen Center-Ereignisses, vor Flashzugriff
und Netzwerkübertragung. Nicht beantwortete Aufgaben werden nicht aufgezeichnet;
jeder neue Aufruf einer Aufgabe ist ein neuer Versuch. Unsigned `millis()`-
Subtraktion berücksichtigt den Überlauf; vor dem Einblenden gepufferte Klicks
werden ignoriert. Mit synchronisierter Geräteuhr wird auch `answeredAt` in UTC
übertragen, sonst bleibt das Feld leer/null.

`/quiz-attempts.json` hält bis zu 128 offene Antworten bzw. 512 KiB atomar in
LittleFS. HTTP läuft im Netzwerkworker ohne gehaltenen Warteschlangen-Mutex.
Nur eine passende Bestätigung `ok: true` plus `eventId` entfernt den Kopf
atomar. Fehler oder Neustarts wiederholen die Übertragung mit derselben ID;
der Homeserver verhindert doppelte Einträge. Weitere Antworten während eines
Uploads bleiben erhalten. Uploads erfolgen bei WLAN-Verbindung, regulär mit
1 s Abstand und nach Fehlern mit 30 s Abstand, unabhängig vom Inhaltssync.

Bei voller Warteschlange oder Schreibfehler erscheint auf der Ergebnisanzeige
„Tracking: Antwort konnte nicht gespeichert werden“; bereits gespeicherte
Antworten bleiben erhalten. Ein beschädigter Warteschlangendatensatz wird nicht
überschrieben. Ein älterer Homeserver ohne Endpunkt liefert 404: offene Antworten
bleiben gespeichert, bis der Server aktualisiert wurde oder die Grenze erreicht
ist. Deshalb zuerst den Homeserver samt Migration aktualisieren. Frühere
Firmwarestände haben keine historischen Antworten zum Nachsenden gespeichert.


## Gemeinsamer Radarausschnitt (1.0.1)

`GET /api/v1/devices/{id}/weather/radar` liefert zusätzlich `mapWidthKm: 60`.
Der Server schneidet die zentrierte RainViewer-Mercator-Kachel vor der Skalierung
auf 112×112 Pixel zu: 60 km Seitenlänge am Standort, mit Nord oben. Der Flugradar
verwendet dieselbe Mercatorprojektion und einen quadratischen Sichtbereich;
der Abrufradius bleibt separat. Alte Regenbilder ohne diesen Maßstab werden
als „Server-Update“ angezeigt. Der neue serverseitige Cache-Key verhindert,
dass bisherige Zoom-7-Bilder als 60-km-Aufnahmen ausgegeben werden.


## Homeserver-Chat-Relay (1.0.2)

`POST /api/v1/devices/{id}/communication/messages`:
`{"eventId":"128-bit-zufallskennung","templateId":"vorlagen-id"}`.
Antwort: `{"ok":true,"eventId":"...","message":{...}}`. Der Server akzeptiert
nur aktive vorbereitete Nachrichten; Text, Symbol und Sendername werden aus
seinen Daten abgeleitet. Die Kombination aus Geräte-ID und `eventId` ist eindeutig;
eine verlorene Antwort wird mit derselben ID wiederholt, nicht erneut verteilt.

`GET /api/v1/devices/{id}/communication/messages?since={cursor}` liefert
`schemaVersion:1`, bis zu acht nach ID sortierte `messages`, `cursor`, `more` und
`reset`. Nachricht: `id`, `eventId`, `senderId`, `name`, `text`, `symbol`, `sentAt`.
Alle freigegebenen Geräte sehen denselben Gruppenchat. Der Abruf ohne `since`
lädt die letzte Historie für einen stillen Start. Bei einem Cursor oberhalb der
Serverfolge (z. B. Datenbank-Restore) ist `reset:true` und die Historie wird erneut
still geladen. Mit `more:true` folgt die nächste Seite direkt. 403 bedeutet
ausgeschaltete Kommunikation, 404 ein fehlendes/deaktiviertes Gerät. Sendefehler
4xx außer 408/429 werden nicht automatisch wiederholt. Der Server speichert
Nachrichten sieben Tage; die SQLite-Folge verwendet AUTOINCREMENT.


## WebSocket-Kommunikation (Homeserver 1.0.4 / Firmware 1.0.8)

`ws[s]://host/api/v1/devices/{id}/communication/ws` ersetzt in der Firmware
HTTP-Polling und HTTP-Senden. Die HTTP-Endpunkte bleiben für ältere Firmware.
Nach Verbindungsaufbau sendet das Gerät `{"type":"sync"}` für stille Historie,
bei Wiederverbindung `{"type":"sync","since":cursor}` für verpasste Nachrichten.
Der Server pusht `{"type":"messages", ...}` mit denselben Feldern wie beim GET.
Es gibt höchstens eine unbestätigte Seite (acht Nachrichten). Erst nach Aufnahme
in die Gerätequeue bestätigt `sync` den gelieferten Cursor. Dann folgt bei Bedarf
die nächste Seite; im Leerlauf gibt es keine leeren Nachrichtenseiten.

Senden: `{"type":"send","eventId":"...","templateId":"..."}`.
Antwort: `{"type":"ack","ok":true,"eventId":"...","message":{...}}`.
Fehler: `{"type":"error","eventId":"...","status":422}`. Dieselbe eventId bleibt
bei verlorener Bestätigung erhalten. Serverbestätigung bedeutet Speicherung,
nicht Lesen durch andere Geräte. Ungültige Frames/fehlende Berechtigung schließen
mit Code 1008. Vorlagen, Icons und Berechtigungen werden serverseitig geprüft.
WSS prüft die konfigurierte TLS-CA; keine unsichere TLS-Ausweichverbindung.

Firmware: Protokoll-Ping alle 30 s, Pong-Timeout 10 s, zwei verpasste Pongs bis
zum Neuverbinden. Sendebestätigung: Timeout 10 s. Wiederverbindung 2–30 s mit
exponentiellem Backoff. Queue-Überlauf bestätigt keinen Cursor und führt zum
Neuverbinden. Cursor und unbestätigte Sendungen bleiben im RAM, nicht über Reboot.
Der Socket-Task schläft zwischen Service-Schritten 50 ms, bei deaktiviertem Chat
oder fehlendem WLAN 250 ms. WLAN nutzt Minimum-Modem-Sleep (AP-DTIM-Empfangsfenster),
keinen Deep Sleep und kein Maximum-Modem-Sleep. Die tatsächliche Funk-Schlafzeit
bestimmt der Access Point. Stromverbrauch und Latenz müssen am Gerät gemessen werden.

Der Homeserver verteilt Änderungen ereignisgesteuert innerhalb eines Uvicorn-Workers
(Standard im Dockerfile). Alle 30 s werden zusätzlich Berechtigungen und Änderungen
anderer Prozesse geprüft. Bei mehreren Workern wären für unmittelbaren Push zwischen
Workern ein gemeinsamer Broker nötig. Reverse Proxies müssen WebSocket-Upgrades
weiterleiten; Idle-Timeout mindestens 90 s. Docker begrenzt Frames auf 16 KiB und
sendet zusätzlich einen Protokoll-Ping alle 60 s (10 s Pong-Timeout).

Gerätekonfiguration enthält `accentColor` als `#RRGGBB`; Standard `#00d7c5`.
Die Firmware wandelt in RGB565 um und verwendet bei fehlenden/ungültigen Werten
das bisherige Türkis. Auswahl unter Geräte → Allgemein; wirksam nach Konfig-Sync.
Beide Radare zeigen 60 × 60 km mit Ringen bei 10, 20 und 30 km und Norden oben mittig.

## Benachrichtigungen (Firmware 1.0.9 / Homeserver 1.0.5)

Neue optionale Felder: Konfiguration `notificationSounds.{communication,news,aircraft}`
(Standard `true`), Artikel `fetchedEpoch`, Radar `center.altitudeMeters` (Standard 0),
Relay `accentColor` (Standard Türkis). Die Firmware verankert den Startzeitpunkt
an der ersten Serverzeit minus monotone Laufzeit; nur später importierte Artikel
lösen Hinweise aus. Gespeicherte News aus früheren Starts werden ohne aktuellen
Sitzungsanker nie gemeldet. Radar läuft bei aktivem Modul auch außerhalb der Seite.
News werden zusätzlich alle 60 Sekunden per `/news` im RAM aktualisiert, einschließlich
Titel/Artikelansicht; Offline-Snapshots bleiben im normalen Sync-Zyklus.

## Nachtruhe (Firmware 1.0.10 / Homeserver 1.0.6)

Konfiguration ergänzt `notificationQuietHours`: `{enabled, start, end}` mit
Uhrzeiten `HH:MM`. Fehlend/leer bedeutet deaktiviert. Aktivierte Zeiträume
haben unterschiedliche Start- und Endzeiten und dürfen Mitternacht überschreiten.
Firmware wertet die lokale Gerätezeit aus; Start inklusive, Ende exklusive.
Die Nachtruhe unterdrückt Benachrichtigungstöne, Anzeige und Seitensprung bleiben aktiv.


## 1.1.2: Nachrichtenavatare und Offline-Fotoalben

Homeserver 1.1.2 ergänzt Migration `0017`: `devices.chill_album_id`,
`devices.chill_photos`, `chill_photos` und `communication_relay_events.avatar_image`.
HTTP- und WebSocket-Nachrichten enthalten optional `avatarImage` als 64-stelligen
kleingeschriebenen SHA256-Hash. Leere/fehlende Werte bleiben kompatibel mit älteren
Servern und Nachrichten. Die Firmware zeigt rechts bei (372,6) ein 48×48-Porträt;
Text endet davor. Fehlende/nicht synchronisierte Porträts erhalten ein gezeichnetes
Platzhalterbild. Fremde vollständige Avatarpakete werden nicht installiert.

Der Homeserver generiert `communication-avatars` als Common-Paket für alle Geräte.
Es enthält nur auf 48×48 verkleinerte transparente PNGs unter `<hash>.png`.
Bevorzugte Quelle ist `…/pagestatics/communication.png`, danach ein explizites
Kommunikationsbild, PNG-Preview oder Idle-Bild. Der Server speichert den Porträt-Hash
beim Senden; Wiederholungen und spätere Avataränderungen verändern ihn nicht.
Aktuelle Avatarbilder und Porträts noch gespeicherter Nachrichten bleiben im Paket.
Unveränderte Quelldateien werden nicht erneut konvertiert oder versioniert.

Eigene Chill-Alben verwenden unverändert die Asset-Manifeste und den Sync-Ablauf.
Die Firmware akzeptiert `scene: album` erst ab 1.1.2; ältere Geräte erhalten den
bestehenden Hinweis auf die Firmware-Mindestversion statt inkompatibler Inhalte.

### Radio (1.6.0)

Optional `config.radioStations`: maximal 32 sortierte `{id, name, url}`-Objekte.
IDs sind positive eindeutige Integer, Namen maximal 120 UTF-8-Bytes, direkte
HTTP(S)-URLs maximal 1000 Bytes. Nur pro Gerät freigegebene und zentral aktive
Sender; bei deaktivierter `radio`-Seite liefert der Server `[]`. Senderänderungen
und Freigaben erhöhen die bestehende `configVersion`. Die Konfiguration bleibt
Teil des atomaren Snapshots; es gibt keinen separaten Radio-Endpunkt auf dem
Gerät. Siehe [Radio](radio.md).

### Firmwaremeldung und Wiederaufnahme ab 1.6.2

Der Check-in meldet die tatsächlich laufende Firmware vor alten Sync-/OTA-
Acknowledgements. Der Server darf damit `firmware_version` aktualisieren;
`confirmed_firmware` und Löschfreigaben werden dadurch nicht bestätigt. Ein
Asset-Plan wird nur bei gleicher `initialFirmware` und gleichem Inventar
wiederaufgenommen. Nach USB-Versionswechsel wird stattdessen ein neuer Plan
angefordert. Alte Inventare/Dateien werden vor Serverbestätigung nicht gelöscht.


## Lernwelt (Firmware 1.9.0 / Homeserver 1.8.0)

`pages[id=learning].settings` enthält `applications` und `syllableTrainer`.
Der normale Config-/Snapshotpfad verteilt Freigaben, Optionen und explizit
gegliederte eigene Wörter. `math_lab` verlässt die Spieleliste,
`config.mathLab` bleibt bestehen. Migration 0026 übernimmt die alte Freigabe.
Schema und Übergang alter Offline-Konfigurationen: [Lernwelt](learning.md).
