# Descent 3 forks and ports

**English** · [Deutsch](Descent3-Forks.de.md)

Reviewed on December 31, 2026 against [DescentDevelopers/Descent3 at f139fddf][up]
and the [previous community build at 8c2fbe14][dev]. The upstream source
declares [version 1.6.0][version]. The [detail presets][preset] and
[single-UV upload fix][upload] were present in that community build.

The first two candidates are a reproducible mission filename error and a
way to measure terrain draw calls. The other projects offer specific fixes
and test techniques worth checking against the same baseline. Each entry
identifies the work examined and a test for a possible port.

## Projects and original contributions

| Project | Original author and commit | What to investigate |
| --- | --- | --- |
| [Matcen][matcen] | stev0760 · [f36cb558][matfix] | Preserve dots in mission names. The project lists [15 fixes][matlist], several of which affect single player. |
| [D3 Pocket][pocket] | qwixilver · [0ea6cc03][pcommit] | Batch adjacent compatible draws and measure submitted work. The Android port identifies [the same upstream revision][pbase]. |
| [Piccu Engine][piccu] | InsanityBringer · [2f8405a6][picbuild], [6abddc86][picrebuild] | Build room geometry once and update individual rooms when faces change. |
| [Descent3 for Linux][tiglate] | tiglate · [83e8627d][tigtest], [10172892][tiginput] | Test failed renderer startup, reopening the display and mouse motion at different resolutions. |
| [Descent3-Pyra][pyra] | micha2358 · [969aa169][pycommit] | Compare vertex upload strategies independently of batching and resolution. |
| [Descent3 Console Ports][dreamcast] | nastys · [26e70e83][dcommit] | Reuse recent terrain visibility results on the Dreamcast and retest hidden regions sooner. |
| [Descent 3MASTERED][remaster] | hurleybird · [af715c73][roomcache], [ee65a356][remfix] | Retain room geometry and clear cached portal connections at level changes. This project [builds on Piccu Engine][rembase]. |
| [Tartarus][tartarus] | Darian-Frey · [7ec1d4ef][flight], [7b2ffcd4][bottrack] | Repeat flight maneuvers at different frame rates and inspect Guide-Bot routes. |
| [Descent3-VR][vr] | SgtBilko76 · [2b542399][vrmenu], [cac2ad4a][vrdeath] | Separate controller input for flight, in-game dialogs and respawn. |

## Isolated checks

Both checks ran on Linux with GCC 14.2 in C++17 mode at `-O0` and `-O2`.
They exercised filename construction and command generation. Full playtests,
image comparisons and hardware timings remain open.

### Mission names with more than one dot

