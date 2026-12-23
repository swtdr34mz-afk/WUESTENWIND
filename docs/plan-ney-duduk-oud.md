# Bauplan: Oud, Duduk, Ney (Stand 23.12.2026)

Grundlage: PUSTEKUCHEN, Branch `test/first-sound` (Commit 0d8c886). Vor dem Start neu holen, dort wird parallel gearbeitet.
ENTSCHIEDEN: drei einzelne Plugins: WÜSTENWIND (Ney, zuerst), TRAUERKLOSS (Duduk), ZUPFKUCHEN (Oud). SCALE-Taste, Raum und Hülle in WÜSTENWIND so bauen, dass die anderen sie übernehmen. Alles berechnet, keine Samples. Erst Klangbeispiele, dann GUI.

## Was PUSTEKUCHEN mitbringt

| Baustein | Datei | Nutzen |
|---|---|---|
| Solo-Engine: 48 lebendige Obertöne, Luft, Atem, Zungenstoß, Vibrato je Welle verschieden | `dsp/alive.h` | Ney und Duduk |
| Gleiten mit Tastendruck (`slidePath`, `lean`), MPE mit 48 Halbtönen | `dsp/alive.h` | alle drei |
| Raum und Hall | `Hall` in `dsp/alive.h`, `dsp/room.h` | alle drei |
| Rohrmodell Luftstrahl / Doppelrohrblatt | `dsp/wind.h` | nur falls ein Chor gewünscht ist |
| Plugin-Hülle, Test, Messwerkzeug | `src/`, `tools/pk_test.cpp`, `tools/extract.py` | alle drei |

Die Solo-Engine erzeugt die Tonhöhe direkt. Vierteltöne brauchen dort also keine neue Stimmtabelle (das Rohrmodell schon).

## Was angepasst werden muss

- `noteOn` rechnet mit ganzen Tasten (`mtof(key)`): Cent-Verschiebung je Ton der Skala ergänzen.
- `sheet`, `height`, `NAME`, `A_...`: neue Instrumente eintragen. Abfragen `in >= A_OBOE` heißen „Rohrblatt“ und müssen für die Duduk passen.
- Rohrblätter dürfen in PUSTEKUCHEN nur kurz ziehen (max. 95 ms). Für die Duduk aufheben, das Ziehen ist ihr Charakter.
- Oud: zupfen kann die Engine nicht, neuer Saiten-Kern nötig.

## Ney

- Schilfrohr, beidseitig offen, schräg angeblasen, kein Mundstück. 9 Segmente, 6 Löcher vorn, 1 hinten.
- Ägyptische Größen: Rast (C, tiefste), Dukah (D, am häufigsten), Busalik (E), Jaharka (F), Nawa (G), Hussayni (A), Ajam (B/H).
- Achtung Benennung: Der Name nennt nicht den tiefsten Ton. Bei der Dukah ist mit allen Löchern zu das C der Grundton.
- Umfang bei Könnern über drei Oktaven.
- Bau: Start von der Querflöten-Tabelle, mehr Luft, Lage für Lage anderer Klang (tief hauchig, oben klar), Gleiten zwischen den Tönen, Luft vor dem Ton.
- Eigene Idee: tiefe Bass-Ney eine Oktave unter der Dukah, passend zum tiefen Flötenchor.
- Offen: echte Obertonpegel je Lage, dafür fehlen Messaufnahmen.

## Duduk (beste Datenlage)

Quelle: Maugeais/Dalmont, „What makes the duduk special“, Acta Acustica 2024.

- Zylindrisches Rohr aus Aprikosenholz, 10 Löcher (8 vorn, 2 hinten), Umfang etwa Oktave + Quarte. Größen von F (26 cm) bis Bass in A (64 cm).
- Riesiges Doppelrohrblatt, ca. 10,5 cm lang, 18 mm breit, Öffnung ca. 0,3 mm.
- Der Schlüssel zum Klang ist die tiefe Eigenfrequenz des Blatts: ca. 480 Hz, Güte 3,3.
- Obertöne: fast alles im Grundton, der Rest mehr als 10 dB leiser. Laut und tief: 3. Teilton ca. 5 dB, 2. ca. 15 dB unter dem Grundton. In der Höhe tritt der 2. leise hervor.
- Lauter heißt hier deutlich obertonreicher. Ab ca. 8 dB über der Einsatzschwelle schlägt das Blatt an, der Ton wird rau.
- Lippe: Ton lässt sich bis ca. 230 Cent ziehen (Klarinette ca. 70, Oboe ca. 100).
- Bau: eigene Obertontabelle aus diesen Werten, NICHT von der Oboe ableiten (Kegelrohr, viel zu hell).
- Dazu ein Begleiter: gehaltener Grundton einer zweiten Duduk (Dam), einschaltbar.

