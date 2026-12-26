# Development

How the project is built and what to watch when changing it. The physics is described in [model.md](model.md).

The interface speaks of belts. The code, the tables and these technical notes call them bands.

## Letters and numbers of the belts

The letters go by altitude, from the bottom up: A is the lower belt, B is BELT, C the upper and D the outer one. The code and the tables count the belts in another order, because BELT was once called A:

| Belt | Letter | Number | Bit in a selection |
|---|---|---|---|
| BELT | B | 0 | 1 |
| Lower | A | 1 | 2 |
| Upper | C | 2 | 4 |
| Outer | D | 3 | 8 |

The numbers, the bits and the file names have not changed with the letters, because other scripts read these files. So `core_A.py` and `core_A.csv` are about BELT, by its old letter. In `simulator.src`, `codes` gives the letter of a number, and `order` lists the numbers in the order of the letters.

## From model to page

```
model/layout.cpp ->  data/layout.bin   (orbits of all bands for 229 areas)
data/layout.bin  ->  model/bands.cpp  ->  data/bands.bin   (light and shading)
data/layout.bin  ->  model/heat.cpp   ->  data/heat.bin    (where the panel heat goes)
data/layout.bin  ->  model/sparse.cpp ->  data/sparse.bin  (heat of bands with fewer orbits)
built page       ->  model/pressure_check.cpp -> data/fan.csv  (deflected light that meets panels)
built page       ->  tests/default_plan.js -> data/plan.bin  (orbits of the default panels under light pressure)
built page       ->  tests/ribbon_plan.js -> data/ribbon_plan.bin  (orbits of the ribbons for the default properties)
data/ribbon_plan.bin -> model/ribbon.cpp -> data/ribbon_bands.bin, data/ribbon_heat.bin  (light, shading and heat of ribbons)
model/annual.cpp ->  data/surface.bin  (Surface mode)
model/surface_heat.cpp -> data/surface_heat.bin  (heat and light from Earth in Surface mode)
model/layout.cpp ->  data/shapes.csv, model/core_A.py -> data/core_A.csv  (only for the figure of panel shapes)

src/simulator.src + data/ + model/  ->  src/build.py  ->  ponfilenok-belt.html
```

`model/panel.hpp` holds the shape of the panel, its turn and the room that it needs, for all C++ programs. The acute angle of the rhombus is one number there, `ANGLE`. `MAIN` lists the seven areas with a button. `allAreas` in `layout.cpp` adds those of the graph, which `bands` and `heat` calculate with fewer samples. The page reads the angle and the step between orbits from `layout.bin`. A new angle needs new tables.

`ponfilenok-belt.html` is generated. Edit `src/simulator.src` and rebuild, because the build overwrites any change made in the HTML.

## Recalculating the tables

This is needed only after a change in `model/`. It takes a C++17 compiler and Python 3. Run in `model/`, in this order:

```bash
clang++ -std=c++17 -O3 -pthread layout.cpp -o layout && ./layout > ../data/layout.bin
clang++ -std=c++17 -O3 -ffast-math -pthread bands.cpp -o bands && ./bands ../data/layout.bin > ../data/bands.bin
clang++ -std=c++17 -O3 -ffast-math -pthread heat.cpp -o heat && ./heat ../data/layout.bin > ../data/heat.bin
clang++ -std=c++17 -O3 -ffast-math -pthread sparse.cpp -o sparse && ./sparse ../data/layout.bin > ../data/sparse.bin
clang++ -std=c++17 -O3 -ffast-math annual.cpp -o annual && ./annual 0 > ../data/surface.bin
clang++ -std=c++17 -O3 -ffast-math surface_heat.cpp -o surface_heat && ./surface_heat > ../data/surface_heat.bin
```

The figure in `model.md` needs `core_A.csv` and `shapes.csv`. The last number is the largest area without shade:

```bash
python3 core_A.py > ../data/core_A.csv
echo shape,area_km2,orbits,panels,direct_light_PW > ../data/shapes.csv
./layout curve 50 1 1 241000 | awk -F, 'NR>1{print "rhombus,"$1","$2","$3","$5}' >> ../data/shapes.csv
./layout curve 50 0.3333333333333 1 81000 | awk -F, 'NR>1{print "parallelogram,"$1","$2","$3","$5}' >> ../data/shapes.csv
python3 ../docs/panel_shapes.py
```

