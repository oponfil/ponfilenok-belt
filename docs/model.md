# The model

What the simulator calculates, how, and how far the numbers can be trusted. For the controls, see [guide.md](guide.md). For the code, see [development.md](development.md).

## Geometry

All orbits are Sun-synchronous. They are circular, except that light pressure shifts the orbits [slightly](#light-pressure-and-deflected-light). The satellites cross the equator northwards at 18:00 local mean time (LTAN, local time of the ascending node) and southwards at 06:00, so the orbits stay close to the line between day and night.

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

Bands are the belts of the simulator. Bands are defined by the altitude of the panel centre.

| Band | Altitude, km | Properties |
|---|---|---|
| A, Lower | 800–1,442 | Passes through Earth's shadow in part of the year |
| B, BELT | 1,442–2,434 | The panel centre sees the whole solar disk all year |
| C, Upper | 2,434–3,272 | Centres stay sunlit, but projected orbits cross each other |
| D, Outer | 3,272–5,974.36 | Seasonal eclipses, shading of Earth and mutual shading |

BELT stands for Belt of Eternal Light, after the peaks of eternal light at the lunar poles. The name is justified for band B alone with squares up to 430 km: nothing shades them at any time of the year. Adding C or D shades it.

BELT ends at 2,434 km. Up to there the orbits, as seen from the edge of the solar disk, get wider with altitude, so they stay nested. Higher up they get narrower and cross each other.

**The lower limit, 800 km.** The panels carry no fuel. Only the light that they [deflect](#light-pressure-and-deflected-light), 30% of sunlight, holds them against the drag of the air. The paper compares the two forces. In years of high solar activity they are equal at about 800 km, and lower down the light is not enough. Both forces grow with the area, so the limit depends neither on the size nor on the mass of the panels. If the density of the air is wrong by a factor of 1.5, it moves by about 40 km.

The same limit holds for the edges, because the air acts on every part of a panel: no panel edge in any band comes closer than 800 km to the surface. This limits the largest side to 3,035 km and leaves A empty above 401 km without light pressure.

## Panels

Every panel is a flat square that faces the Sun. One edge follows the orbital tangent as seen from the Sun. All enabled bands use the same size, from 1 to 3,035 km in steps of 1 km.

This section describes the layouts without light pressure, which the tables use. [Light pressure](#light-pressure-and-deflected-light) leaves room for fewer orbits.

### BELT, 1–141 km: several orbits

`core_A.py` packs orbits inwards from 2,429 km. No further orbit fits between it and the end of BELT at 2,434 km. It reserves room for every relative phase, the whole solar disk and all dates, plus 0.1% of the side. The method is conservative: it always gives a layout without shading, but may miss a few percent of capacity.

- The envelope for the whole year is 23.72°. A lower bound on the projected minor radius of an orbit is a·cos(i − 90° + 23.72°).
- Neighbouring orbits are separated by the projected width of the panels plus an allowance for curvature.
- Along an orbit, the smallest projected chord must clear both rotating squares.

### BELT, 142–3,035 km: one orbit

`large.cpp` finds the largest number of evenly spaced squares at 2,429 km that never shade each other. It compares the actual outlines of the squares for 360 dates and 720 orbit positions, including rays from the edge of the solar disk, with a margin of 0.1% of the side.

- Up to 430 km the whole orbit stays clear of Earth's shadow, with the same margin.
- Above that, the overlap of the squares with Earth's silhouette is integrated for 180 dates, 360 orbit positions and 32 rays across the solar disk. The result is the mean over one revolution.

### Other bands

A, C and D repeat the tightest gaps that occur in BELT: 24% of the side between neighbours on an orbit and 113% between neighbouring orbits. The altitude step is therefore √2 + 1.13 = 2.544 sides, counted from BELT even when it is switched off. C starts at 2,434 km or higher. Each orbit holds as many squares as the 24% gap allows.

### How the gaps are calculated

L is the side, a the orbital radius and t = π/N for N evenly spaced panels.

- **Neighbours on an orbit.** Their centres are 2a·sin t apart. One edge follows the projected tangent and the other is perpendicular to the true tangent, so the two squares together take up at most L(cos t + sin t) of this distance. The rest is the gap.
- **Other panels on the same orbit.** The gap is at least 2a·sin 2t − L√2.
- **Different orbits.** The gap is at least the altitude difference minus L√2, for any relative phase.

In BELT the gaps are at least 24% of the side along an orbit and 113% between orbits. With 1 km squares this is 241.7 m and 1.132 km, and the smallest altitude step is 2.546 km. With a single orbit, from 142 km, the gap is at least 34% of the side. The gap seen from the Sun can be much smaller.

A and B shade neither themselves nor each other. C and D cannot avoid shading.

| Band | Largest side with an orbit | With light pressure and the default panels |
|---|---|---|
| A | 401 km | 378 km |
| B | 3,035 km | 3,035 km |
| C | 331 km | 228 km |
| D | 1,393 km | 1,323 km |

## Light pressure and deflected light

Three panel properties decide how many orbits fit into the bands:

| Property | Default | Meaning |
|---|---|---|
| Density | 300 g/m² | Mass of the panel per square metre |
| Deflected light, d | 30% | Share of the sunlight that the cells cannot use and that is sent sideways |
| Absorptance, α | 90% | Share of the remaining light that is absorbed. The rest is reflected towards the Sun and doubles its push |

The component of light pressure that lies in the orbital plane shifts an orbit sideways and makes it slightly eccentric. The shift does not depend on the panel size and is inversely proportional to the density. Its direction turns with the season. At some altitudes the orbit turns in step with a part of this yearly change, and the shift grows: near 800, 1,400, 2,300 and 4,770 km, and at the very top. Near 3,437 km the orbit does not turn at all, and even a constant force adds up.

**The beam.** The deflected light leaves sideways as a narrow fan, at 90° to 97° to the original direction. Exactly 90° is impossible: a flat panel cannot shine along itself, and no beam can be brighter than its source. The disk of the Sun has the angular radius ρ = 0.267°, so the integral of the cosine to the panel normal over the directions of the beam is at least π sin²ρ. If the beam is no wider sideways than the Sun, 2ρ, it takes the angles g from 0 to 6.94° above the panel, towards the Sun, with sin²g = π sin²ρ / ρ at the edge. The light at the angle g is proportional to sin g, and the mean angle is 4.6°. A beam that also spreads sideways could stay closer to the panel. A simple grating with one period would give 0–7.8°.

Around the direction of the Sun the fan can point anywhere. Its recoil pushes the panel sideways, so it can balance the light pressure. The part that is not needed for this leaves in two equal beams in opposite directions and gives no sideways force. The deflected share is therefore the same all year. Where Earth is in the way, the fan turns until all of it passes 100 km above the surface, so no deflected light reaches Earth.

**Light that meets other panels.** All panels face the Sun, so they are almost edge-on to the fan, and most of it passes between them. `pressure_check.cpp` follows it through the real orbits. With the default properties and all bands on, 9.4% of the deflected light of A meets a panel, 9.0% for B, 5.5% for C and 2.7% for D, most of it in the same band. For BELT alone it is 7.7% at 1 km, 7.3% at 10 km and 5.2% at 100 km. This light falls on the backs of the panels. They absorb the share α of it as heat. It also pushes them against their own steering, so this part of the recoil is not counted as useful.

**The orbits.** With P the pressure of absorbed sunlight, the push away from the Sun is P·[(1 − d)(2 − α) + 1.081 d], because the fan leaves slightly towards the Sun. Sideways a full beam gives 0.996 P·d, less the part that meets panels. The share for all bands at 1 km, to within 0.4 percentage points, is used for every size and selection of bands. BELT alone loses less, so for it this is on the safe side.

The same beam has three jobs: it holds the shift, and it keeps the altitude and the plane of the orbit. The plan of the shift uses 80% of the beam and leaves 20% for the rest. For each altitude the page finds the yearly path of the orbit, with J₂, the seasons and Earth's shadow, whose shift has the smallest mean square with this light. It then places the orbits:

- **A and B** from the top down. The gap between neighbours on every date, as seen from the middle and from both edges of the solar disk, is the one that `core_A.py` requires, plus the reserve below. The orbits are exact ellipses with Earth in the focus. No orbit of B enters Earth's shadow. A also keeps the altitude step of 2.544 sides and its edges at least 800 km above the surface.
- **C and D** with a step of 2.544 sides along the radius, on every date and at every point of the orbit.
- Altitudes whose orbits would cross others stay empty.
- **The reserve.** Light pushes the far half of an eccentric orbit longer than the near half, which slowly turns the plane of the orbit. When the Sun is almost perpendicular to the plane, the beam lies in the plane and cannot prevent this. So the planes sway over the year, by about 1 km at 300 g/m² and 27 km at 100 g/m². Neighbours sway almost equally. The gap is larger by 1.5 times the difference between them, estimated from the difference of their shifts, and by 0.015% of the shift for errors of the control. At 300 g/m² this is a few metres for most pairs.
- **B from 142 km** has one orbit, and its number of panels is the same as without light pressure.

All bands with 1 km squares and 30% of the light deflected:

| Density, g/m² | Orbits A / B / C / D | Panels, share of the layout without light pressure, A / B / C / D | Largest shift, km, A / B / C / D | Electricity of all bands, PW |
|---|---|---|---|---|
| 100 | 197 / 159 / 85 / 452 | 77 / 74 / 25 / 43% | 86 / 191 / 358 / 653 | 14.50 |
| 200 | 218 / 187 / 165 / 646 | 86 / 88 / 49 / 61% | 47 / 95 / 237 / 424 | 19.32 |
| 300 | 223 / 196 / 205 / 726 | 88 / 92 / 61 / 69% | 35 / 64 / 196 / 329 | 21.23 |
| 500 | 231 / 203 / 246 / 800 | 91 / 95 / 74 / 76% | 23 / 39 / 154 / 244 | 23.03 |
| 1,000 | 240 / 208 / 287 / 870 | 95 / 98 / 86 / 83% | 12 / 20 / 97 / 164 | 24.70 |

BELT alone with 1 km squares:

| Density, g/m² | Deflected light | Orbits | Panels | Share of the layout without light pressure | Mass, billion t | Direct sunlight, PW | Electricity, PW |
|---|---|---|---|---|---|---|---|
| 100 | 30% | 159 | 6,311,763 | 74.0% | 0.63 | 8.59 | 2.59 |
| 200 | 30% | 187 | 7,474,778 | 87.6% | 1.49 | 10.17 | 3.07 |
| 300 | 30% | 196 | 7,851,909 | 92.0% | 2.36 | 10.69 | 3.22 |
| 500 | 30% | 203 | 8,147,940 | 95.5% | 4.07 | 11.09 | 3.35 |
| 1,000 | 30% | 208 | 8,359,754 | 98.0% | 8.36 | 11.38 | 3.43 |
| 300 | 10% | 125 | 4,973,440 | 58.3% | 1.49 | 6.77 | 2.04 |
| 300 | 0 | 82 | 3,261,664 | 38.2% | 0.98 | 4.44 | 1.34 |

With the default properties B ends at 2,402 km with wide steps above 2,280 km, and the range between C and D, 3,165–3,676 km, is empty.

**Fewer panels.** The tables of light and heat are for the layouts without light pressure. When bands hold fewer panels, they shade and heat each other less. The page interpolates between the tables with and without each band. For the light that C and D lose to their own panels, and that D takes from Earth, it uses powers of the share of panels, fitted to `bands.cpp` with the real orbits. For heat it uses `sparse.cpp`, which follows heat rays with none, half and all of the orbits of a band.

What is not included:

- **The shift in the picture and in the shading.** The scene and the magnifier draw the orbits as circles at the calculated altitudes. The light and heat tables also use circles.
- **Details of the deflected light that meets panels.** Its share is calculated for the default panels and scaled with the area of the panels that it meets. The orbits always use the share for all bands and 1 km squares. The 10% that the backs do not absorb is assumed to leave to space.
- **Smaller forces**: pressure of the light and heat from Earth, gravity of the Moon and the Sun, and smaller terms of Earth's gravity. They act on neighbouring orbits almost equally.
- The steering rule is workable but not proven to be the best. Orbits that all shift together could leave more room.
- **Panels lighter than 100 g/m².** The simulator accepts them, but `pressure_check.cpp` finds five pairs of neighbours of B that shade each other at 50 g/m²: the beam cannot hold the planes well enough.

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
| B | – | 0.58 | – | – |
| All | 0.73 | 0.60 | 0.44 | 0.22 |

For BELT at 1 km this adds 0.02 PW of electricity. Over the year the share changes between 0.73% and 0.36%.

The gain is largest around December, when the orbits lie close to the line between day and night. Around June they are tilted by up to 41° from it. Half of each orbit is then over the night side, where the working side faces dark ground, and half over the day side, where Earth is behind the panels. The back of the panels produces no electricity. Light from Earth that falls on it only becomes heat.

Clouds, ice, land and sea are not distinguished. If the reflected share grows near the line between day and night, as it does over clouds and oceans, the gain is up to a fifth higher.

## Panel heat

Six panel properties can be changed in the simulator. Density affects only the orbits, absorptance and deflected light both the orbits and the heat:

| Property | Default | Meaning |
|---|---|---|
| Efficiency, η | 30% | Share of the received light that becomes electricity, at working temperature |
| Absorptance, α | 90% | Share of the light that is not deflected and that the panel absorbs. The rest is reflected towards the Sun |
| Deflected light, d | 30% | Share of the sunlight that is sent sideways and does not heat the panel |
| Emissivity, ε | 85% | Thermal radiation of both faces compared with a black surface |
| On-board use, b | 100% | Share of the electricity that turns into heat on the panels. The rest leaves without reaching Earth |

Sunlight and thermal radiation lie in different parts of the spectrum, so α and ε are independent. Efficiency does not change with temperature.

A panel that receives the solar power P must radiate P·[α(1 − d) − η(1 − b)], plus the radiation it absorbs from Earth and from other panels and the deflected light that meets it. With the default properties a panel absorbs 63% of the light. Electricity comes from absorbed light, so η cannot exceed α(1 − d). The simulator limits the fields accordingly.

The side towards the Sun also deflects the share d of the light that Earth reflects onto it. The back absorbs such light with α.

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
| 1 | B | 46 | +1.98 | 0.00 | +1.98 |
| 1 | A+B+C | 47–49 | +6.39 | −0.16 | +6.22 |
| 1 | All | 48–51 | +11.16 | −4.42 | +6.74 |
| 228 | A+B+C | 43–46 | +6.33 | −0.03 | +6.30 |
| 430 | B | 41 | +3.57 | 0.00 | +3.57 |
| 3,035 | B | 41 | +19.97 | −2.36 | +17.61 |

For B at 1 km, sending all electricity away from Earth lowers the temperature to 4 °C and the net effect to +1.13 W/m². An absorptance of 75% with on-board use gives 33 °C and +1.51 W/m².

For comparison, the total human influence on climate from 1750 to 2019 is 2.72 W/m² ([IPCC AR6, chapter 7](https://www.ipcc.ch/report/ar6/wg1/chapter/chapter-7/)). The table is for Satellites. For Surface see [Surface mode](#surface-mode).

### Change of Earth's temperature

The simulator converts the net effect ΔF into degrees with the simplest climate model, in which warming is proportional to the change in the energy balance:

ΔT = κ · ΔF, with κ = 0.8 °C per W/m², likely range 0.6–1.0

ΔT is the final warming, after the climate has adjusted. The paper uses the same value. It is the rounded middle of two estimates:

- **Carbon dioxide.** Doubled CO₂ changes the energy balance by 3.93 W/m² and finally warms Earth by 3 °C, likely range 2.5–4 °C ([IPCC AR6, chapter 7](https://www.ipcc.ch/report/ar6/wg1/chapter/chapter-7/)). This gives 0.6–1.0 °C per W/m².
- **A brighter Sun.** In two climate models of Wolf and Toon ([2014](https://doi.org/10.1002/2013GL058376), [2015](https://doi.org/10.1002/2015JD023302)) an addition of 27–34 W/m² gives 0.7–0.9 °C per W/m².

The likely range is the wider one, from CO₂.

| Side, km | Bands | Net effect, W/m² | Temperature change, °C | Range, °C |
|---|---|---|---|---|
| 1 | B | +1.98 | +1.6 | 1.2–2.0 |
| 1 | A+B+C | +6.22 | +5.0 | 3.7–6.2 |
| 228 | A+B+C | +6.30 | +5.0 | 3.8–6.3 |
| 3,035 | B | +17.61 | +14 | 11–18 |

Limits of this estimate:

- It applies after the climate has fully adjusted to a constant load, which takes centuries.
- It is most reliable for a few W/m². Climate models disagree about larger additions. Those of Wolf and Toon still give 0.7–0.9 °C per W/m² at 27–34 W/m². In the model of [Leconte et al., 2013](https://doi.org/10.1038/nature12827) the warming is much stronger, about 2 °C per W/m² at an addition of the order of 20 W/m². For CO₂, each further doubling warms more than the previous one in 13 of 14 climate models ([Bloch-Johnson et al., 2021](https://centaur.reading.ac.uk/97773/)). From 8 W/m² the simulator therefore calls the result a rough estimate.
- Heat from the panels is assumed to warm the surface as much as the same change caused by CO₂ or by a brighter Sun. The upper atmosphere absorbs part of it, so the true effect may differ.

## Mutual influence

A table of A, B, C, D and Earth shows how each row acts on each column. All values are annual means. The diagonal is the effect of a band on itself.

| View | PW | °C |
|---|---|---|
| Shading | Sunlight that the column would regain if the row cast no shadow and everything else stayed in place | Cooling from this loss |
| Heating | Radiation of the row that the column absorbs, including heat passed on from others, and the deflected sunlight of the row that meets the column. Earth's row is thermal radiation and reflected sunlight. | Warming from this heat |
| Net | Heating minus the part of the blocked sunlight that would have become heat: α(1 − d) − η(1 − b) in panels, 71% on Earth | Both together |

- **Total** is the effect of all rows together. For panels, its shading is the difference between full sunlight and the light received. Light blocked by two rows at once would not return if only one of them were removed, so it is in no single cell and the total can exceed their sum. With A+B+C at 100 km the difference is 0.09 PW for C, with all bands at 228 km up to 0.30 PW. Heating cells add up exactly.
- Total °C for panels compares them with a lone panel in constant full sunlight that receives nothing from Earth.
- For panels, °C is the change in the temperature that matches the average heat load over sunlight and shade. It is lower than the temperature in sunlight.
- For Earth, °C uses the climate estimate above, with the same limits.
- Values below 0.001 PW in the Earth column are treated as zero, because the table is rounded.
- Surface mode has the same table for the continuous surfaces.

## Sunlit side and deflected light in the scene

**Sunlit side.** The panels look dark and glossy, like glass over solar cells. The panels deflect only light that their cells cannot use, which is infrared. So of visible light they reflect the whole share 1 − α, 10% by default, or 7% of all sunlight. The model takes this reflection as that of a mirror, in the light pressure and in the heat too. Real panels come close to it: for the solar cells of the Galileo satellites the [published coefficients](https://www.gsc-europa.eu/support-to-developers/galileo-satellite-metadata) are 92% absorbed, 8% reflected as by a mirror and 0% scattered.

- **From most directions** a mirror that faces the Sun shows only the black sky. The scene gives BELT a dark blue and the other bands dark shades of their marking colours, all equally bright for the eye. This is brighter than in reality, otherwise the bands would be lost against the sky. So the brightness of the bands cannot be compared with that of the ground, and it does not depend on α.
- **The Sun is reflected in the panels.** All of them face the Sun, so together they are one large flat mirror made of pieces, and the image of the Sun is exactly opposite to the Sun in the sky. It is as large as the Sun itself, 0.53°. The scene draws it for the same camera as the Sun in the background. At 1× zoom with BELT alone this camera is 22,600 km from the middle of Earth, so the image covers about 210 km of the belt. In **Sun view** it falls on Earth, where BELT has no panels. When the camera turns about 19° away from the Sun towards an end of the belt, the image lies on BELT and slides along it. The magnifier shows the disk made of single panels.
- **Around the image** there is a weak sheen in the colour of the band, about 9° wide, because real panels are not perfectly flat and parallel. Its width and strength are chosen for the picture, not calculated.
- **Brightness.** The image is as bright as the share 1 − α of the disk of the Sun. A screen cannot show this, so its strength grows with the square root of 1 − α and is full from 10%. With α = 100% there is no image.
- **From far away**, beyond about 2 million km, the image is larger than the belt, and the whole belt flashes at once. BELT with the default panels would then be about 700 times as bright as the fully lit Earth, for a geometric albedo of 0.4. The scene does not show this.
- **In Surface mode** the sheet is curved and works like a mirror ball. The image of the Sun is smaller than a pixel, so it is drawn about 7 pixels wide. It appears where the sheet is square to the middle between the Sun and the camera. BELT alone is a narrow strip with few such places, so in June the image is seen from only about 10% of all directions, with all bands from about 70%.

The reflected light of BELT alone meets no other panel up to 430 km, because nothing stands between its panels and the Sun. If the panels scattered this light evenly instead, BELT at 1 km would be 0.5 °C warmer and its net effect on Earth would be +2.12 instead of +1.98 W/m². Where panels shade each other, a part of the reflected light meets the backs of other panels. This is not counted. Not shown are the reflections of Earth and of other panels, and the dust and wiring that scatter a little light.

**Deflected light.** It is visible only from inside the [fan](#light-pressure-and-deflected-light), so the camera has to be 0° to 6.94° above the panels, towards the Sun. The directions of the beams around the Sun are those of the calculation of the orbits, for each altitude and date:

- One beam steers. It has nearly the same direction in neighbouring orbits, except where it has to turn away from Earth. From there the whole belt flashes.
- The rest of the light leaves in two opposite beams along the edge of Earth. From any other direction only the two ends of the belt flash.

So each panel sends at most three narrow beams, but all panels together shine in every direction around the Sun. For BELT with the default panels 69–80% of the light steers on the dates checked. **Panel view** shows the shares of the directions for all panels of the selected belts. Its rays follow the share to the power of 0.4, otherwise the weak directions would be invisible.

No beam is brighter than its source. With 30% of the light deflected, a panel inside a beam is up to 0.3 times as bright as the disk of the Sun. The scene cannot show this, so a panel in a beam has one full brightness, and the glare around it grows with the square root of the total brightness. A beam is 0.53° wide around the Sun and is drawn 5° wide with soft edges.

The line at the top of the scene compares the light of all panels with Earth lit by half, both in the infrared that the panels deflect, for a geometric albedo of 0.25. The beams are spread over the width in which they are drawn. For distant observers the mean over a flash is:

| Direction of the observer | Brightness, × Earth | Flashes, days |
|---|---|---|
| in the plane of Earth's orbit | 1.4 | 7, twice a year |
| 30° from it | 1.8 | 8, twice a year |
| 60° from it | 4.3 | 14, twice a year |

A few directions lie in the main beams, and there the flash can be over 100 times as bright as Earth. **Side view** looks from such a direction. The colour is false.

**Surface mode.** The surface deflects the same share of light, which keeps it cooler. It needs no steering, so the direction around the Sun is a choice. Here each part sends its light along the edge of Earth, to the side where the surface itself is not in the way. The angle to the sunlight is the same as for the panels. From most directions on one side of the surface its two ends flash, and from the other side nothing is seen. The brightness leaves out light that Earth or another part of the surface blocks.

## Dark side of the panels in the scene

The side away from the Sun is coloured by its temperature, from dark red to amber. The scale is steepest from 36 to 53 °C: with the default properties the temperature in sunlight is 41–51 °C as an annual mean and 38–53 °C over the seasons, depending on side, bands and date. This is false colour: thermal radiation at these temperatures is invisible. The temperature follows from the sunlight of the date at each point and the annual mean radiation from Earth and other panels.

## Surface mode

Bands become continuous opaque surfaces that join neighbouring orbits. `annual.cpp` integrates the first surface met by each solar ray for 180 dates, 360 azimuths and 12 points on a ring within the solar disk. This mode shows the geometric limit of a band, not a buildable design.

`surface_heat.cpp` calculates the heat and the light reflected by Earth. From a million points per band it follows rays from both sides of the sheet to the first surface, Earth or space. Every point receives sunlight on the side turned to the Sun, whichever it is, and radiates equally from both sides, in proportion to the sunlight that it gets over the year. The panel properties are the same as for Satellites. The angle to the Sun changes along the surface, so no single temperature is given. The scene shows it as the colour of the side away from the Sun, on the same scale as for the panels. The temperature follows from the sunlight of the date at each point, with its angle, and the mean radiation from Earth and other surfaces over the band and the year.

| Bands | Heat from panels, W/m² | Shading of Earth, W/m² | Net effect, W/m² |
|---|---|---|---|
| B | +13.53 | 0.00 | +13.53 |
| A+B | +24.19 | −0.33 | +23.86 |
| A+B+C | +33.84 | −0.33 | +33.52 |
| All | +97.09 | −120.81 | −23.72 |

B never comes between the Sun and Earth, so it only warms Earth. The full surface blocks half of Earth's sunlight, and with the default properties this outweighs its heat. Light pressure is not calculated for a surface, so density has no effect here. The deflected share lowers its heat, and this light is assumed to leave to space. With the beams shown in the scene, about 10% of it for B and 30% for all bands would meet the surface again. This heat is not counted. Changes this large are far outside the range of the climate estimate.

Light from Earth adds 2.1% to the direct sunlight of B alone, 0.37 PW of electricity. Unlike the panels, the surface does not face the Sun squarely and sees more of Earth.

## Main results

Annual mean electric power in PW, Satellites mode, with the light reflected by Earth and the default panel properties. Light pressure is included:

| Side, km | Panels in BELT | B | A+B | A+B+C | All bands |
|---|---|---|---|---|---|
| 1 | 7,851,909 | 3.22 | 6.66 | 10.15 | 21.23 |
| 10 | 80,088 | 3.29 | 6.83 | 10.41 | 21.68 |
| 100 | 798 | 3.28 | 7.91 | 11.34 | 23.76 |
| 228 | 177 | 3.78 | 7.36 | 11.36 | 22.31 |
| 430 | 92 | 6.98 | 6.98 | 6.98 | 21.19 |
| 1,000 | 37 | 15.16 | 15.16 | 15.16 | 33.21 |
| 3,035 | 10 | 37.30 | 37.30 | 37.30 | 37.30 |

Equal values in a row mean that the added band is empty at that size. At 1 km all bands hold 66,591,747 panels on 1,350 orbits. The panels of A at 1 km lose 1.0% of their sunlight to the shadow of Earth, and lose none to other panels unless D is on.

Surface mode gives 17.60 PW for B, 28.72 for A+B, 42.27 for A+B+C and 97.54 for all bands.

`core_A.py` also compares panel shapes of equal area in band B. Squares give more power than circles, hexagons or triangles at every size from 1 to 424 km. This is why the model uses squares. The comparison uses the conservative packing at all sizes and leaves out light pressure.

![Electric power of BELT for four panel shapes of equal area](panel_shapes.svg)

## Accuracy

| Check | Result |
|---|---|
| Satellite shading against individual squares at random positions | within about 0.4 percentage points of received light |
| Surface table against separate ray tracing | within 0.4 PW of intercepted sunlight per band |
| Sunlight in `surface_heat.cpp` against the Surface table | within 0.07 PW of 244 for D, 0.002 PW for the other bands |
| Surface heat that reaches Earth against rays followed through every reflection and re-emission | within 1% for B, A+B and A+B+C, up to 6% low with D |
| Surface table of B alone against its projected area | within 0.001% |
| Earth row and diagonal of the shading table against individual squares, 100 and 331 km, three dates | within about 0.4 percentage points of received light |
| Mutual shading of A and B, individual squares, sizes from 30 to 566 km, with a lower limit of 400 km | none found |
| Heat shares against rays through every single square, 30 to 3,709 km, with a lower limit of 400 km | within about 0.2 percentage points |
| Light reflected by Earth onto BELT at 331 km against rays through every single square, 12 parts of the year | within 0.012% of direct sunlight |
| Earth shadow of the single orbit, finer sampling | within 0.00005 of the panel area |
| Layout with negligible light pressure against `bands.bin`, all sizes and bands | same orbits, altitudes within 0.01 km, number of panels within 1 |
| Motion of BELT under light pressure and real beams, 1 km, all pairs of neighbouring orbits, three years | no pair shades another. Smallest gap seen from the whole solar disk 1.019, 1.009, 1.010, 1.009 and 1.009 km at 100, 200, 300, 500 and 1,000 g/m². Shading would begin at 1.0065 km. At 300 g/m² the shift stays within 70 m of the plan and the altitude within 50 m. B stays at least 5.8 km clear of Earth's half-shadow |
| The same for A, 16 months | no pair shades another. Smallest gap 1.029, 1.044, 1.055, 1.060 and 1.013 km at 100, 200, 300, 500 and 1,000 g/m² |
| The same for C and D, distance along the radius, planned 2.54 km | at least 2.40 km at 300 g/m², 2.34 km at 200 g/m² and 1.84 km at 100 g/m². The panels need 1.41 km |
| The motion at 300 g/m² with steps of 15 or 60 s instead of 30 s, or with twice as many directions, rays and parts of the orbit | the smallest gaps of B change by less than 1 m |
| BELT with 10 km squares, or with 10, 20 and 50% of the light deflected | no pair shades another in 16 months |
| Deflected light followed through all the shifted orbits, 1 km, 100 to 1,000 g/m², all bands on | meets a panel: 8–10% of the light of A and B, about 6% of C, 2–3% of D. No ray meets Earth |
| Light with fewer orbits against `bands.cpp` with the real orbits, 1 and 100 km, 100 to 500 g/m² | within about 2 percentage points |
| Heat with fewer orbits against rays through the real orbits, 1 and 100 km, 100 and 300 g/m² | shares within about 2 percentage points |

The first check is built into `bands.cpp` (`check`). `pressure_check.cpp` runs the checks of motion and of deflected light, and `bands.cpp` (`layout`) the one of light with fewer orbits. In the motion check the program measures every orbit once a day and finds the beam for the next day from one supply of light. This beam corrects the shift, the altitude and the plane together, passes 100 km above Earth and is off in Earth's shadow. If the light is not enough, the plane waits. In B this never happens from 100 g/m². In A it happens on about 2% of the days, when the orbits cross Earth's shadow in summer. Their planes then move by several kilometres, all together, and return. In C and D it happens only at 100 g/m², on 30% and 10% of the days.

An earlier version of this check tested only ten pairs per band, looked only from the centre of the Sun and did not control the plane. It also kept the altitude with a force that was not counted in the light of the beam. The tests repeat the heat check at 331 km. The projected-area and single-orbit geometry are also covered by the tests. The other checks were one-off programs run from 22 to 25 December 2026 and are not kept in the project.

## Simplifications

- Satellites move at constant speed on their orbits. The orbits start 137.508° apart in phase.
- Earth is an opaque sphere without an atmosphere. Atmospheric refraction and absorption are ignored. Drag sets only the [lower limit](#bands) of the belts. The plan of the orbits does not reserve light against it, although at 800 km in years of high solar activity it takes almost all the deflected light. The light that BELT loses at 1 km because its rays pass through the air near Earth's edge is about 0.002% over the year, for A it is 0.1%.
- Orbits are ideal: J₂ sets the precession, and other perturbations and orbital errors are ignored. Light pressure is [included](#light-pressure-and-deflected-light).
- Panels are flat and rigid, and point at the Sun perfectly. Forces that bend or turn such large bodies are ignored.
- Every panel deflects exactly the light that its cells cannot use, into the narrowest possible [fan](#light-pressure-and-deflected-light) and without loss.
- The solar disk is uniformly bright.
- Efficiency does not depend on temperature. Degradation and power transmission are ignored.
- Panels radiate evenly in all directions. They reflect sunlight as flat mirrors that face the Sun, so it never reaches Earth, and what meets other panels is not counted.
- Earth reflects 29% of sunlight everywhere, evenly in all directions. Shade of the panels on Earth does not reduce it.
- Panel heat uses annual mean shares and powers. Combining them date by date would lower the heat that reaches Earth by less than 1%.
- The gaps are geometric. Navigation errors and collision avoidance need a separate study.
- The 24% and 113% gaps in A, C and D are a design choice, not a physical limit.
