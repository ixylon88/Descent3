# Descent 3 · Forks und Ports

[English](Descent3-Forks.md) · **Deutsch**

Stand 31. Dezember 2026 · [DescentDevelopers/Descent3 bei f139fddf][up] ·
[bisheriger Community-Build bei 8c2fbe14][dev]. Der Quellcode von Upstream
trägt die [Projektversion 1.6.0][version]. Der bisherige Community-Build
enthielt bereits die Korrekturen für [Objektkomplexität][preset] und
[Vertex-Uploads][upload].

Die ersten beiden Kandidaten sind ein reproduzierbarer Fehler bei
Missionsnamen und ein Verfahren, um Zeichenbefehle für das Gelände zu messen.
Zu jedem Projekt sind die untersuchten Beiträge und mögliche Tests für eine
Übernahme aufgeführt. Die Liste dokumentiert den Vergleichsstand.

## Projekte und ursprüngliche Beiträge

| Projekt | Ursprünglicher Autor und Commit | Was sich anzusehen lohnt |
| --- | --- | --- |
| [Matcen][matcen] | stev0760 · [f36cb558][matfix] | Bei Missionsnamen Punkte vor der Endung erhalten. Mehrere der [15 beschriebenen Fehler][matlist] betreffen auch den Einzelspieler. |
| [D3 Pocket][pocket] | qwixilver · [0ea6cc03][pcommit] | Benachbarte Zeichenbefehle zusammenfassen und die tatsächlich übertragene Arbeit messen. Der Android-Port nennt [dieselbe Upstream-Version][pbase]. |
| [Piccu Engine][piccu] | InsanityBringer · [2f8405a6][picbuild], [6abddc86][picrebuild] | Raumgeometrie einmal aufbauen und bei Änderungen einzelne Räume aktualisieren. |
| [Descent3 für Linux][tiglate] | tiglate · [83e8627d][tigtest], [10172892][tiginput] | Fehler beim Start des Renderers, das erneute Öffnen des Fensters und die Mausbewegung bei verschiedenen Auflösungen prüfen. |
| [Descent3-Pyra][pyra] | micha2358 · [969aa169][pycommit] | Die Übertragung von Vertexdaten unabhängig vom Batching und von der Auflösung vergleichen. |
| [Descent3 Console Ports][dreamcast] | nastys · [26e70e83][dcommit] | Auf der Dreamcast Ergebnisse der Sichtprüfung kurzzeitig speichern und verdeckte Bereiche früher erneut prüfen. |
| [Descent 3MASTERED][remaster] | hurleybird · [af715c73][roomcache], [ee65a356][remfix] | Raumgeometrie vorhalten und beim Levelwechsel zwischengespeicherte Portalverbindungen aufräumen. Das Projekt [baut auf Piccu Engine auf][rembase]. |
| [Tartarus][tartarus] | Darian-Frey · [7ec1d4ef][flight], [7b2ffcd4][bottrack] | Ein festes Flugmanöver bei unterschiedlichen Bildraten wiederholen und die Wegfindung des Guide-Bots untersuchen. |
| [Descent3-VR][vr] | SgtBilko76 · [2b542399][vrmenu], [cac2ad4a][vrdeath] | Controllereingaben für Flug, Dialoge im Spiel und Wiedereinstieg trennen. |

## Lokal nachgeprüft

Die Tests liefen isoliert unter Linux mit GCC 14.2, C++17 und jeweils
`-O0` und `-O2`. Sie prüfen die Namensbildung und die Reihenfolge der
Zeichenbefehle. Spieldurchläufe, Bildvergleiche und Messungen auf echter
Grafikhardware stehen aus.

### Missionsnamen mit mehreren Punkten

Die [Upstream-Funktion][upname] und der [bisherige Community-Build][devname]
entfernen zunächst die Endung `.mn3`. Auf dem verbleibenden Namen ersetzt
`replace_extension` anschließend auch noch die vermeintliche Endung `.1`.
Bei der [Korrektur in Matcen][matdot] hängt stev0760 die neue Endung an den
vollständigen Stamm an.

| Eingabe | Upstream und bisheriger Community-Build | Matcen |
| --- | --- | --- |
| [Start mit][cli] `-mission name1.1` | `name1.mn3` | `name1.1.mn3` |
| Missionsbeschreibung in `name1.1.mn3` | `name1.msn` | `name1.1.msn` |
| [Zusatztabelle][gam] für `name1.1.mn3` | `name1.gam` | `name1.1.gam` |
| Sonderfall `d3_2.mn3` | `d3.msn` | `d3.msn` |