On a 10-core Mac `heat` takes about an hour and a half of processor time, 10 to 30 minutes in all, and `sparse` a few minutes. `layout` takes up to two minutes and `bands` five to ten. With the same compiler and flags the tables come out byte for byte the same. Other flags can change the last digits.

Useful checks:

```bash
./layout limits
./layout check
./bands ../data/layout.bin print 100
./bands ../data/layout.bin check 10000 85
./heat ../data/layout.bin print 100
./surface_heat print ../data/surface.bin
./sparse ../data/layout.bin print
```

`limits` finds the last two main areas again. The `check` of `bands` compares the model with individual panels on date 85 of 180.

`fan.csv` needs the orbits that the built page calculates. After a change of the orbits or the beam, build the page, run this in `model/` for about a minute and build again. The orbits do not depend on `fan.csv`:

```bash
clang++ -std=c++17 -O3 -ffast-math -pthread pressure_check.cpp -o pressure_check
for d in 1 10 100 1000 10000 241000 11750000; do
  node ../tests/pressure_layout.js 300 30 $d > layout.txt && ./pressure_check layout.txt row
done > ../data/fan.csv
```

Its sums for 1 km² are also the values of `fanLost` in `simulator.src` and `LOST` in `pressure_check.cpp`. The orbits depend on them slightly, so the values follow from repeated runs.

`plan.bin` holds the orbits of the default panels under light pressure for all areas. The page could calculate them, but would open two to three seconds later. After any change of `layout.bin`, the default panels or `packing`, build the page, run this in the main folder for some seconds and build again. The build warns if the file belongs to another `layout.bin`, and `npm test` fails if it is out of date:

```bash
node tests/default_plan.js > plan.bin && mv plan.bin data/
```

The ribbons have their own tables. After any change of the default properties or of the ribbon part of `packing`, build the page, run this in the main folder for less than a minute and build again. `npm test` fails if the orbits are out of date:

```bash
node tests/ribbon_plan.js > ribbon_plan.bin && mv ribbon_plan.bin data/
clang++ -std=c++17 -O3 -ffast-math -pthread model/ribbon.cpp -o model/ribbon
model/ribbon data/ribbon_plan.bin bands > data/ribbon_bands.bin
model/ribbon data/ribbon_plan.bin heat > data/ribbon_heat.bin
model/ribbon data/ribbon_plan.bin print 10
```

The last line prints one design as text. To fly ribbons with `pressure_check`, write their orbits with `node ../tests/pressure_layout.js 300 30 ribbon 28.9 0.017 > layout.txt`.

`ribbon_swing.cpp` calculates the swing and the twist of one stiff ribbon. Its numbers are the length and width in km, g/m², altitude in km, eccentricity, damping, offset of the light in % and, if needed, the number of orbits and the stiffness with which the beam holds the twist:

```bash
clang++ -std=c++17 -O3 model/ribbon_swing.cpp -o model/ribbon_swing
model/ribbon_swing 28.9 0.017 300 2436 0.004 0.05 1 600 10
```

The rule for the gap along the orbit stands only in `neededGap` of `simulator.src`. `ribbon_plan.bin` carries its value to `ribbon.cpp`. After a change of the flight, of the width or of the assumptions, find the smallest gap again: `pressure_check layout.txt neighbours B 3 1 blind 0.74` flies ribbons with a gap of 0.74 m. The word `passive` at the end leaves out the control of the twist. `orbits B 3 flat` flies ribbons that do not twist at all. The program stops if the place of a ribbon is no longer a number.