The [upstream lookup][upname] and [previous community lookup][devname]
remove `.mn3`, then replace what looks like another extension. For
`name1.1.mn3` this drops the version number. In [Matcen's fix][matdot],
stev0760 appends the new suffix to the complete stem.

| Case | Upstream and previous community build | Matcen |
| --- | --- | --- |
| [Launch argument][cli] `-mission name1.1` | `name1.mn3` | `name1.1.mn3` |
| Mission descriptor in `name1.1.mn3` | `name1.msn` | `name1.1.msn` |
| [Add-on table][gam] for `name1.1.mn3` | `name1.gam` | `name1.1.gam` |
| Special case `d3_2.mn3` | `d3.msn` | `d3.msn` |

A regression test should cover all three paths together. The isolated check
also preserved the expected results for `d3.mn3`, `merc.mn3`, a simple
custom mission and an argument that already ends in `.mn3`. A follow-up
playtest needs an archive with a matching dotted descriptor name.

### Two visible terrain triangles

The [terrain path][cell] submits two triangles separately to [OpenGL][gl]
at the finest level of detail. The earlier single-UV fix reduced upload size
without changing the number of draws.

D3 Pocket's unmodified [frame test][pockettest] passed, including its
25,000-quad case. A separate check fed the terrain vertex indices into
[FrameStream][pstream] and recorded its output using a simulated draw callback.

| Visible triangles | Render state | Draw commands | Vertex entries |
| --- | --- | ---: | ---: |
| Neither | Unchanged | 0 | 0 |
| Upper left or lower right alone | Unchanged | 1 | 3 |
| Both | Unchanged | 1 | 6 |
| Both | Changed between triangles | 2 | 6 |

The [terrain proposal in #794][batch] uses a four-vertex fan in the order
`3, 0, 1, 2` to preserve the diagonal of one fully visible cell. D3 Pocket
expands the fan into six triangle-list entries and can combine several cells.
Compare the two approaches separately. Check winding, both UV sets, lightmap
seams, clipping and transparency order. Track [requests, uploads and actual
draw calls][pmeasure] independently.

## Other checks worth running

### Renderer and visibility

- **Room geometry.** Piccu's [alternate renderer][picpath] builds [room
  meshes][picmesh] and checks for [destroyed faces and texture changes][picupdate].
  Its [level initialization][picguard] only builds those meshes when
  `NDEBUG` is undefined. Start with one unchanged room, then break glass
  and change textures. To test 3MASTERED's [cache cleanup][retained],
  load another level that reuses the same room numbers. The Level 2 crash
  fixed by hurleybird concerned that fork's cache.
- **Renderer lifetime.** Use tiglate's [renderer tests][tiglife] as a model
  for a failed initialization, a retry, a resolution change and a clean exit.
  Check resource ownership at each step.
- **Upload costs.** The Pyra [benchmark script][pybench] varies batching,
  state caching and [buffer streaming][pybuffer]. Keep the internal render
  resolution fixed and change one variable at a time. Repeat measurements
  on the target desktop driver.
- **Terrain visibility.** Compare the [Dreamcast visibility cache][dchill]
  with the [existing terrain checks][visibility]. Count disagreements before
  using the cache to skip work. Test ridge lines, fast turns and mine entrances.

### Controls, physics and mission logic

- **Mouse bindings.** In the previous build, [the X1 button][x1] and
  [wheel down][wheel] both used slot 5. [stev0760's mapping change][mbuttons]
  also affects middle and right buttons. Load an existing pilot and check
  every binding. Use [tiglate's cursor tests][tigmouse] to check that scaling
  menus leaves raw flight input unchanged.
- **Flight and respawn.** Compare the final position and orientation after
  the Tartarus maneuver at 30, 60 and 120 FPS. Check [controller mode changes][vrctrl]
  by opening a dialog during flight, returning to the game and respawning.
  A held flight button should never confirm a dialog by accident.
- **Guide-Bot routing.** [Tartarus reports two open problems][botnotes].
  The [goal update][aigoal] indexes a dynamic path by its position, while
  [path traversal][aipath] looks up its assigned `path_id`. Test with two
  robots whose path slots differ from their local indices. The reported
  Level 2 route from terrain into the mine is a separate reproduction case.
- **Checking applicability.** [blackf0rk's Piccu fix][picfix] addresses
  an older downloader. The [community build uses a different HTTP client][http].
  An interrupted server list download is still a useful test case.

## Comparing playable builds

1. Reproduce one issue on a pinned revision, check what upstream has already
   adopted, and protect the affected case and an unaffected case with tests.
2. For outdoor performance, use the same [Retribution Level 15 view][level15]
   and an indoor control in a Release build. Record the CPU, GPU, driver,
   resolution, field of view, frame cap and VSync. Start at 1920 × 1200 with
   maximum view distance and terrain detail 28.
3. After warm-up, record three 30-second runs per configuration. Compare
   median and 99th-percentile frame times, draw counts and bytes uploaded per
   frame. At 60 FPS the frame budget is about 16.7 ms. Check images alongside
   timings before accepting a performance change.
4. Keep a known working build for comparison. Load an older save, save again,
   reload, change levels and respawn. Include Retribution and Mercenary for
   changes to shared code.

## Attribution and licensing

Follow the [project attribution rules][agents]. The nine repositories reviewed
here carry the same top-level [GPLv3 text][license]. Check the individual files,
third-party dependencies and applicable notices for each contribution.
Follow the [source distribution][gplsrc] and [binary distribution][gplbin]
requirements when packaging a release. Players provide the
[original game data][assets].

For example, a PR that independently implements the dotted filename correction
could include this credit.

> The regression case comes from stev0760's [Matcen report][matdot].
> The [original fix][matfix] informed this independent implementation for
> Descent 3.

For a port, identify the code that was adapted and the changes made locally.
Keep the original author's credit and full commit URL in the Git history.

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
