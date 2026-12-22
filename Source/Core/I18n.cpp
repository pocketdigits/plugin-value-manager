#include "I18n.h"

#include <string>
#include <unordered_map>

namespace pvm
{

namespace
{
    /** Deutsch (Schluessel) -> Englisch. Neue Texte: T("...")/tr("...") im Code verwenden und hier ergaenzen. */
    const std::unordered_map<std::string, const char*>& englishTable()
    {
        static const std::unordered_map<std::string, const char*> table {
            // --- Navigation & Kopfzeile
            { "Übersicht", "Overview" },
            { "Plugins", "Plugins" },
            { "Einstellungen", "Settings" },
            { "Neu scannen", "Rescan" },
            { "Scanne …", "Scanning …" },
            { "Durchsucht Plugin-Ordner und FL-Studio-Datenbank. Plugins werden dabei nicht geladen.",
              "Searches plugin folders and the FL Studio database. Plugins are not loaded." },
            { "Noch kein Scan vorhanden", "No scan yet" },
            { "Wert deiner Audio-Software-Sammlung", "What your audio software collection is worth" },
            { "SAMMLUNGSWERT (NEUPREIS)", "COLLECTION VALUE (CURRENT PRICE)" },

            // --- Status & Scan
            { "Scan gestartet …", "Scan started …" },
            { "%1 Produkte aus %2 Installationen erkannt", "%1 products detected from %2 installations" },
            { "Eigene Preisdatenbank fehlerhaft: %1", "Custom price database is invalid: %1" },
            { "Letzter Scan: %1", "Last scan: %1" },
            { "Durchsuche %1 …", "Scanning %1 …" },
            { "Lese FL-Studio-Plugin-Datenbank …", "Reading FL Studio plugin database …" },
            { "Scan abgeschlossen", "Scan finished" },

            // --- Typen & Status
            { "Instrument", "Instrument" },
            { "Effekt", "Effect" },
            { "Unbekannt", "Unknown" },
            { "Gekauft", "Purchased" },
            { "Bundle", "Bundle" },
            { "Gratis", "Free" },
            { "Demo/Trial", "Demo/Trial" },

            // --- Uebersicht
            { "Neupreis heute", "Current price today" },
            { "Ursprünglicher Listenpreis", "Original list price" },
            { "Tatsächlich ausgegeben", "Actually spent" },
            { "Ersparnis durch Rabatte", "Saved through discounts" },
            { "Wert gratis erhaltener Plugins", "Value of free plugins" },
            { "Wert nach Hersteller", "Value by vendor" },
            { "Wert nach Kategorie", "Value by category" },
            { "Sammlung & Datenqualität", "Collection & data quality" },
            { "%1 von %2 Produkten mit bekanntem Preis", "%1 of %2 products with a known price" },
            { "Reguläre Preise zum Release-Zeitpunkt", "Regular prices at release" },
            { "%1 Käufe mit erfasstem Kaufpreis", "%1 purchases with a recorded price" },
            { "Differenz zum regulären Preis bei erfassten Käufen", "Difference to the regular price for recorded purchases" },
            { "%1 Plugins gratis / Freeware", "%1 plugins free / freeware" },
            { "Produkte", "Products" },
            { "Installationen (alle Formate)", "Installations (all formats)" },
            { "Instrumente / Effekte", "Instruments / effects" },
            { "Wert Instrumente / Effekte", "Value instruments / effects" },
            { "Datenbank-Zuordnung", "Matched to database" },
            { "Mit Kaufpreis erfasst", "With purchase price" },
            { "%1 von %2", "%1 of %2" },
            { "Ausgeblendet", "Hidden" },
            { "Tipp: In der Plugin-Liste per Rechtsklick Produkte zuordnen, Kaufpreise per Doppelklick eintragen oder Kaufbelege als CSV importieren.",
              "Tip: In the plugin list, right-click to match products, double-click to enter purchase prices, or import receipts as CSV." },
            { "%1 von %2 Produkten eingerechnet",
              "%1 of %2 products counted" },
            { "Besitz unbestätigt",
              "Ownership unconfirmed" },
            { "Unbestätigte Plugins sind installiert, zählen aber erst mit, wenn du sie in der Liste als gekauft markierst (Filter „Besitz unbestätigt“, dann Rechtsklick).",
              "Unconfirmed plugins are installed but only count once you mark them as purchased in the list (filter “Ownership unconfirmed”, then right-click)." },
            { "Zählt noch nicht zum Sammlungswert: Der Installer dieses Herstellers bringt alle Plugins mit. Setze den Status auf Gekauft oder Bundle, wenn du es besitzt.",
              "Not counted yet: this vendor's installer includes all of its plugins. Set the status to Purchased or Bundle if you own it." },
            { "Angezeigte ohne Status (%1) markieren als",
              "Mark shown plugins without status (%1) as" },
            { "Wo finde ich meine Pfade?",
              "Where are my paths?" },
            { "Einmal täglich nach Updates und neuen Preisen suchen",
              "Check for updates and new prices once a day" },
            { "Lädt von GitHub nur die neueste Versionsnummer und die aktuelle Preisliste. Es werden keine Daten über dich oder deine Plugins gesendet.",
              "Only downloads the latest version number and the current price list from GitHub. No data about you or your plugins is sent." },
            { "Installiert: Version %1",
              "Installed: version %1" },
            { "  ·  Suche läuft …",
              "  ·  Checking …" },
            { "  ·  Version %1 ist verfügbar",
              "  ·  Version %1 is available" },
            { "  ·  Prüfung fehlgeschlagen (keine Verbindung?)",
              "  ·  Check failed (no connection?)" },
            { "  ·  aktuell",
              "  ·  up to date" },
            { "Zum Download …",
              "Go to download …" },
            { "Jetzt prüfen",
              "Check now" },
            { "Updates",
              "Updates" },
            { "Ausblenden",
              "Dismiss" },
            { "Version %1 ist verfügbar (du hast %2).",
              "Version %1 is available (you have %2)." },
            { "Plugin-Pfade finden und hinzufügen",
              "Find and add plugin paths" },
            { "Meistens musst du nichts tun: Die Standardordner und alles, was FL Studio schon gescannt hat, werden automatisch erfasst.\n\nFehlt trotzdem ein Plugin?\n\n1.  Öffne in FL Studio: Options → Manage plugins.\n2.  Unter „Plugin search paths“ stehen die Ordner, die FL Studio durchsucht.\n3.  Klicke dort auf „Find installed plugins“ und warte, bis der Scan fertig ist.\n4.  Klicke hier im Plugin oben rechts auf „Neu scannen“.\n\nImmer noch nicht da? Dann klicke auf „Ordner hinzufügen“ und wähle den Ordner, in dem die .dll-, .vst3- oder .clap-Datei liegt. Danach „Neu scannen“.\n\nNicht nötig sind der Programmordner von FL Studio und ganz „C:\\Program Files“: FLs eigene Plugins werden automatisch erkannt.\n\nSteht ein Plugin in der Liste, hat aber keinen Preis, liegt das nicht am Pfad: Dann fehlt es in der Preisdatenbank. Trage den Preis per Doppelklick in der Spalte „Neupreis“ ein.",
              "Usually there is nothing to do: the default folders and everything FL Studio has already scanned are included automatically.\n\nStill missing a plugin?\n\n1.  In FL Studio, open Options → Manage plugins.\n2.  “Plugin search paths” lists the folders FL Studio searches.\n3.  Click “Find installed plugins” there and wait for the scan to finish.\n4.  Click the rescan button at the top right of this plugin.\n\nStill not there? Click “Add folder” and choose the folder that contains the .dll, .vst3 or .clap file. Then rescan.\n\nThere is no need to add the FL Studio program folder or all of “C:\\Program Files”: FL's own plugins are detected automatically.\n\nIf a plugin is listed but has no price, the path is not the problem: it is missing from the price database. Double-click the current price column to enter it." },
            { "In FL Studio enthalten", "Included in FL Studio" },
            { "In FL Studio enthalten, deshalb kein eigener Preis. Zählt nicht zum Sammlungswert.",
              "Included in FL Studio, so it has no price of its own. Not counted in the collection value." },
            { "FL Studios eigene Plugins anzeigen", "Show FL Studio's own plugins" },
            { "Fruity- und andere in FL Studio enthaltene Plugins werden automatisch erkannt. Sie haben keinen eigenen Preis und zählen nicht zum Sammlungswert.",
              "Fruity and other plugins included in FL Studio are detected automatically. They have no price of their own and do not count towards the collection value." },
            { " · online aktualisiert", " · updated online" },
            { "Noch keine Daten – starte einen Scan.", "No data yet – start a scan." },
            { "+ %1 weitere", "+ %1 more" },

            // --- Plugin-Liste
            { "Doppelklick: Kaufpreis in € eintragen (leer = unbekannt)", "Double-click: enter purchase price in € (empty = unknown)" },
            { "eintragen …", "enter …" },
            { "Suchen nach Plugin, Hersteller oder Kategorie …", "Search plugin, vendor or category …" },
            { "Alle Plugins", "All plugins" },
            { "Instrumente", "Instruments" },
            { "Effekte", "Effects" },
            { "Nicht zugeordnet", "Unmatched" },
            { "Ohne Kaufpreis", "No purchase price" },
            { "Gekauft / Bundle", "Purchased / bundle" },
            { "Gratis / Freeware", "Free / freeware" },
            { "Ausgeblendete", "Hidden" },
            { "Plugin", "Plugin" },
            { "Hersteller", "Vendor" },
            { "Kategorie", "Category" },
            { "Typ", "Type" },
            { "Formate", "Formats" },
            { "Neupreis", "Current price" },
            { "Listenpreis", "List price" },
            { "Kaufpreis", "Paid" },
            { "Status", "Status" },
            { "Alle Hersteller", "All vendors" },
            { "Kategorie: ", "Category: " },
            { "%1 von %2 Produkten  ·  %3 Neupreis", "%1 of %2 products  ·  %3 current price" },
            { "NICHT ZUGEORDNET", "UNMATCHED" },
            { "\nDatenbank-Treffer: ", "\nDatabase match: " },
            { "\nErschienen: ", "\nReleased: " },
            { " Installation(en), Doppelklick zeigt Details", " installation(s), double-click for details" },
            { "Richtwert mit geringer Sicherheit – per Doppelklick eigenen Preis festlegen",
              "Low-confidence estimate – double-click to set your own price" },
            { "Doppelklick: Preis manuell festlegen", "Double-click: set price manually" },
            { "Neupreis festlegen – ", "Set current price – " },
            { "Listenpreis festlegen – ", "Set list price – " },
            { "Aktueller regulärer Verkaufspreis in €. Leer lassen, um den Datenbankwert zu verwenden.",
              "Current regular retail price in €. Leave empty to use the database value." },
            { "Regulärer Preis zum Release-Zeitpunkt in €. Leer lassen, um den Datenbankwert zu verwenden.",
              "Regular price at release in €. Leave empty to use the database value." },
            { "Datenbank-Produkt: ", "Database product: " },
            { "Preise in Datenbank: ", "Database prices: " },
            { "  ·  Sicherheit: ", "  ·  confidence: " },
            { "Kein Datenbank-Produkt zugeordnet (Rechtsklick → Produkt zuordnen).\n\n",
              "No database product matched (right-click → Match product).\n\n" },
            { "Hersteller unbekannt", "Unknown vendor" },
            { "(Pfad nicht bekannt)", "(path unknown)" },
            { "  ·  Quelle: ", "  ·  source: " },
            { "  ·  32 Bit", "  ·  32-bit" },
            { " – Installationen", " – installations" },
            { "Keine passenden Kandidaten", "No matching candidates" },
            { "In Datenbank suchen …", "Search database …" },
            { "Produkt zuordnen", "Match product" },
            { "Zuordnung entfernen", "Remove match" },
            { "Automatische Zuordnung wiederherstellen", "Restore automatic match" },
            { "Neupreis manuell festlegen …", "Set current price manually …" },
            { "Listenpreis manuell festlegen …", "Set list price manually …" },
            { "Kategorie ändern …", "Change category …" },
            { "Notiz bearbeiten …", "Edit note …" },
            { "Wieder einblenden", "Show again" },
            { "Ausblenden (nicht mitrechnen)", "Hide (exclude from totals)" },
            { "Installationen anzeigen …", "Show installations …" },
            { "Im Explorer zeigen", "Show in Explorer" },
            { "Kategorie ändern – ", "Change category – " },
            { "z. B. Synthesizer, EQ, Kompressor, Reverb, Mastering. Leer = automatisch.",
              "e.g. Synthesizer, EQ, Compressor, Reverb, Mastering. Empty = automatic." },
            { "Notiz – ", "Note – " },
            { "Freitext, z. B. Lizenzinfo, Bundle-Name oder Kaufquelle.", "Free text, e.g. license info, bundle name or where you bought it." },
            { "Produkt in Datenbank suchen", "Search product in database" },
            { "Produktname eingeben (z. B. \"Pro-Q 3\" oder \"Diva\").", "Enter a product name (e.g. \"Pro-Q 3\" or \"Diva\")." },
            { "Keine Treffer", "No results" },
            { "Kein Produkt gefunden. Du kannst eigene Produkte in der eigenen Preisdatenbank anlegen (Einstellungen → Eigene Preisdatenbank öffnen).",
              "No product found. You can add your own products to the custom price database (Settings → Open custom price database)." },

            // --- Einstellungen
            { "Ordner hinzufügen …", "Add folder …" },
            { "Entfernen", "Remove" },
            { "FL-Studio-Plugin-Datenbank einbeziehen (enthält auch FLs eigene Suchpfade)",
              "Include the FL Studio plugin database (also covers FL's own search paths)" },
            { "Pfad ändern …", "Change path …" },
            { "Sprache", "Language" },
            { "Automatisch (Systemsprache)", "Automatic (system language)" },
            { "1 USD in €", "1 USD in €" },
            { "1 GBP in €", "1 GBP in €" },
            { "Kaufbelege importieren (CSV) …", "Import receipts (CSV) …" },
            { "Sammlung exportieren (CSV) …", "Export collection (CSV) …" },
            { "Eigene Preisdatenbank öffnen", "Open custom price database" },
            { "Preisdatenbank neu laden", "Reload price database" },
            { "Datenordner öffnen", "Open data folder" },
            { "✗ nicht gefunden: ", "✗ not found: " },
            { "Preisdatenbank: ", "Price database: " },
            { " Produkte", " products" },
            { " · Stand ", " · updated " },
            { "\nDatenbankpreise sind Richtwerte (reguläre Preise ohne Rabatt) und können veraltet sein. Eigene Werte in der eigenen Preisdatenbank oder direkt in der Liste haben Vorrang.\nGespeichert in: ",
              "\nDatabase prices are estimates (regular prices without discounts) and may be outdated. Your own values in the custom price database or in the list take priority.\nStored in: " },
            { "EIGENER ORDNER", "CUSTOM FOLDER" },
            { "STANDARD", "DEFAULT" },
            { "  (nicht gefunden)", "  (not found)" },
            { "Plugin-Ordner auswählen", "Choose plugin folder" },
            { "Ordner hinzugefügt", "Folder added" },
            { "\n\nStarte oben rechts „Neu scannen“, um die Plugins in diesem Ordner zu erfassen.",
              "\n\nClick \"Rescan\" in the top right to pick up the plugins in this folder." },
            { "Standardordner", "Default folder" },
            { "Standardordner werden immer durchsucht und können nicht entfernt werden. Nicht benötigte Plugins kannst du in der Plugin-Liste per Rechtsklick ausblenden.",
              "Default folders are always scanned and cannot be removed. You can hide plugins you don't need via right-click in the plugin list." },
            { "FL-Studio-Ordner \"Plugin database\\Installed\" auswählen", "Choose the FL Studio folder \"Plugin database\\Installed\"" },
            { "Kaufbelege (CSV) auswählen", "Choose receipts (CSV)" },
            { "Import der Kaufbelege", "Receipt import" },
            { "Sammlung exportieren", "Export collection" },
            { "Plugin-Sammlung ", "Plugin collection " },
            { "Export abgeschlossen", "Export finished" },
            { "Export fehlgeschlagen", "Export failed" },
            { "Die Datei konnte nicht geschrieben werden:\n", "The file could not be written:\n" },
            { "Plugin-Ordner", "Plugin folders" },
            { "Diese Ordner werden beim Scan durchsucht (VST2, VST3, CLAP). Plugins werden dabei nicht geladen.",
              "These folders are searched during a scan (VST2, VST3, CLAP). Plugins are not loaded." },
            { "Sprache, Quellen & Währung", "Language, sources & currency" },
            { "Datenbankpreise in USD/GBP werden mit diesen Kursen in Euro umgerechnet.",
              "Database prices in USD/GBP are converted to euros with these rates." },
            { "Kaufbelege & Daten", "Receipts & data" },
            { "CSV mit Spalten wie Produkt; Hersteller; Preis; Datum; Shop – Trennzeichen ; oder ,",
              "CSV with columns like product; vendor; price; date; shop – separator ; or ," },
            { "Abbrechen", "Cancel" },
            { "Übernehmen", "Apply" },

            // --- Import/Export
            { "Die Datei enthält keine Daten. Erwartet wird eine Kopfzeile und mindestens eine Zeile.",
              "The file contains no data. Expected a header row and at least one data row." },
            { "Spalten nicht erkannt. Benötigt werden mindestens \"Produkt\" und \"Preis\" in der Kopfzeile.",
              "Columns not recognised. The header needs at least \"Product\" and \"Price\"." },
            { "Import: Summe aus %1 Belegen", "Import: total of %1 receipts" },
            { "Import aus Kaufbeleg", "Imported from receipt" },
            { "%1 Belegzeilen gelesen, %2 Plugins aktualisiert.", "%1 receipt lines read, %2 plugins updated." },
            { "Nicht zugeordnet (%1):", "Not matched (%1):" },
            { "ja", "yes" },
            { "nein", "no" },

            // --- Laufzeitwerte: Kategorien und Quellen (trValue)
            { "Analyse", "Analysis" },
            { "Dynamik", "Dynamics" },
            { "Effekt-Bundle", "Effect bundle" },
            { "Sättigung", "Saturation" },
            { "Stereo/Raum", "Stereo/Space" },
            { "Sonstiges", "Other" },
            { "Dateisystem", "File system" },
            { "FL Studio + Dateisystem", "FL Studio + file system" },
        };
        return table;
    }

    juce::String lookup (const std::string& german)
    {
        if (isEnglish())
        {
            const auto& t = englishTable();
            auto it = t.find (german);
            if (it != t.end())
                return juce::String::fromUTF8 (it->second);
        }
        return juce::String::fromUTF8 (german.c_str(), (int) german.size());
    }
}

juce::String tr (const char* germanUtf8)
{
    return lookup (germanUtf8 != nullptr ? std::string (germanUtf8) : std::string());
}

juce::String trf (const char* germanUtf8, std::initializer_list<juce::String> args)
{
    auto s = tr (germanUtf8);
    int i = 1;
    for (auto& a : args)
        s = s.replace ("%" + juce::String (i++), a);
    return s;
}

juce::String trValue (const juce::String& germanText)
{
    return lookup (germanText.toStdString());
}

} // namespace pvm