For other panels the page itself places the orbits under light pressure. `pressure_check` tests this layout for a density, a deflected share and an area. Its mode `row` prints one line of `fan.csv`. `orbits` tests all pairs of neighbours. The bands and the number of years can follow, for example `orbits B 3`, which takes about a minute. All bands for three years take several minutes. `neighbours` flies two panels next to each other on every orbit. The difference in mass in % can follow the years, and then `blind`, with which the control does not know this difference. Ribbons also swing and twist there. The gap in metres can follow, otherwise it is that of the layout. `rise` flies ribbons for a year and finds how high they raise the beam and what their light meets then. `light` takes about 20 seconds. `bands orbits` finds the light of these orbits, to compare with the estimate of the page:

```bash
node ../tests/pressure_layout.js 300 30 1 > layout.txt
clang++ -std=c++17 -O3 -ffast-math -pthread pressure_check.cpp -o pressure_check
./pressure_check layout.txt orbits B 3
./pressure_check layout.txt neighbours B 3
./pressure_check layout.txt neighbours B 3 1 blind
./pressure_check layout.txt light
./bands ../data/layout.bin orbits layout.txt
```

## Table formats

All binary tables are little-endian. Only `layout.bin`, `plan.bin` and `ribbon_plan.bin` have a header.

| File | Content |
|---|---|
| `layout.bin` | float64 angle of the rhombus, float64 step between orbits per √S, int32 number of areas. For each area: float64 km², float64 lowest altitude in A; int32 number of orbits, for each float64 altitude and int32 panels; int32 number of dates, 0 or 180 if BELT has one orbit, for each 3 float32: turn of the panels, their area in Earth's shadow, sunlight taken from Earth |
| `bands.bin` | For each area: 4 float32 annual shadow losses, 24 float32 shares regained without Earth's shadow and 24 float32 without self-shading, all weighted by sunlight; 45 dates of 39 uint16 shares, scaled by 65,535 |
| `core_A.csv`, `shapes.csv` | Only for `docs/panel_shapes.py`: light of BELT by panel area for several shapes |
| `heat.bin` | For each area, for each band selection 1–15 without empty bands, for each band in it: 6 uint16 shares, scaled by 65,535: heat that reaches B, A, C, D and Earth, and the part for Earth weighted by the cosine of the solar zenith angle. Then 7 int16 with the same scale: the last share for the side towards the Sun, as a mean and three harmonics of the date |
| `sparse.bin` | 4 bands × 3 shares of the orbits (0, 0.5, 1) × 4 float32 shares of heat, described in `sparse.cpp` |
| `fan.csv` | For the default panels and the seven main areas: area of one panel, area of all panels in B, A, C and D in km², then 16 shares of the deflected light of B that meets B, A, C and D, the same for A, C and D |
| `plan.bin` | float64 density in g/m², deflected share and absorptance in %, uint32 CRC-32 of `layout.bin`. int32 number of areas, for each: float64 km², int32 number of orbits, their float64 altitudes, int32 panels and float32 eccentricities. int32 number of altitudes for the steering beam, for each: float64 altitude, 64 uint16 directions in 0.0001 radians, 64 uint16 shares in 0.0001 |
| `ribbon_plan.bin`, `ribbon_bands.bin`, `ribbon_heat.bin` | Described in `tests/ribbon_plan.js` and `model/ribbon.cpp`. The tables follow the lengths of the plan |
| `surface.bin` | 180 dates × 16 band selections × 29 float32 in PW at the mean distance from the Sun |
| `surface_heat.bin` | 4 float32 areas of B, A, C and D in km²; for each band selection 1–15, for each band in it: 14 float32 described in `surface_heat.cpp` |

The 39 shares per date are 24 received shares (B 4, A 4, C 8, D 8, for the band selections listed in `KEEP`) and 15 values of light diverted from Earth, multiplied by 4. In band selections B = 1, A = 2, C = 4, D = 8.

The tables contain geometry only. The page multiplies them by the sunlight of each date (`flux`). The exceptions are the 52 annual shadow values in `bands.bin`, which already include it.

## The build

`build.py` replaces placeholders in the template with the tables and Earth maps. It also checks the tables: the areas, altitude limits, spacing between orbits and the size of every table. It stops on any mismatch.

The tables are stored as raw deflate, which the page unpacks with its own `inflate()`. The result is one HTML file of about 3 MB that works without a server or a connection. The tables and maps stand in it before the main script, as base64 text in parts of 64 KB (`<script type="text/plain" class="part …">`).