Ein Regressionstest sollte alle drei Stellen gemeinsam absichern. Auch
`d3.mn3`, `merc.mn3`, ein einfacher Name und ein bereits vollständiger
Dateiname blieben im Vergleich korrekt. Für den Spieltest braucht es noch
ein Archiv mit einem Punkt im Namen und der passenden Missionsbeschreibung.

### Zwei sichtbare Geländedreiecke

Der [Geländecode][cell] übergibt die beiden sichtbaren Dreiecke einer
Zelle bei höchster Detailstufe einzeln an [OpenGL][gl]. Die frühere
Korrektur für einen UV-Satz verringerte die übertragene Datenmenge.
Die Zahl der Zeichenbefehle blieb gleich.

Der unveränderte [D3-Pocket-Test][pockettest] bestand unter anderem mit
25.000 Vierecken. Ein weiterer Test übergab die Eckpunktnummern aus dem
Geländecode an [FrameStream][pstream]. Eine Testfunktion zeichnete die
ausgegebenen Befehle auf.

| Sichtbare Dreiecke | Zustand | Zeichenbefehle | Übergebene Eckpunkte |
| --- | --- | ---: | ---: |
| Keines | gleich | 0 | 0 |
| Nur oben links oder nur unten rechts | gleich | 1 | 3 |
| Beide | gleich | 1 | 6 |
| Beide | Wechsel zwischen den Dreiecken | 2 | 6 |

