# The model

What the simulator calculates, how, and how far the numbers can be trusted. For the controls, see [guide.md](guide.md). For the code, see [development.md](development.md).

## Geometry

All orbits are circular and Sun-synchronous. The satellites cross the equator northwards at 18:00 local mean time (LTAN, local time of the ascending node) and southwards at 06:00, so the orbits stay close to the line between day and night.

| Quantity | Value |
|---|---|
| Earth radius (sphere) | 6,378.137 km |
| μ | 398,600.4418 km³/s² |
| J₂ | 0.00108262668 |
| Node precession Ω̇ | 2π per 365.2422 days |
| Obliquity | 23.4393° |
| Orbital eccentricity of Earth | 0.0167 |
| Mean longitude at perihelion | 282.9° |

At orbital radius a the mean motion is n = √(μ/a³), and the inclination follows from cos i = −Ω̇ / [1.5 J₂ n (R/a)²]. The inclination reaches 180° at an altitude of 5,974.36 km. No Sun-synchronous orbit exists above that.

The Sun's position uses the mean anomaly M and the first-order longitude L = M + 282.9° + 0.0334 sin M. Dates are accurate to about a day. The angular radius of the Sun is 0.26656° / (1 − 0.0167 cos M).

## Sunlight and power

Irradiance is 1,361 W/m² at the mean distance from the Sun and follows the inverse square of the distance, from Kepler's equation. It is 3.4% higher around 3 January and 3.3% lower around 4 July. The annual mean is 0.014% above 1,361 W/m².