## The page

All code is in `src/simulator.src`, in plain JavaScript without libraries.

While the page opens, only the line with the name and a bar are visible (class `loading` on the root element). A short script, `opening`, stands before the tables. It chooses the language, makes its button work and moves the bar, which counts the parts of the tables that have arrived. Then the page opens in a fraction of a second, because the orbits for the default properties are ready in `ribbonPlan` and `prebuilt`. `packing` is needed only for other panels. Its slow first part, the same for all panels, starts in short pieces when the panel properties open (`prepareOrbits`).

| Part | Where to look |
|---|---|
| Sunlight and seasons | `season`, `flux` |
| Tables and power | `layouts`, `shareOf`, `bandPower`, `swarmSeries`, `powerRow` (one date), `sizeTotals` |
| Orbits under light pressure | `fan`, `fanShare` (deflected light), `packing` (orbits), `prebuilt` (orbits of the default panels), `prepareOrbits`, `layOut` and `setOrbits` (put them into `layouts`), `thinned`, `brighter`, `earthPart` and `sharesOf` (effect of fewer panels) |
| Ribbons | `mode` is 2 for Ribbons, 1 for Rhombi, 0 for Surface. `ribbonPlan`, `setRibbons`, `packing.ribbon` (orbits), `neededGap` (gap between neighbours), `facing` (angle to the Sun), `stripMesh`, `ribbonPlane`, `ribbonBeams`, `ribbonFlashes`, `ribbonFrame` (drawing). `design` is the key of the chosen entry of `layouts`: the area of a rhombus, or for a ribbon its name with the area, such as `ribbon 1` |
| Sunlight reflected by Earth | `reflected`, `waves`, `received` |
| Panel properties, temperature, heating of Earth | `panelNow`, `heatShares`, `surfaceShares`, `heatBalance`, `updateHeat` |
| Mutual influence table | `influence`, `influenceTotal`, `updateInfluence`, `earthShadow`, `selfShadow`, `takenFromEarth`, `heatBalance` (`flow`) |
| Panel view and panel properties | `inset`, `placePanelTools`, `setPanel` |
| Dark side of the panels | `infraredColor`, `backColors` |
| Sunlit side of the panels, reflection of the Sun in it, flashes of deflected light | `bandTones`, `mirrorStrength`, `sunRadius`, `imageColors`, `sheenColors`, `aims` (in `packing`), `steeringBeams`, `beamsOf`, `beamRose` (rays in Panel view), `flashes`, `drawFlashes`, `brightestSide` and `aimSide` (Side view) |
| Warming of Earth | `warmingPerWatt`, `roughFrom`, `degrees` |
| The Sun in the background | `sunPoint`, `drawSun` |
| Panel shading | `openLight`, `surfacePower`, `cycleMetric` |
| Shape and turn of the panels | `panel` (the rules of `panel.hpp`), `turnOf`, `spin` |
| 3D scene: a software renderer that draws every pixel | `mesh`, `panelMesh`, `ribbonMesh`, `paint` |
| Shadows in the scene | `makeLight`, `veil`, `cast` |
| Magnifier | `drawLens` |
| Satellite imagery | `planTiles`, `loadTile`, `useImagery` |
| Graphs | `curve` (year), `drawSweep` (area) |
| Languages, link to the website | `tr`, `dec`, `plural`, `russian`, `setLanguage` |

The scene draws shadows for one moment and one central ray. The power figures come from the tables, not from the picture. The tests compare the two.

## Languages

The English text in the code is the original. Texts that the code writes give both versions at the same place: `tr('Now','Сейчас')`. `dec` sets the decimal sign and `plural` picks the Russian form after a number. The fixed texts of the markup are translated by the list `russian`, whose keys are the English texts. `setLanguage` switches the page without a reload and keeps all settings.

At the start, `?lang=ru` or `?lang=en` in the address decides, then the last choice on this computer, then the language of the browser. `tests/language.js` fails if a text has no translation or if the two versions show different figures.

`data/belt.svg` is the logo of the simulator: Earth and the belt. `data/logo.png` is the icon of Entropianism, cut out of the logo on its website.