## Oud

- 11 Saiten in 6 Chören (5 Paare + tiefe Einzelsaite), bundlos, Mensur ca. 61,5 cm.
- Stimmungen: F A d g c' f' (Händlerangabe, arabische Oud). Ägyptisch gängig soweit bekannt: C F A d g c' (noch belegen).
- Korpus: Decke ca. 2 mm. Luftresonanz ca. 150 Hz, Holzresonanz ca. 220 Hz, beide bestimmen den Bauch des Tons. (Studentische Quelle, Größenordnung ok, nachmessen.)
- Risha: langes, flaches Plektrum. Am Schallloch warm, am Steg drahtig, überm Griffbrett voll. Dazu Klopfen auf die Decke.
- Bau, neuer Kern:
  1. Je Chor zwei Saiten, wenige Cent gegeneinander verstimmt, leicht versetzt angeschlagen.
  2. Anschlagstelle als Regler, Ab- und Aufschlag verschieden, Schabgeräusch der Risha.
  3. Korpus aus gemessenen Resonanzen, hohe Obertöne sterben zuerst.
  4. Tremolo (schnelles Hin und Her) über Tastendruck oder Modwheel, nie zwei Schläge gleich.
  5. Bundloses Gleiten: Finger rutscht auf der klingenden Saite, der Ton wird dabei leiser.
- Aus FLÜGELSCHLAG gelernt: Gummiklang heißt, der Ton war sofort voll da. Die ersten 12 ms einzeln prüfen. Knacken heißt, die Summe startet nicht bei null.
- Später für SAITENSPRUNG (gezupft) wiederverwendbar.

## Skalen (für alle drei)

- Maqam-Wahl plus Grundton: Ajam, Nahawand, Kurd, Hijaz, Rast, Bayati, Saba, Sikah, dazu AUS (normale Stimmung).
- Vierteltöne vor allem auf E und H, seltener A. Startwert minus 50 Cent, je Ton nachstellbar, denn echte Musiker treffen nicht genau 50.

### SCALE-Taste (Wunsch 23.12.2026, Pflicht)

- Große Taste SCALE auf dem Panel, daneben Skala und Grundton. AN: Auf der Klaviatur erklingen nur Töne der gewählten arabischen Skala, samt Vierteltönen. AUS: normale Stimmung.
- Zwei Spielarten (Vorschlag):
  - SNAP (Startwert): jede Taste rutscht auf den nächsten Skalenton, Lage bleibt wie gewohnt.
  - WHITE KEYS: die weißen Tasten sind die 7 Skalentöne ab C = Grundton, schwarze Tasten stumm.
- Bildschirm-Tastatur zeigt, welche Tasten zur Skala gehören, der Grundton leuchtet heller.
- Technik: Zuordnung VOR `noteOn`. Je gedrückter Taste den erklungenen Ton merken, sonst hängen Noten, wenn die Skala beim Spielen umgeschaltet wird. Zwei Tasten auf demselben Ton: erst verstummen, wenn beide los sind.
- Pitchbend, MPE und Gleiten bleiben frei, nur das Ziel liegt auf der Skala. Der Duduk-Dauerton folgt dem Grundton.
- Tests: jede Skala x jeder Grundton x alle Tasten, Umschalten bei gehaltener Note, Legato, MPE.

## Messaufnahmen

- Auf Freesound gibt es Duduk- und Oud-Aufnahmen. Lizenz je Datei prüfen. Nur messen, nichts ins Plugin oder Repo.
- Ideal je Instrument: Einzeltöne tief / mittel / hoch, je leise und laut, plus ein kurzes Solo.

## Ablauf heute Abend

1. Repo WUESTENWIND. Workflows zuerst auf `main`.
2. Neuesten PUSTEKUCHEN-Stand holen, gemeinsamen Teil übernehmen.
3. Ney: Klangkern, Bass-Ney, Skalen.
4. Hörrunde 1: Ney solo in Hijaz und Bayati, tiefe Bass-Ney, gleitende Töne.
5. Danach TRAUERKLOSS, dann ZUPFKUCHEN.

## Quellen

- Duduk: https://acta-acustica.edpsciences.org/articles/aacus/full_html/2024/01/aacus240044/aacus240044.html
- Oud: https://wiki.ubc.ca/Course:Phys341_2020/Oud , https://www.thomann.de/be/thomann_arabian_oud_de_luxe.htm
- Ney: https://en.wikipedia.org/wiki/Ney , https://sites.google.com/site/vientoenlapaja/flute-playing/ney
- Skalen: https://en.wikipedia.org/wiki/Arabic_maqam , https://tuning.ableton.com/arabic-maqam/maqam-guide
- PUSTEKUCHEN, FLÜGELSCHLAG: jeweils Branch `test/first-sound`