Electric power is 30% of the light that the panels receive on the side towards the Sun by default: direct sunlight and [sunlight reflected by Earth](#sunlight-reflected-by-earth). No other losses are included. See [Panel heat](#panel-heat) for the rest of the energy.

## Bands

Bands are defined by the altitude of the panel centre.

| Band | Altitude, km | Properties |
|---|---|---|
| A, BELT | 1,442–2,430 | The panel centre sees the whole solar disk all year |
| B, Lower | 400–1,442 | Passes through Earth's shadow in part of the year |
| C, Upper | 2,430–3,272 | Centres stay sunlit, but projected orbits cross each other |
| D, Outer | 3,272–5,974.36 | Seasonal eclipses, shading of Earth and mutual shading |

BELT stands for Belt of Eternal Light, after the peaks of eternal light at the lunar poles. The name is justified for band A alone with squares up to 430 km: nothing shades them at any time of the year. Adding C or D shades it.

No panel edge in any band comes closer than 400 km to the surface. This limits the largest side to 3,875 km and leaves B empty above 566 km.

## Panels

Every panel is a flat square that faces the Sun. One edge follows the orbital tangent as seen from the Sun. All enabled bands use the same size, from 1 to 3,875 km in steps of 1 km.

### BELT, 1–141 km: several orbits

`core_A.py` packs orbits inwards from 2,429 km. It reserves room for every relative phase, the whole solar disk and all dates, plus 0.1% of the side. The method is conservative: it always gives a layout without shading, but may miss a few percent of capacity.

- The envelope for the whole year is 23.72°. A lower bound on the projected minor radius of an orbit is a·cos(i − 90° + 23.72°).
- Neighbouring orbits are separated by the projected width of the panels plus an allowance for curvature.
- Along an orbit, the smallest projected chord must clear both rotating squares.

### BELT, 142–3,875 km: one orbit

`large.cpp` finds the largest number of evenly spaced squares at 2,429 km that never shade each other. It compares the actual outlines of the squares for 360 dates and 720 orbit positions, including rays from the edge of the solar disk, with a margin of 0.1% of the side.

- Up to 430 km the whole orbit stays clear of Earth's shadow, with the same margin.
- Above that, the overlap of the squares with Earth's silhouette is integrated for 180 dates, 360 orbit positions and 32 rays across the solar disk. The result is the mean over one revolution.

### Other bands

B, C and D repeat the tightest gaps that occur in BELT: 24% of the side between neighbours on an orbit and 113% between neighbouring orbits. The altitude step is therefore √2 + 1.13 = 2.544 sides, counted from BELT even when it is switched off. Each orbit holds as many squares as the 24% gap allows.

### How the gaps are calculated

L is the side, a the orbital radius and t = π/N for N evenly spaced panels.

- **Neighbours on an orbit.** Their centres are 2a·sin t apart. One edge follows the projected tangent and the other is perpendicular to the true tangent, so the two squares together take up at most L(cos t + sin t) of this distance. The rest is the gap.
- **Other panels on the same orbit.** The gap is at least 2a·sin 2t − L√2.
- **Different orbits.** The gap is at least the altitude difference minus L√2, for any relative phase.

In BELT the gaps are at least 24% of the side along an orbit and 113% between orbits. With 1 km squares this is 241.7 m and 1.132 km, and the smallest altitude step is 2.546 km. With a single orbit, from 142 km, the gap is at least 34% of the side. The gap seen from the Sun can be much smaller.

A and B shade neither themselves nor each other. C and D cannot avoid shading.

| Band | Largest side with an orbit |
|---|---|
| C | 331 km |
| B | 566 km |
| D | 1,393 km |
| A | 3,875 km |

## Shading

Orbits at different altitudes have different periods, so relative positions keep changing. `bands.cpp` calculates the average over these positions for 45 dates, about eight days apart. Between them the shares are interpolated linearly, and the annual graph shows each of the 365 days. The program follows 24,000 rays per band from points on the panels to points on the solar disk. An orbit that crosses a ray blocks it with the probability that one of its squares is there. Where an orbit bends sharply in projection, the squares are tested one by one.

The simulator shows these quantities:

- **Panel shading** (annual graph): the share of the panels' sunlight lost to Earth's shadow and to other panels.
- **Sunlight blocked** (details of Earth's total in the influence table): the share of the sunlight heading for Earth that the belt intercepts, about 173.94 PW in total at the mean distance.
- **Mutual influence** (table): see [below](#mutual-influence).

For the Earth row, `bands.cpp` and `annual.cpp` also follow the rays that end in Earth's shadow and find how much of their light would pass the other panels. Light that another panel would block anyway is not counted as a loss to Earth.

## Sunlight reflected by Earth

Earth reflects 29% of sunlight, evenly in all directions and with the same share everywhere on its day side. Part of it reaches the side of the panels that faces the Sun and becomes electricity with the same efficiency as direct sunlight. `heat.cpp` finds this part for every size and band selection: for 32,768 points per band it sends a ray towards a random point of Earth's disk and checks that no other panel is in the way. The change over the year is stored as a mean and three harmonics.

Annual means at 1 km, in percent of the direct sunlight that the band receives:

| Bands | A | B | C | D |
|---|---|---|---|---|
| A | 0.58 | – | – | – |
| All | 0.61 | 0.78 | 0.46 | 0.23 |

For BELT at 1 km this adds 0.02 PW of electricity. Over the year the share changes between 0.72% and 0.37%.

The gain is largest around December, when the orbits lie close to the line between day and night. Around June they are tilted by up to 41° from it. Half of each orbit is then over the night side, where the working side faces dark ground, and half over the day side, where Earth is behind the panels. The back of the panels produces no electricity. Light from Earth that falls on it only becomes heat.

Clouds, ice, land and sea are not distinguished. If the reflected share grows near the line between day and night, as it does over clouds and oceans, the gain is up to a fifth higher.

## Panel heat

Four panel properties can be changed in the simulator:

| Property | Default | Meaning |
|---|---|---|
| Efficiency, η | 30% | Share of the received light that becomes electricity, at working temperature |
| Absorptance, α | 90% | Share of the sunlight that is absorbed. The rest is reflected towards the Sun |
| Emissivity, ε | 85% | Thermal radiation of both faces compared with a black surface |
| On-board use, b | 100% | Share of the electricity that turns into heat on the panels. The rest leaves without reaching Earth |

Sunlight and thermal radiation lie in different parts of the spectrum, so α and ε are independent. Efficiency does not change with temperature.

A panel that receives the solar power P must radiate P·[α − η(1 − b)], plus the radiation it absorbs from Earth and from other panels.

`heat.cpp` finds where this radiation goes. For every size and band selection it follows 65,536 rays per band from both faces, with random dates and orbital phases, until they meet Earth, a panel or space. The table holds annual mean shares. Heat that reaches other panels is radiated again, and the page solves this exchange for the active bands.

Earth reflects 29% of sunlight and radiates the remaining 71% evenly, 242 W/m² on average. The panels intercept some of both, on both sides, and return part to Earth. This is included.

Two results follow from the balance:

- Emissivity sets the panel temperature but not the heat that reaches Earth. All the heat has to leave in any case.
- The panels are nearly edge-on to Earth. In BELT 11–13% of the radiation reaches it directly.

The simulator shows the **temperature in sunlight**: a panel in full sunlight, averaged over the band, for the sunlight of the selected date. The table below gives annual means. Radiation from Earth and other panels enters as its annual mean. Both faces have the same temperature. The effect on Earth is in the Earth column of the [influence table](#mutual-influence):

- **Heating**: the thermal radiation of the panels that reaches Earth.
- **Shading**: the blocked sunlight. Earth would have absorbed 71% of it.
- **Net**: heating minus these 71%. W/m² refers to the whole surface of Earth.

Annual means with the default properties:

| Side, km | Bands | Temperature in sunlight, °C | Heat from panels, W/m² | Shading of Earth, W/m² | Net effect, W/m² |
|---|---|---|---|---|---|
| 1 | A | 72 | +2.92 | 0.00 | +2.92 |
| 1 | A+B+C | 74–75 | +14.05 | −0.65 | +13.40 |
| 1 | All | 76–78 | +23.10 | −5.66 | +17.43 |
| 331 | A+B+C | 71–72 | +12.82 | −0.19 | +12.63 |
| 430 | A | 68 | +4.92 | 0.00 | +4.92 |
| 3,709 | A | 68 | +33.99 | −3.90 | +30.09 |

For A at 1 km, sending all electricity away from Earth lowers the temperature to 41 °C and the net effect to +2.00 W/m². An absorptance of 75% with on-board use gives 57 °C and +2.45 W/m².

For comparison, the total human influence on climate from 1750 to 2019 is 2.72 W/m² ([IPCC AR6, chapter 7](https://www.ipcc.ch/report/ar6/wg1/chapter/chapter-7/)). The table is for Satellites. For Surface see [Surface mode](#surface-mode).

### Change of Earth's temperature

The simulator converts the net effect ΔF into degrees with the simplest climate model, in which warming is proportional to the change in the energy balance:

ΔT = S · ΔF / 3.93 W/m²

S is the equilibrium climate sensitivity, the final warming from doubled CO₂: 3 °C, likely range 2.5–4 °C. 3.93 W/m² is the change caused by doubled CO₂. Both come from [IPCC AR6, chapter 7](https://www.ipcc.ch/report/ar6/wg1/chapter/chapter-7/). This gives about 0.76 °C per W/m².

| Side, km | Bands | Net effect, W/m² | Temperature change, °C | Range, °C |
|---|---|---|---|---|
| 1 | A | +2.92 | +2.2 | 1.9–3.0 |
| 1 | A+B+C | +13.40 | +10.2 | 8.5–13.6 |
| 331 | A+B+C | +12.63 | +9.6 | 8.0–12.9 |
| 3,709 | A | +30.09 | +23 | 19–31 |

Limits of this estimate:

- It applies after the climate has fully adjusted to a constant load, which takes centuries.
- It works best for a few W/m². In 13 of 14 climate models each further doubling of CO₂ warms more than the previous one ([Bloch-Johnson et al., 2021](https://centaur.reading.ac.uk/97773/)). Above about 8 W/m², the value for two doublings, the result is rough and probably too low. The simulator says so.
- Heat from the panels is assumed to warm the surface as much as the same change caused by CO₂. The upper atmosphere absorbs part of it, so the true effect may differ.

## Mutual influence

A table of A, B, C, D and Earth shows how each row acts on each column. All values are annual means. The diagonal is the effect of a band on itself.

| View | PW | °C |
|---|---|---|
| Shading | Sunlight that the column would regain if the row cast no shadow and everything else stayed in place | Cooling from this loss |
| Heating | Radiation of the row that the column absorbs, including heat passed on from others. Earth's row is thermal radiation and reflected sunlight | Warming from this heat |
| Net | Heating minus the part of the blocked sunlight that would have become heat: α − η(1 − b) in panels, 71% on Earth | Both together |

- **Total** is the effect of all rows together. For panels, its shading is the difference between full sunlight and the light received. Light blocked by two rows at once would not return if only one of them were removed, so it is in no single cell and the total can exceed their sum. With A+B+C at 331 km the difference is 0.01 PW for C, with all bands at 100 km up to 0.45 PW. Heating cells add up exactly.
- Total °C for panels compares them with a lone panel in constant full sunlight that receives nothing from Earth.
- For panels, °C is the change in the temperature that matches the average heat load over sunlight and shade. It is lower than the temperature in sunlight.
- For Earth, °C uses the climate estimate above, with the same limits.
- Values below 0.001 PW in the Earth column are treated as zero, because the table is rounded.
- Surface mode has the same table for the continuous surfaces.

## Dark side of the panels in the scene

The side away from the Sun is coloured by its temperature, from dark red to amber. The scale is steepest from 64 to 81 °C: with the default properties the temperature in sunlight is 67–78 °C as an annual mean and 65–80 °C over the seasons, depending on side, bands and date. This is false colour: thermal radiation at these temperatures is invisible. The temperature follows from the sunlight of the date at each point and the annual mean radiation from Earth and other panels.

## Surface mode

Bands become continuous opaque surfaces that join neighbouring orbits. `annual.cpp` integrates the first surface met by each solar ray for 180 dates, 360 azimuths and 12 points on a ring within the solar disk. This mode shows the geometric limit of a band, not a buildable design.

`surface_heat.cpp` calculates the heat and the light reflected by Earth. From a million points per band it follows rays from both sides of the sheet to the first surface, Earth or space. Every point receives sunlight on the side turned to the Sun, whichever it is, and radiates equally from both sides, in proportion to the sunlight that it gets over the year. The panel properties are the same as for Satellites. The angle to the Sun changes along the surface, so no single temperature is given.

| Bands | Heat from panels, W/m² | Shading of Earth, W/m² | Net effect, W/m² |
|---|---|---|---|
| A | +18.56 | 0.00 | +18.56 |
| A+B | +44.28 | −1.32 | +42.96 |
| A+B+C | +57.44 | −1.32 | +56.12 |
| All | +132.97 | −120.81 | +12.16 |

A never comes between the Sun and Earth, so it only warms Earth. The full surface blocks half of Earth's sunlight, and most of the two effects cancels. Changes this large are far outside the range of the climate estimate.

Light from Earth adds 2.1% to the direct sunlight of A alone, 0.36 PW of electricity. Unlike the panels, the surface does not face the Sun squarely and sees more of Earth.

## Main results

Annual mean electric power in PW, Satellites mode, with the light reflected by Earth:

| Side, km | Panels in BELT | A | A+B | A+B+C | All bands |
|---|---|---|---|---|---|
| 1 | 8,534,830 | 3.51 | 9.60 | 15.15 | 29.74 |
| 10 | 84,528 | 3.47 | 9.58 | 15.12 | 29.77 |
| 100 | 803 | 3.30 | 9.35 | 14.50 | 29.16 |
| 331 | 120 | 5.40 | 10.40 | 16.28 | 31.60 |
| 430 | 92 | 6.98 | 13.18 | 13.18 | 34.11 |
| 1,000 | 37 | 15.16 | 15.16 | 15.16 | 33.21 |
| 3,709 | 8 | 44.33 | 44.33 | 44.33 | 44.33 |
| 3,875 | 7 | 42.27 | 42.27 | 42.27 | 42.27 |

Equal values in a row mean that the added band is empty at that size. At 1 km all bands hold 98,376,421 panels on 2,015 orbits.

Surface mode gives 17.53 PW for A, 35.11 for A+B, 48.73 for A+B+C and 98.58 for all bands.

`core_A.py` also compares panel shapes of equal area in band A. Squares give more power than circles, hexagons or triangles at every size from 1 to 424 km. This is why the model uses squares. The comparison uses the conservative packing at all sizes.

![Electric power of BELT for four panel shapes of equal area](panel_shapes.svg)

## Accuracy

| Check | Result |
|---|---|
| Satellite shading against individual squares at random positions | within about 0.4 percentage points of received light |
| Surface table against separate ray tracing | within 0.4 PW of intercepted sunlight per band |
| Sunlight in `surface_heat.cpp` against the Surface table | within 0.07 PW of 244 for D, 0.002 PW for the other bands |
| Surface heat that reaches Earth against rays followed through every reflection and re-emission | within 1% for A, A+B and A+B+C, up to 6% low with D |
| Surface table of A alone against its projected area | within 0.001% |
| Earth row and diagonal of the shading table against individual squares, 100 and 331 km, three dates | within about 0.4 percentage points of received light |
| Mutual shading of A and B, individual squares, 21 sizes from 30 to 566 km | none found |
| Heat shares against rays through every single square, 30 to 3,709 km | within about 0.2 percentage points |
| Light reflected by Earth onto BELT at 331 km against rays through every single square, 12 parts of the year | within 0.012% of direct sunlight |
| Earth shadow of the single orbit, finer sampling | within 0.00005 of the panel area |

The first check is built into `bands.cpp` (`check`). The tests repeat the heat check at 331 km. The projected-area and single-orbit geometry are also covered by the tests. The other checks were one-off programs run on 22 and 23 December 2026 and are not kept in the project.

## Simplifications

- Satellites move at constant speed on their orbits. The orbits start 137.508° apart in phase.
- Earth is an opaque sphere without an atmosphere. Atmospheric refraction, absorption and drag are ignored. The light that BELT loses at 1 km because its rays pass through the air near Earth's edge is about 0.002% over the year, for B it is 0.2%.
- Orbits are ideal: J₂ sets the precession, and other perturbations, sunlight pressure and orbital errors are ignored.
- Panels are flat and rigid, and point at the Sun perfectly. Forces on such large bodies are ignored.
- The solar disk is uniformly bright.
- Efficiency does not depend on temperature. Degradation and power transmission are ignored.
- Panels radiate evenly in all directions, and sunlight reflected by them never reaches Earth.
- Earth reflects 29% of sunlight everywhere, evenly in all directions. Shade of the panels on Earth does not reduce it.
- Panel heat uses annual mean shares and powers. Combining them date by date would lower the heat that reaches Earth by less than 1%.
- The gaps are geometric. Navigation errors and collision avoidance need a separate study.
- The 24% and 113% gaps in B, C and D are a design choice, not a physical limit.
