# Plugin Value Manager

VST3-Plugin für FL Studio, das deine installierten Audio-Plugins erfasst und den Wert deiner Sammlung berechnet.

## Download & Installation

1. Lade unter [**Releases**](https://github.com/pocketdigits/plugin-value-manager/releases/latest) die Datei `Plugin-Value-Manager-v…-Windows.zip` herunter und entpacke sie.
2. **Als Plugin in FL Studio:** Kopiere den Ordner `Plugin Value Manager.vst3` nach `C:\Program Files\Common Files\VST3\`. Scanne danach in FL Studio die Plugins neu (*Options → Manage plugins → Find installed plugins*) und lege „Plugin Value Manager“ auf einen freien Mixer-Slot. Das Audiosignal wird unverändert durchgereicht.
3. **Ohne FL Studio:** Starte einfach `Plugin Value Manager.exe`.

Nur Windows (64 Bit).

> **Hinweis zur Windows-Warnung:** Die Dateien sind nicht digital signiert. Beim ersten Start kann Windows deshalb „Der Computer wurde durch Windows geschützt“ anzeigen. Klicke dann auf *Weitere Informationen → Trotzdem ausführen*. Wenn du lieber sicher gehen willst, kannst du das Plugin auch selbst aus dem Quellcode bauen (siehe unten).

Fehler gefunden oder eine Idee? Schreib ein [Issue](https://github.com/pocketdigits/plugin-value-manager/issues) oder eine Nachricht auf Instagram an [@pocket.digits](https://www.instagram.com/pocket.digits/).

## Bauen (Windows)

Benötigt werden:

- **Visual Studio 2022** (Community reicht) mit der Workload „Desktopentwicklung mit C++“
- **CMake ≥ 3.22**. Das in Visual Studio enthaltene CMake genügt.

JUCE 8.0.4 lädt CMake beim ersten Konfigurieren automatisch herunter. Git wird dafür nicht gebraucht.

```powershell
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

Danach liegen die Ergebnisse hier:

- `build\PluginValueManager_artefacts\Release\VST3\Plugin Value Manager.vst3` → nach `C:\Program Files\Common Files\VST3\` kopieren, in FL Studio neu scannen und auf einen freien Mixer-Slot legen. Das Audiosignal wird unverändert durchgereicht.
- `build\PluginValueManager_artefacts\Release\Standalone\Plugin Value Manager.exe` → läuft auch ohne FL Studio.

## Funktionsweise

| Baustein | Datei | Aufgabe |
|---|---|---|
| Plugin-Scanner | `Source/Core/PluginScanner.cpp` | Findet Plugins, **ohne sie zu laden**. So kann ein fehlerhaftes Plugin FL Studio nicht zum Absturz bringen. |
| Preisdatenbank | `Resources/prices.json`, `Source/Core/PriceDatabase.cpp` | Ordnet erkannte Plugins Produkten zu: exakter Name, Aliase oder unscharfer Vergleich ab 90 % Ähnlichkeit |
| Nutzerdaten | `Source/Core/UserLedger.cpp` | Kaufpreise, Status, manuelle Zuordnungen und Einstellungen |
| Wertberechnung | `Source/Core/ValueEngine.cpp` | Alle Summen, Werte nach Hersteller und nach Kategorie |
| Oberfläche | `Source/UI/*` | Übersicht, Plugin-Liste, Einstellungen |

### Woher die Plugin-Daten kommen

1. **FL-Studio-Plugin-Datenbank** (`Dokumente\Image-Line\FL Studio\Presets\Plugin database\Installed`). Für jedes gescannte Plugin gibt es dort eine `.fst`-Datei mit Name, Hersteller, Pfad und Plugin-ID. Instrument oder Effekt ergibt sich aus dem Ordner (Generators/Effects). Dadurch sind **auch FLs eigene, benutzerdefinierte Suchpfade** abgedeckt.
2. **Dateisystem-Scan** der Standardordner (VST3, CLAP, VstPlugins, Steinberg\VstPlugins, Registry-Pfad `VSTPluginsPath`) und eigener Ordner:
   - VST3-Bundles: `Contents\Resources\moduleinfo.json` (Name, Hersteller, Version, Klassen-ID, Unterkategorien)
   - DLLs: Windows-Versionsressource (Hersteller, Version) und PE-Exporttabelle. Nur DLLs mit `VSTPluginMain` oder `main` zählen als VST2.

### Duplikaterkennung

Alle Installationen, die demselben Datenbankprodukt zugeordnet sind, werden zu **einem** Produkt zusammengefasst. Das gilt für VST2 und VST3, Mono und Stereo sowie für Einzelmodule wie die 21 Module von „Ozone 12 …“. Nicht zugeordnete Plugins werden über den normalisierten Namen zusammengefasst. Zusätze wie `(x64)`, `_x64`, `(Mono)` oder `VST3` und ein vorangestellter Herstellername werden dabei ignoriert.

### Die Preisarten

| Feld | Quelle |
|---|---|
| Aktueller Neupreis | Datenbank (`current`) oder manuell (Doppelklick in der Liste) |
| Ursprünglicher Listenpreis | Datenbank (`original`) oder manuell |
| Tatsächlicher Kaufpreis | Nur manuell oder per CSV-Import. Er lässt sich nicht aus Dateien auslesen. |

**Besitz unbestätigt:** Der Melda-Installer bringt immer alle Plugins des Herstellers mit, auch nicht gekaufte. Kostenpflichtige Melda-Plugins zählen deshalb erst zum Sammlungswert, wenn du sie als „Gekauft“ oder „Bundle“ markierst.

Datenbankpreise in USD oder GBP werden mit den Kursen aus den Einstellungen in Euro umgerechnet.
**Ersparnis** = regulärer Neupreis (ersatzweise Listenpreis) minus Kaufpreis, nur für Käufe mit eingetragenem Preis.
**Wert gratis erhaltener Plugins** = Neupreis aller Plugins mit Status „Gratis“. Bei echter Freeware ist das 0 €. Interessant wird es bei Plugins aus Gratis-Aktionen, für die du den Status selbst auf „Gratis“ setzt.

## Bedienung

- **Übersicht:** Kennzahlen, Wert nach Hersteller und nach Kategorie. Ein Klick auf einen Balken filtert die Liste.
- **Plugins:** Suche, Filter (u. a. „Nicht zugeordnet“, „Ohne Kaufpreis“, „Besitz unbestätigt“) und Sortierung per Klick auf die Spaltenköpfe.
  - Doppelklick auf *Kaufpreis* → Betrag eintragen
  - Doppelklick auf *Neupreis*/*Listenpreis* → eigenen Preis festlegen
  - Rechtsklick → Produkt zuordnen oder in der Datenbank suchen, Kategorie, Notiz, Ausblenden, Im Explorer zeigen
  - Rechtsklick → *Angezeigte ohne Status markieren als* → Status für alle gefilterten Plugins auf einmal setzen
- **Einstellungen:** eigene Ordner, FL-Datenbank-Pfad, Wechselkurse, CSV-Import und -Export, eigene Preisdatenbank

### Plugin fehlt? Pfade finden

Die Standardordner und alles, was FL Studio schon gescannt hat, werden automatisch erfasst. Fehlt trotzdem etwas:

1. Öffne in FL Studio *Options → Manage plugins*. Unter „Plugin search paths“ stehen die durchsuchten Ordner.
2. Starte dort *Find installed plugins* und klicke danach im Plugin Value Manager auf *Neu scannen*.
3. Fehlt es weiterhin, füge den Ordner unter *Einstellungen → Ordner hinzufügen* hinzu und scanne neu.

Dieselbe Anleitung findest du im Plugin unter *Einstellungen → Wo finde ich meine Pfade?* Steht ein Plugin ohne Preis in der Liste, liegt das nicht am Pfad, sondern an der Preisdatenbank.

Den Programmordner von FL Studio oder ganz `C:\Program Files` musst du nicht hinzufügen.

### FL Studios eigene Plugins

Fruity- und andere in FL Studio enthaltene Plugins werden automatisch erkannt und sind standardmäßig ausgeblendet. Einschalten kannst du sie unter *Einstellungen → FL Studios eigene Plugins anzeigen*. Sie haben keinen eigenen Preis und zählen weder zum Sammlungswert noch zur Datenbank-Zuordnung.

### Updates

Ab Version 1.1.0 fragt das Plugin beim Öffnen höchstens einmal am Tag bei GitHub nach der neuesten Versionsnummer und zeigt bei einem Update einen Hinweis mit Download-Link. Ab Version 1.3.0 lädt es dabei auch die aktuelle Preisliste, neue Preise kommen also ohne Neuinstallation an. Es sendet keine Daten über dich oder deine Plugins und installiert nichts selbst. Abschalten kannst du das unter *Einstellungen → Updates*. Die Versionen 1.0.0 und 1.0.1 haben diese Funktion noch nicht.

### CSV-Import von Kaufbelegen

Kopfzeile mit mindestens *Produkt* und *Preis*. Optional sind *Hersteller*, *Datum* und *Shop*. Trennzeichen `;`, `,` oder Tab:

```csv
Produkt;Hersteller;Preis;Datum;Shop
Pro-Q 3;FabFilter;129,00;2021-11-26;FabFilter
Serum;Xfer Records;99,95;2020-07-04;Splice
```

Mehrere Belege zum selben Plugin (z. B. Upgrades) werden addiert.

### Eigene Preise

*Einstellungen → Eigene Preisdatenbank öffnen* legt `%APPDATA%\PluginValueManager\prices-user.json` an. Einträge mit derselben `id` wie in der mitgelieferten Datenbank ersetzen diese. Neue Einträge kommen dazu.

### Preisliste für alle erweitern

Die gemeinsame Preisliste ist [`Resources/prices.json`](Resources/prices.json). Wer sie auf dem Branch `main` ändert, muss die Zahl bei `revision` erhöhen. Erst dann übernehmen die installierten Plugins die neue Liste, spätestens nach etwa einem Tag. Fehlende Plugins oder falsche Preise bitte als [Issue](https://github.com/pocketdigits/plugin-value-manager/issues) melden.

## Gespeicherte Daten

Alle Daten liegen in `%APPDATA%\PluginValueManager\` und gelten unabhängig vom FL-Projekt:

- `user-data.json`: Kaufpreise, Status, Zuordnungen, Einstellungen
- `scan-cache.json`: letztes Scan-Ergebnis (wird beim Öffnen sofort angezeigt)
- `prices-online.json`: zuletzt heruntergeladene Preisliste
- `prices-user.json`: eigene Preisdatenbank

## Grenzen

- Die mitgelieferten Preise sind **Richtwerte**. Einträge mit `confidence: low` sind nicht verifiziert und in der Liste mit „≈“ markiert. Preise ändern sich, bitte für wichtige Plugins selbst prüfen.
- Shell-Plugins (z. B. Waves WaveShell) und Bundles werden nicht in Einzelprodukte aufgelöst. Nicht benötigte Einträge kannst du ausblenden.
- Die Datenbank enthält 332 Produkte. Viele kleinere Hersteller fehlen noch. Ihre Plugins erscheinen als „nicht zugeordnet“ und lassen sich über die eigene Preisdatenbank ergänzen.

## Lizenz

© 2026 pocketdigits. Veröffentlicht unter der [GNU Affero General Public License v3.0](LICENSE).
Gebaut mit [JUCE](https://juce.com) (AGPLv3). VST ist eine Marke der Steinberg Media Technologies GmbH.