Hints of buttons and links are in `data-hint`, not in `title`, because browsers show a title only after about a second. Values and settings explain themselves with `data-tip`, drawn by CSS. Both appear after 0.3 s.

## Values kept in several places

Some values are repeated, because each model file can be used on its own. Change them together:

| Value | Files |
|---|---|
| Band limits 800, 1,442, 2,434, 3,272 km | `simulator.src`, `annual.cpp`, `bands.cpp`, `surface_heat.cpp`; without the lowest also `heat.cpp`, `sparse.cpp`, `pressure_check.cpp`; those of B also in `panel.hpp`, `core_A.py`, `build.py` and the tests |
| Lowest altitude of a panel edge, 800 km, the same as the lower limit of A | `panel.hpp`, `simulator.src` (`packing`: `FLOOR`, `lowest`), `build.py` and the tests |
| BELT orbit at 2,429 km | `panel.hpp`, `core_A.py`, `simulator.src` (`packing`) |
| Packing rules: 23.72°, 0.272°, 0.1%, orbits below 2,430 km, turn of the panels, 1.01 bases | `panel.hpp`, `simulator.src` (`panel`, `packing`); the first four also in `core_A.py` |
| Deflected beam: a fan of 6.94° above the panel, 100 km above Earth, share lost on panels | `pressure_check.cpp`, `simulator.src` (`fan`, `fanLost`, `packing`), `ribbon.cpp` |
| Ribbons: the width of 17 m, 0.06% more step between neighbours, 5% of the deflected light lost on ribbons | `simulator.src` (`RIBBON`, `packing`), `ribbon.cpp`, `pressure_check.cpp` (without the width) |
| Largest areas, 241,000 and 11,750,000 km² | `panel.hpp` (`LIT`, `LARGEST`; the mode `limits` of `layout.cpp` calculates them), `build.py` (`MAIN`), this documentation. The page takes them from `layout.bin` |
| Solar constants, 1,361 W/m² | all model files and `simulator.src` |
| Default efficiency, 30% | `core_A.py`, `simulator.src` (`panelDefaults`, `efficiency`, the field, texts) |

The texts in the README and `docs/` quote results. After recalculating, check them too.

## Tests

```bash
npm install
npm test
```

`npm test` starts `tests/run.js`, which runs the parts in parallel and names those that fail. One part alone: `node tests/simulator.js bands`.

| File | Parts | Covers |
|---|---|---|
| `tests/simulator.js` | `core`, `pressure`, `panels`, `extremes`, `interface`, `bands`, `ribbon` | tables, geometry, power, shading, light pressure, panel heat, graphs, interface |
| `tests/language.js` | | both languages: translations and equal figures |
| `tests/magnifier.js` | `controls`, `panels`, `limits`, `bands`, `imagery`, `night`, `zoom` | magnifier, satellite imagery, scene zoom |
| `tests/motion.js` | densities in g/m², for example `300` | motion of BELT under light pressure for 1.35 years, all pairs of neighbours, whole solar disk. Compiles `pressure_check.cpp`, so it needs a C++17 compiler. It uses all processor cores for about a minute. If the orbits, the program and the compiler are the same as when the test last passed on this computer, that result counts. `npm test fresh` flies again in any case |

Most checks of `simulator.js` use the orbits without light pressure and panels that deflect nothing (`usePressure(false)`), so they compare directly with the tables. A separate block covers light pressure. It draws the planned orbits and the turned panels of all neighbours at 100 and 300 g/m². `motion.js` then flies them.

`tests/page.js` takes the script and the tables out of the built page for the other tests. `tests/frame.js` puts the scene, its overlay and the lens into one picture for the snapshots.

The tests run the built HTML in Node.js with a canvas library, so build first. Snapshots go to a temporary folder, and its path is printed at the end.

## Rules for changes

- The interface is in English and Russian. Every new text needs both, see [Languages](#languages). The documentation and the code are in English.
- The page must open with a double click and work offline.
- Do not simplify the physical model without the author's agreement.
- After any change, rebuild and run all tests.