Der [Vorschlag in #794][batch] nutzt für eine vollständig sichtbare Zelle
einen Vierer-Fächer in der Reihenfolge `3, 0, 1, 2`. Dabei bleibt die
Diagonale erhalten. D3 Pocket erzeugt sechs Einträge in einer Dreiecksliste
und kann mehrere Zellen zusammenfassen. Beide Varianten getrennt prüfen.
Dabei auf die Orientierung der Dreiecke, beide UV-Sätze, Lichtkanten,
Clipping und die Reihenfolge transparenter Flächen achten.
[Anforderungen, Uploads und tatsächliche Zeichenbefehle][pmeasure]
jeweils einzeln zählen.

## Weitere sinnvolle Prüfungen

### Renderer und Sichtbarkeit

- **Raumgeometrie.** Der [alternative Renderer][picpath] von Piccu baut
  [ein Mesh je Raum][picmesh] auf und erkennt [zerstörte Flächen und
  Texturwechsel][picupdate]. Bei der [Initialisierung des Levels][picguard]
  entstehen diese Meshes nur, wenn `NDEBUG` nicht definiert ist. Erst einen
  unveränderten Raum prüfen, dann Glas zerstören und Texturen wechseln.
  Für den [Cache von 3MASTERED][retained] anschließend ein Level mit
  denselben Raumnummern laden. Der von hurleybird behobene Absturz in Level 2
  betraf den Cache dieses Forks.
- **Neustart des Renderers.** Nach dem Vorbild von [tiglates Tests][tiglife]
  die Initialisierung einmal scheitern lassen, erneut starten, die Auflösung
  wechseln und das Spiel beenden. Bei jedem Schritt prüfen, wer die
  Grafikressourcen verwaltet und wann sie freigegeben werden.
- **Übertragungskosten.** Das [Benchmark-Skript für Pyra][pybench] variiert
  Batching, das Zwischenspeichern von Renderzuständen und die [Übertragung
  der Vertexdaten][pybuffer]. Bei gleicher interner Auflösung jeweils nur
  eine Option ändern. Auf dem Zielrechner mit dessen Treiber nachmessen.
- **Geländesichtbarkeit.** Den [Sichtbarkeitscache der Dreamcast][dchill]
  parallel zur [bestehenden Sichtprüfung][visibility] auswerten. Zunächst
  Abweichungen zählen, bevor der Cache die Sichtprüfung ersetzt. An
  Hügelkuppen, an Mineneingängen und bei schnellen Drehungen testen.

### Steuerung, Physik und Missionslogik

- **Mausbelegung.** Im bisherigen Build belegen [Seitentaste X1][x1] und
  [Mausrad abwärts][wheel] beide Platz 5. Die [Änderung von stev0760][mbuttons]
  betrifft auch die mittlere und rechte Taste. Einen vorhandenen Piloten laden
  und alle Belegungen prüfen. Mit den [Mauszeigertests von tiglate][tigmouse]
  prüfen, dass die Menüskalierung die Rohdaten im Flug unverändert lässt.
- **Flug und Wiedereinstieg.** Nach dem Flugmanöver von Tartarus bei 30, 60
  und 120 FPS Endposition und Ausrichtung vergleichen. Für den [Wechsel
  zwischen Controller-Modi][vrctrl] im Flug einen Dialog öffnen, weiterfliegen
  und nach dem Tod wieder einsteigen. Eine gehaltene Flugtaste darf keinen
  Dialog versehentlich bestätigen.
- **Guide-Bot.** [Tartarus beschreibt zwei offene Probleme][botnotes]. Bei
  der [Neuplanung][aigoal] dient die Position des Wegabschnitts direkt als
  Index. Die [Wegverwaltung][aipath] liest bei dynamischen Wegen zuerst die
  zugehörige `path_id`. Zwei Roboter testen, deren lokale Indizes und
  Speicherplätze auseinanderfallen. Der gemeldete Weg vom Außengelände in
  die Mine in Level 2 ist ein eigener Testfall.
- **Übertragbarkeit.** Die [Korrektur von blackf0rk in Piccu][picfix]
  betrifft den alten Downloader. Der [Community-Build verwendet bereits
  einen anderen HTTP-Client][http]. Ein Abbruch beim Laden der Serverliste
  bleibt ein sinnvoller Testfall.

## Spielbare Builds vergleichen

1. Einen Fehler auf einem festgehaltenen Quellstand nachstellen. Prüfen, was
   Upstream bereits übernommen hat. Den Fehlerfall und einen unverändert
   funktionierenden Fall mit Tests absichern.
2. Für Außenbereiche in einem Release-Build dieselbe Ansicht in
   [Retribution, Level 15][level15] und eine Innenansicht als Kontrolle
   verwenden. CPU, GPU, Treiber, Auflösung, Sichtfeld, FPS-Limit und VSync
   festhalten. Mit 1920 × 1200, maximaler Sichtweite und Geländedetail 28 beginnen.
3. Nach dem Aufwärmen pro Konfiguration dreimal 30 Sekunden messen. Median
   und 99. Perzentil der Bildzeiten, Zeichenbefehle und übertragene Bytes je
   Bild vergleichen. Bei 60 FPS bleiben rund 16,7 ms pro Bild. Vor der
   Übernahme auch Vergleichsbilder prüfen.
4. Eine funktionierende Version als Referenz behalten. Einen alten Spielstand
   laden, erneut speichern und laden, ein Level wechseln und einen Wiedereinstieg
   prüfen. Bei gemeinsamem Code Retribution und Mercenary einbeziehen.

## Herkunft und Lizenz

Die [Regeln zur Quellenangabe][agents] gelten für jede Übernahme. Alle neun
geprüften Projekte führen im Wurzelverzeichnis denselben [GPLv3-Text][license].
Für jeden Beitrag die einzelnen Dateien, Abhängigkeiten und zugehörigen
Hinweise prüfen. Bei Veröffentlichungen die Vorgaben für die Weitergabe von
[Quellcode][gplsrc] und [Binärpaketen][gplbin] beachten. Die Spieler stellen
die [Originalspieldaten][assets] selbst bereit.

Ein englischer PR mit einer eigenen Umsetzung der Korrektur für Missionsnamen
könnte die Herkunft so angeben.

> The regression case comes from stev0760's [Matcen report][matdot].
> The [original fix][matfix] informed this independent implementation for
> Descent 3.

Bei einer Portierung den übernommenen Code und die lokalen Änderungen benennen.
Die ursprünglichen Autoren und die vollständigen Commit-Links in der
Git-Historie erhalten.

[up]: https://github.com/DescentDevelopers/Descent3/tree/f139fddff5cf50868c882b8e3c2f081419a5bfc7
[dev]: https://github.com/ixylon88/Descent3/tree/8c2fbe14d1e00ccb7f9495bf13946937cfca3a35
[version]: https://github.com/DescentDevelopers/Descent3/blob/f139fddff5cf50868c882b8e3c2f081419a5bfc7/CMakeLists.txt#L32-L35
[preset]: https://github.com/ixylon88/Descent3/pull/9
[upload]: https://github.com/ixylon88/Descent3/pull/10
[matcen]: https://github.com/stev0760/Descent3
[matfix]: https://github.com/stev0760/Descent3/commit/f36cb5587ea06f45ce3f281effe949247a34ffba
[matlist]: https://github.com/stev0760/Descent3/blob/0460cc4c29279b22de8b96e4cb3cf65a7abd405c/matcen-docs/UPSTREAM_PATCHES.md#L1-L27
[pocket]: https://github.com/qwixilver/D3Pocket
[pcommit]: https://github.com/qwixilver/D3Pocket/commit/0ea6cc037734a5722157fa7f3bae69a13d028f27
[pbase]: https://github.com/qwixilver/D3Pocket/blob/7cf590e2be201a02c6379aa6198e3ae881e2685d/CHANGES.md#L123-L130
[piccu]: https://github.com/InsanityBringer/PiccuEngine
[picbuild]: https://github.com/InsanityBringer/PiccuEngine/commit/2f8405a61573f95b9a4042605f64286ca20c31d5
[picrebuild]: https://github.com/InsanityBringer/PiccuEngine/commit/6abddc867e032738d82786b76af696ad16f90879
[tiglate]: https://github.com/tiglate/Descent3
[tigtest]: https://github.com/tiglate/Descent3/commit/83e8627d757696f2c47f4fe7d9a78857d4ae7100
[tiginput]: https://github.com/tiglate/Descent3/commit/10172892e61353cbe3ee88c58d094c8fe2ea4c85
[pyra]: https://github.com/micha2358/Descent3-Pyra
[pycommit]: https://github.com/micha2358/Descent3-Pyra/commit/969aa1691234a3619d5e73759807bcaf0cedc6f6
[dreamcast]: https://github.com/nastys/Descent3-console-ports
[dcommit]: https://github.com/nastys/Descent3-console-ports/commit/26e70e83fe1617f9743cb7f8768231a49f7ec1aa
[remaster]: https://github.com/hurleybird/Descent-3MASTERED
[roomcache]: https://github.com/hurleybird/Descent-3MASTERED/commit/af715c7375a67d25acf8ecb6fff08691b98e82c7
[remfix]: https://github.com/hurleybird/Descent-3MASTERED/commit/ee65a3561ed6a64fd22aa06f0a90f4659b60bc54
[rembase]: https://github.com/hurleybird/Descent-3MASTERED/blob/664aefc7ccbd83b9899522d7d35d418d2821067a/README.md#L1-L9
[tartarus]: https://github.com/Darian-Frey/Tartarus
[flight]: https://github.com/Darian-Frey/Tartarus/commit/7ec1d4ef1bd04ff8f3b819895c2787312039a4e8
[bottrack]: https://github.com/Darian-Frey/Tartarus/commit/7b2ffcd40ed91f2db02625dd29be9103a04d0dc2
[vr]: https://github.com/SgtBilko76/Descent3-VR
[vrmenu]: https://github.com/SgtBilko76/Descent3-VR/commit/2b5423993cb18be06941ae9639a7e22c770bf8cb
[vrdeath]: https://github.com/SgtBilko76/Descent3-VR/commit/cac2ad4a206efdc6e72db6671a52a0c50a3f5f25
[upname]: https://github.com/DescentDevelopers/Descent3/blob/f139fddff5cf50868c882b8e3c2f081419a5bfc7/Descent3/Mission.cpp#L705-L717
[devname]: https://github.com/ixylon88/Descent3/blob/8c2fbe14d1e00ccb7f9495bf13946937cfca3a35/Descent3/Mission.cpp#L705-L717
[matdot]: https://github.com/stev0760/Descent3/blob/0460cc4c29279b22de8b96e4cb3cf65a7abd405c/matcen-docs/UPSTREAM_PATCHES.md#L398-L418
[cli]: https://github.com/ixylon88/Descent3/blob/8c2fbe14d1e00ccb7f9495bf13946937cfca3a35/Descent3/Mission.cpp#L749-L755
[gam]: https://github.com/ixylon88/Descent3/blob/8c2fbe14d1e00ccb7f9495bf13946937cfca3a35/Descent3/Mission.cpp#L1759-L1772
[cell]: https://github.com/ixylon88/Descent3/blob/8c2fbe14d1e00ccb7f9495bf13946937cfca3a35/Descent3/terrainrender.cpp#L3085-L3123
[gl]: https://github.com/ixylon88/Descent3/blob/8c2fbe14d1e00ccb7f9495bf13946937cfca3a35/renderer/HardwareOpenGL.cpp#L1323-L1342
[pockettest]: https://github.com/qwixilver/D3Pocket/blob/7cf590e2be201a02c6379aa6198e3ae881e2685d/tests/FrameTest.cpp#L1-L95
[pstream]: https://github.com/qwixilver/D3Pocket/blob/7cf590e2be201a02c6379aa6198e3ae881e2685d/engine/renderer/FrameStream.h#L23-L65
[batch]: https://github.com/DescentDevelopers/Descent3/issues/794
[pmeasure]: https://github.com/qwixilver/D3Pocket/blob/7cf590e2be201a02c6379aa6198e3ae881e2685d/engine/renderer/ShaderProgram.h#L178-L203
[picpath]: https://github.com/InsanityBringer/PiccuEngine/blob/aa84394e05d1e181f62cc599b5193f132503110e/Descent3/render.cpp#L3429-L3438
[picmesh]: https://github.com/InsanityBringer/PiccuEngine/blob/aa84394e05d1e181f62cc599b5193f132503110e/Descent3/newrender.cpp#L684-L738
[picupdate]: https://github.com/InsanityBringer/PiccuEngine/blob/aa84394e05d1e181f62cc599b5193f132503110e/Descent3/newrender.cpp#L740-L764
[picguard]: https://github.com/InsanityBringer/PiccuEngine/blob/aa84394e05d1e181f62cc599b5193f132503110e/Descent3/newrender.cpp#L801-L812
[retained]: https://github.com/hurleybird/Descent-3MASTERED/blob/664aefc7ccbd83b9899522d7d35d418d2821067a/Descent3/retained_room.cpp#L66-L117
[tiglife]: https://github.com/tiglate/Descent3/blob/6152d2d49dff2a78b4d2e9aa8df7eb33b4dd5c24/renderer/tests/lifecycle_tests.cpp#L451-L525
[pybench]: https://github.com/micha2358/Descent3-Pyra/blob/969aa1691234a3619d5e73759807bcaf0cedc6f6/benchmark-pyra.sh#L1-L20
[pybuffer]: https://github.com/micha2358/Descent3-Pyra/blob/969aa1691234a3619d5e73759807bcaf0cedc6f6/renderer/ShaderProgram.h#L126-L177
[dchill]: https://github.com/nastys/Descent3-console-ports/blob/1a0bb5237bf94a8dc86ddcf6a9d739a243c5d284/Descent3/TerrainSearch.cpp#L423-L467
[visibility]: https://github.com/ixylon88/Descent3/blob/8c2fbe14d1e00ccb7f9495bf13946937cfca3a35/Descent3/TerrainSearch.cpp#L512-L544
[x1]: https://github.com/ixylon88/Descent3/blob/8c2fbe14d1e00ccb7f9495bf13946937cfca3a35/ddio/lnxmouse.cpp#L229-L246
[wheel]: https://github.com/ixylon88/Descent3/blob/8c2fbe14d1e00ccb7f9495bf13946937cfca3a35/ddio/lnxmouse.cpp#L363-L379
[mbuttons]: https://github.com/stev0760/Descent3/commit/dc63136cb3af657635805222f63515f27df60aef
[tigmouse]: https://github.com/tiglate/Descent3/blob/6152d2d49dff2a78b4d2e9aa8df7eb33b4dd5c24/ddio/tests/ddio_tests.cpp#L63-L96
[vrctrl]: https://github.com/SgtBilko76/Descent3-VR/blob/37242b3eac94516d7a2465089cfebd06c20c5e72/quest/CHANGELOG.md#L14-L24
[botnotes]: https://github.com/Darian-Frey/Tartarus/blob/ec36f43da297cf40bfcbe6d2a11922d0357d00f2/BUGS.md#L33-L55
[aigoal]: https://github.com/DescentDevelopers/Descent3/blob/f139fddff5cf50868c882b8e3c2f081419a5bfc7/Descent3/AIGoal.cpp#L742-L795
[aipath]: https://github.com/DescentDevelopers/Descent3/blob/f139fddff5cf50868c882b8e3c2f081419a5bfc7/Descent3/aipath.cpp#L202-L218
[picfix]: https://github.com/InsanityBringer/PiccuEngine/commit/14ed94393692ecbd50694f8e1dd0bfeca03ab556
[http]: https://github.com/ixylon88/Descent3/blob/8c2fbe14d1e00ccb7f9495bf13946937cfca3a35/netcon/inetfile/CMakeLists.txt#L1-L15
[level15]: https://github.com/DescentDevelopers/Descent3/issues/560#issuecomment-2346827966
[agents]: ../AGENTS.md#crediting-work-from-other-projects
[license]: ../LICENSE
[gplsrc]: https://github.com/DescentDevelopers/Descent3/blob/f139fddff5cf50868c882b8e3c2f081419a5bfc7/LICENSE#L195-L244
[gplbin]: https://github.com/DescentDevelopers/Descent3/blob/f139fddff5cf50868c882b8e3c2f081419a5bfc7/LICENSE#L245-L292
[assets]: https://github.com/DescentDevelopers/Descent3/blob/f139fddff5cf50868c882b8e3c2f081419a5bfc7/README.md#L3-L5
