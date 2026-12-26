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

BELT stands for Belt of Eternal Light, after the peaks of eternal light at the lunar poles. The name is justified for band B alone with panels up to 241,000 km²: nothing shades them at any time of the year. Adding C or D shades it.

BELT ends at 2,434 km. Up to there the orbits, as seen from the edge of the solar disk, get wider with altitude, so they stay nested. Higher up they get narrower and cross each other.

**The lower limit, 800 km.** The panels carry no fuel. Only the light that they [deflect](#light-pressure-and-deflected-light), 30% of sunlight, holds them against the drag of the air. The paper compares the two forces. In years of high solar activity they are equal at about 800 km, and lower down the light is not enough. Both forces grow with the area, so the limit depends neither on the size nor on the mass of the panels. If the density of the air is wrong by a factor of 1.5, it moves by about 40 km.

The same limit holds for the edges, because the air acts on every part of a panel: no panel edge in any band comes closer than 800 km to the surface. This limits the area of a panel to 11.75 million km². A and C are empty at 241,000 km².

## Panels

Every panel is a flat rhombus that faces the Sun. Its size is given by its area S, and lengths follow from √S. The acute angle is 50°, one side is 1.143·√S and the height is 0.875·√S. All enabled bands use the same area, from 1 to 11,750,000 km². Seven areas have a button: 1, 10, 100, 1,000 and 10,000 km², then 241,000 km², the largest with which all of BELT stays without shade, and 11,750,000 km², the largest whose edges stay above 800 km. These two limits are searched from below in steps of 1,000 and 10,000 km². The graph has 229 areas, 2 to 60 for each factor of ten. The areas without a button are calculated in the same way, only with 40% of the rays for light and an eighth for heat.

Above the second limit the number of panels falls in large steps, so the most light does not always come from the largest panels: 8 panels of 11 million km² would receive 118 PW, 7 of 11.75 million 111 PW.

**Orientation.** One side of the rhombus, the base, lies along the orbit as seen from the Sun. The other side leans by 40°. Seen from the Sun an orbit is an ellipse, and its panels come closest at the ends of the long axis. There every panel also turns about the line to the Sun by the angle A, so that the slanted sides of neighbours move apart. Elsewhere the turn is A·cos²u, where u is counted along the orbit from the end of the long axis. For every date and orbit A is the smallest angle with which neighbours on the orbit do not shade each other. In BELT it is largest in June, 34.9° at 1 km², and falls to 0.6° around the days when the orbits face the Sun. In orbits of C and D that are seen almost from the edge, neighbours cannot avoid each other. There A is 40°, which leaves the least shade.

**The angle of 50°.** `layout.cpp` and the page were run for all whole angles from 40° to 60°, and the power was averaged over five areas from 0.9 to 1.1 km², because the whole number of orbits makes it jump by about 0.5%. The maximum is flat: at 300 g/m² angles from 43° to 51° differ by less than 0.4%, and 60° gives 9% less. The highest value is at 49°. 50° gives 0.2% less at 300 g/m² and the same without light pressure. It was chosen because a panel of this shape needs a slightly lighter structure. The angle is one number in the model, `ANGLE` in `panel.hpp`.

This section describes the layouts without light pressure, which the tables use. [Light pressure](#light-pressure-and-deflected-light) leaves room for fewer orbits.

### BELT with several orbits

`layout.cpp` packs orbits inwards from 2,429 km. No further orbit fits between it and the end of BELT at 2,434 km. It reserves room for every relative phase, the whole solar disk and all dates, plus 0.1% of √S. The method is conservative: it always gives a layout without shading, but may miss a few percent of capacity.

- The angle between the Sun and the normal of an orbit never exceeds its tilt plus 23.72°, the envelope for the whole year. The exact value is 23.704° with the disk of the Sun, on 20 June. The length of the longest ribbon uses it, because the rounding would take 5 km from it.
- Every orbit sweeps a strip in the sky, as wide as its turned panels plus an allowance for curvature and for the solar disk. For eleven of these angles and 31 directions the strips of neighbouring orbits must stay apart.
- Along an orbit the panels are as close as the turn allows on all dates.

For an angle of 90° and no turn, the same formulas give the layout of the earlier version with squares: 196 orbits and 7,851,909 panels at 300 g/m².

### BELT with one orbit

`layout.cpp` finds the largest number of evenly spaced panels at 2,429 km that never shade each other. It compares their actual outlines for 180 dates and 360 orbit positions, including rays from the edge of the solar disk, with a margin of 0.1% of √S. This is used from about 25,500 km².

- Up to 241,000 km² the whole orbit stays clear of Earth's shadow, with the same margin.
- Above that, the overlap of the panels with Earth's silhouette is integrated over the orbit. The result is the mean over one revolution.

### Other bands

A, C and D repeat the tightest spacing that occurs in BELT at any of the areas: centres 1.01 bases apart along an orbit, and a step of 2.242·√S between orbits. The long diagonal of the rhombus is 2.071·√S, so panels of neighbouring orbits cannot touch, whatever their turns. A continues the packing of BELT and its orbits are never closer than this step, so A and B shade neither themselves nor each other. C starts at 2,434 km or higher. C and D cannot avoid shading, because their orbits cross each other in the sky.

### Gaps

Smallest free gaps in A and B without light pressure, from the outlines of the panels at random dates and places, for rays from the whole solar disk:

| Area, km² | Neighbours on an orbit, seen from the Sun | In space | Neighbouring orbits, seen from the Sun | In space |
|---|---|---|---|---|
| 1 | 8.6 m | 8.7 m | 14 m | 0.68 km |
| 10 | 27 m | 27 m | 44 m | 2.2 km |
| 100 | 78 m | 79 m | 139 m | 6.9 km |
| 1,000 | 192 m | 192 m | 435 m | 21.4 km |
| 10,000 | 140 m | 142 m | 1.6 km | 67.2 km |
| 241,000 | 507 m | 3.3 km | – | – |

The gaps between neighbours are much smaller than with squares, 242 m at 1 km². The price of the extra light is that every panel has to keep its place to a few metres. [Accuracy](#accuracy) describes how this was tested.

## Ribbons

A ribbon is a flat rectangle in the plane of its orbit, with the length L towards the middle of Earth and the width W along the motion. In the simulator W is always 17 m, and the area sets the length. Its normal is the normal of the orbit. It receives L · W · cos γ of sunlight, where γ is the angle between the Sun and this normal. For the BELT γ stays below about 45°, and the annual mean of cos γ is about 0.93.

- **Along the orbit** the ribbons lie in one plane and cannot shade each other. They are closest at their lower ends, where neighbours keep a gap of 0.74 m at 300 g/m², explained [below](#gap-between-neighbours). On an eccentric orbit this holds at its slowest point. 0.06% of the step is added, because the flattening of Earth changes the distance between neighbours within a turn.
- **Between the orbits** the strips that the ribbons sweep in the sky never overlap, on any date, at any position of the ribbons and for the whole disk of the Sun. The only extra room is the reserve for the errors of the control described [below](#light-pressure-and-deflected-light). The lower edge of every ribbon of the BELT stays outside the shadow of Earth.
- **The highest orbit** of the BELT is a little higher for long ribbons: 2,436 km for 28.9 km and 2,485 km for 623 km. The lower edge decides, and it stays farthest from the shadow there.
- **The other belts** repeat the smallest step of the BELT along the radius, as with rhombi.

The area hardly matters for the light: rows of short and long ribbons fill the same part of the sky. With only a few orbits the light changes in steps, because a whole number of rows must fit. The BELT receives 18.0 PW of direct light with ribbons of 0.491 km², 18.3 PW with 1 km², 14.9 PW with 2 km², 19.0 PW with 5 km² and 39.6 PW with 10.6 km². From about 3.2 km² it has a single orbit.

**The length of the baseline design** follows the density, the deflected light and the absorptance. It is the longest ribbon, in steps of 0.1 km, with ten orbits in the BELT whose lower ends stay out of the half-shadow of Earth all year. With one length for all densities the number of orbits would jump between nine and ten and hide the effect of the density itself.

| Density, g/m² | Length, km | Mass of a ribbon, t | Lowest orbit, km | Distance to the half-shadow in flight, km | Direct light of the BELT, PW |
|---:|---:|---:|---:|---:|---:|
| no light pressure | 28.4 | – | 1,474 | 0.3 | 18.5 |
| 500 | 28.7 | 244 | 1,458 | 1.0 | 18.2 |
| 300 | 28.9 | 147 | 1,446 | 0.5 | 18.0 |
| 200 | 28.6 | 97 | 1,443 | 5.0 | 17.4 |
| 100 | 26.9 | 46 | 1,443 | 22.6 | 15.3 |

The plan of the orbits uses their mean shape. In flight the flattening of Earth also changes the radius and the inclination within every turn, and the lower ends come closer to the half-shadow by J₂R²/a · (¼ cos g cos² t − ¾ sin g sin t cos t), about 0.6 km. Here t is the tilt of the orbit and g = t + 23.7° the largest angle between the Sun and its normal. The choice of the length asks for this distance. `pressure_check.cpp` flew the lowest orbits for three years, and none of these ribbons entered the half-shadow. Ribbons 0.1 km longer did at 300 and 500 g/m² and without light pressure. At 100 and 200 g/m² the lower limit of the BELT, 1,442 km, decides. If ten orbits do not fit at all, as at 100 g/m² without deflected light, the page takes ribbons of 10 km.

Long ribbons leave no room for some belts. At 300 g/m² C has an orbit up to 329 km and A up to 483 km. D always has at least two. With 5.5 km² all four belts are there, with one orbit each in A, B and C and three in D, and receive 101.4 PW of direct light.

**The longest ribbon** is the one whose lower end stays out of the half-shadow of Earth all year on the orbit that suits its length best without light pressure, 2,470 to 2,510 km high. The page finds it again for every density, absorptance and share of deflected light. Light pressure shifts the orbit away from the shadow, so lighter ribbons can be longer. The width does not matter.

| Density, g/m² | Deflected light | Longest ribbon, km | Shift of the orbit, km | Direct light of the BELT, PW |
|---:|---:|---:|---:|---:|
| no light pressure | – | 577 | 0 | 38.5 |
| 500 | 30% | 605 | 22 | 39.2 |
| 300 | 30% | 623 | 37 | 39.6 |
| 200 | 30% | 646 | 56 | 40.0 |
| 100 | 30% | 715 | 113 | 41.3 |
| 300 | 0% | 477 | 135 | 30.2 |

`pressure_check.cpp` flew these ribbons for three years. With steering, and without light pressure, they kept 0.1 to 0.6 km between their lower end and the half-shadow, so the limit has almost no reserve. Without the deflected light nothing holds the plane of the orbit. Even an upright ribbon drifted by 50 km, and its lower end entered the half-shadow by 2.8 km. If light also twists the ribbon, the plane drifts much farther. On higher orbits, which this rule leaves to the next belts, a ribbon without steering could be longer, because light pressure shifts them less.

Light pressure pushes a ribbon only partly along the plane of its orbit. The light that is neither absorbed nor deflected is reflected as by a mirror and does not push it along the plane at all. The deflected light leaves within the plane of the orbit, 0° to 6.94° above the ribbon, and passes Earth at 100 km or more. 4.3% of it meets other ribbons of the BELT, none meets Earth. This is without the rise of the beam that holds the plane of the orbit. With it the share falls to 4.0% at 300 g/m² and 3.1% at 100 g/m². The layout keeps 5%.

`pressure_check.cpp` flew one ribbon of the baseline length on every orbit for three years, with its twist and with the control described [below](#hold-of-the-twist). At 200, 300 and 500 g/m² no neighbouring orbits shade each other. The smallest free gap for the whole disk of the Sun was 87, 67 and 53 m. A flight of ten years at 300 g/m² gave the same, 66 m. The outlines in this check are those of upright ribbons. Their swing and twist would take at most about 9, 8 and 7 m of it. Ribbons of 10, 50 and 100 km pass the same check at 300 g/m². To hold the plane of the orbit, the ribbon must also be able to raise the beam. At 300 g/m² the mean angle of the beam above the ribbon is 5.5°. Its highest value within a turn exceeds 6° on 55% of the days and 8° on 10%, and it reaches 13.1°. The difference between the two halves of the width, which holds the twist, comes on top. At 100 g/m² the beam would need more than 20° on 11% of the days. The plane is then off by up to 24 km, and in the second year one pair of orbits shades each other for a time, by up to 0.4 km. If the beam may rise to 30°, the plane stays within 0.7 km and no orbits shade each other.

In the other belts, at 100 and 300 g/m², orbits of A do not shade each other either, and in C and D neighbouring rows stay at least twice as far apart along the radius as when they touch. But the beam cannot hold all planes there. At 300 g/m² they are off by up to 9 km in A, 0.3 km in C and 30 km in D, and neighbours sway together.

Gravity keeps a ribbon upright. `ribbon_swing.cpp` calculates this for a stiff ribbon. On an orbit with the eccentricity 0.0043 it swings by 0.24° about the vertical in the plane of the orbit, or up to 0.5° with the free swing. The simulator does not show the swing and the twist.

### Hold of the twist

Gravity holds the twist about the long axis only weakly, because a ribbon 17 m wide has little inertia across its length. If light pushes at a point 1% of the width away from the centre of mass, a ribbon without control twists by up to 24° at 300 g/m². This is too much. The changed light pressure then disturbs the orbit faster than the beam can correct it: in the flights the planes of the orbits drifted by up to 191 km, orbits shaded each other, and neighbours on one orbit lost their places and met.

So the beam also holds the twist. It rises more on one half of the width than on the other. With one half raised by 20° and the other left flat, the torque is d · sin 20° / 8 of the sunlight times the width, where d is the share of deflected light. With d = 30% this is 20% more than the push of light at a distance of 1% of the width needs. `pressure_check.cpp` flies this control with ten times the stiffness of gravity, and counts the push of the raised half across the ribbon. The largest twist is then:

| Density | Largest twist | Light lost by the twist |
|---|---|---|
| 500 g/m² | 0.7° | less than 0.01% |
| 300 g/m² | 1.1° | less than 0.01% |
| 200 g/m² | 1.6° | 0.01% |
| 100 g/m² | 3.2° | 0.06% |

The loss is so small that the simulator leaves it out. For a ribbon of 28.9 km at 300 g/m² the torque reaches 0.46 N·m in flight, and the beam can give 0.50 N·m. It grows with the length, to about 8 N·m for 500 km. It is largest when the Sun stands closest to the normal of the orbit. `ribbon_swing.cpp` gives about half of this, because it keeps the Sun at its largest angle. With less than about 25% of deflected light the beam cannot hold the twist fully. In flights of three years with 20% it reached 3.7°, and neighbours only just stayed apart. Then the centre of the light pressure must be closer to the centre of mass. The page does not check this.

### Gap between neighbours

The gap is the smallest one with which neighbours on one orbit never touch or shade each other. There is no other margin in it. `pressure_check.cpp` finds it with flights of two neighbours on every orbit of the BELT for three years, for rays from the whole disk of the Sun:

| Density | Gap in the simulator |
|---|---|
| 500 g/m² | 0.44 m |
| 300 g/m² | 0.74 m |
| 200 g/m² | 1.11 m |
| 100 g/m² | 2.25 m |

The simulator uses 0.736 q + 0.004 q² metres, where q is 300 g/m² divided by the density. This follows the results for the orbit that needs most, the highest one at 2,436 km, and is at most 0.02 m above them. At 300 g/m² neighbours stayed apart for ten years. The gap does not depend on the length, because the force of light and the mass both grow with the area. It was found for a width of 17 m and 30% of deflected light.

What moves the neighbours in these flights:

- **Mass**: one is 1% heavier than the other, or 1% lighter. The control does not know this and answers only to errors of place, speed and twist. At 300 g/m² it keeps the ribbon within 0.24 m along the orbit and 0.77 m across it, with at most 3.3% of the sunlight.
- **Swing**: light pushes each ribbon at a point 1% of its length and width away from the centre of mass, in opposite directions for the two. At 300 g/m² their ends then differ by up to 0.7 m. This takes most of the gap. A weak torque damps the swing, with 5% of the critical damping.

The 1% differences, the damping and the stiffness of the control are assumptions, everything else follows from the motion. The stiffness hardly matters: ten times more leaves the same gap. Bending of the ribbon, uneven edges and errors of the measured place and twist are not included. In the outer belts, above all in D, the Sun can stand almost in the plane of the orbit. The gap is not checked there, but such light carries little power.

### Accuracy for ribbons

`ribbon.cpp` calculates the light, the shade and the heat for the default properties. For other properties the page adjusts these tables to the new number of ribbons. For ribbons of 10, 50 and 100 km from 100 g/m² up to no light pressure this agrees with `ribbon.cpp` within 2%, and for the longest ribbons of each design within about 3%.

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

**Light that meets other panels.** All panels face the Sun, so they are almost edge-on to the fan, and most of it passes between them. `pressure_check.cpp` follows it through the real orbits. With the default properties and all bands on, 10.7% of the deflected light of A meets a panel, 10.7% for B, 7.1% for C and 3.1% for D, most of it in the same band. For BELT alone it is 9.2% at 1 km², 8.8% at 100 km² and 6.6% at 10,000 km². This light falls on the backs of the panels. They absorb the share α of it as heat. It also pushes them against their own steering, so this part of the recoil is not counted as useful.

**The orbits.** With P the pressure of absorbed sunlight, the push away from the Sun is P·[(1 − d)(2 − α) + 1.081 d], because the fan leaves slightly towards the Sun. Sideways a full beam gives 0.996 P·d, less the part that meets panels. The share for all bands at 1 km² is used for every area and selection of bands. BELT alone loses less, so for it this is on the safe side.

The same beam has three jobs: it holds the shift, and it keeps the altitude and the plane of the orbit. The plan of the shift uses 80% of the beam and leaves 20% for the rest. For each altitude the page finds the yearly path of the orbit, with J₂, the seasons and Earth's shadow, whose shift has the smallest mean square with this light. It then places the orbits:

- **A and B** from the top down. The gap between neighbours on every date, as seen from the middle and from both edges of the solar disk, is the one that `layout.cpp` requires, plus the reserve below. The orbits are exact ellipses with Earth in the focus. No orbit of B enters Earth's shadow. A also keeps the step of 2.242·√S and its edges at least 800 km above the surface.
- **C and D** with a step of 2.242·√S along the radius, on every date and at every point of the orbit, plus the same reserve.
- Altitudes whose orbits would cross others stay empty.
- **The reserve.** Light pushes the far half of an eccentric orbit longer than the near half, which slowly turns the plane of the orbit. When the Sun is almost perpendicular to the plane, the beam lies in the plane and cannot prevent this. So the planes sway over the year, by about 1 km at 300 g/m² and 27 km at 100 g/m². Neighbours sway almost equally. The gap is larger by 1.5 times the difference between them, estimated from the difference of their shifts, and by 0.015% of the shift for errors of the control. At 300 g/m² this is a few metres for most pairs.
- **B with one orbit** keeps the number of panels and the turns that it has without light pressure. The shift moves this orbit about 35 km away from Earth's shadow in June, when it is closest. But it also makes the spacing uneven by up to 0.75%. At 241,000 km² and 300 g/m² neighbours with these turns would cover each other's edges by up to 1.4 km of 561 on about half of the dates. The model does not count this. All 94 panels stay without shade if their turns are chosen for the shifted orbit, with a free gap of at least 0.6 km. With 93 panels the gap is 5.4 km.

All bands with 1 km² panels and 30% of the light deflected:

| Density, g/m² | Orbits A / B / C / D | Panels, share of the layout without light pressure, A / B / C / D | Largest shift, km, A / B / C / D | Electricity of all bands, PW |
|---|---|---|---|---|
| 100 | 222 / 178 / 87 / 479 | 77 / 73 / 22 / 40% | 87 / 185 / 355 / 644 | 16.79 |
| 200 | 246 / 210 / 182 / 716 | 86 / 86 / 47 / 60% | 48 / 94 / 244 / 413 | 22.86 |
| 300 | 254 / 221 / 228 / 810 | 88 / 91 / 60 / 68% | 35 / 65 / 194 / 330 | 25.22 |
| 500 | 262 / 229 / 276 / 900 | 91 / 95 / 73 / 76% | 23 / 39 / 150 / 243 | 27.41 |
| 1,000 | 272 / 236 / 325 / 984 | 95 / 98 / 86 / 83% | 12 / 20 / 100 / 156 | 29.46 |

BELT alone with 1 km² panels:

| Density, g/m² | Deflected light | Orbits | Panels | Share of the layout without light pressure | Mass, billion t | Direct sunlight, PW | Electricity, PW |
|---|---|---|---|---|---|---|---|
| 100 | 30% | 178 | 7,766,016 | 72.5% | 0.78 | 10.57 | 3.19 |
| 200 | 30% | 210 | 9,245,483 | 86.3% | 1.85 | 12.58 | 3.80 |
| 300 | 30% | 221 | 9,759,280 | 91.1% | 2.93 | 13.28 | 4.01 |
| 500 | 30% | 229 | 10,135,547 | 94.7% | 5.07 | 13.80 | 4.16 |
| 1,000 | 30% | 236 | 10,462,559 | 97.7% | 10.46 | 14.24 | 4.30 |
| 300 | 10% | 141 | 6,125,140 | 57.2% | 1.84 | 8.34 | 2.52 |
| 300 | 0 | 93 | 4,044,428 | 37.8% | 1.21 | 5.51 | 1.66 |

With the default properties B ends at 2,410 km with wide steps above 2,280 km, and the range between C and D, 3,159–3,676 km, is empty.

**Fewer panels.** The tables of light and heat are for the layouts without light pressure. When bands hold fewer panels, they shade and heat each other less. The page interpolates between the tables with and without each band. For the light that C and D lose to their own panels, and that D takes from Earth, it uses powers of the share of panels, fitted to `bands.cpp` with the real orbits. For heat it uses `sparse.cpp`, which follows heat rays with none, half and all of the orbits of a band.

What is not included:

- **The shift in the picture and in the shading.** The scene and the magnifier draw the orbits as circles at the calculated altitudes. The light and heat tables also use circles.
- **Details of the deflected light that meets panels.** Its share is calculated for the default panels and scaled with the area of the panels that it meets. The orbits always use the share for all bands and 1 km² panels. The 10% that the backs do not absorb is assumed to leave to space.
- **Smaller forces**: pressure of the light and heat from Earth, gravity of the Moon and the Sun, and smaller terms of Earth's gravity. They act on neighbouring orbits almost equally.
- The steering rule is workable but not proven to be the best. Orbits that all shift together could leave more room.
- **Panels lighter than 100 g/m².** The simulator accepts them, but the motion was checked only from 100 g/m² up.

## Shading

Orbits at different altitudes have different periods, so relative positions keep changing. `bands.cpp` calculates the average over these positions for 45 dates, about eight days apart. Between them the shares are interpolated linearly, and the annual graph shows each of the 365 days. The program follows 60,000 rays per band from points on the panels to points on the solar disk. An orbit that crosses a ray blocks it with the probability that one of its turned panels is there. Where an orbit bends sharply in projection, the outlines are integrated over the phase, and the neighbours on the panel's own orbit are tested one by one.

The simulator shows these quantities:

- **Panel shading** (annual graph): the share of the panels' sunlight lost to Earth's shadow and to other panels.
- **Sunlight blocked** (details of Earth's total in the influence table): the share of the sunlight heading for Earth that the belt intercepts, about 173.94 PW in total at the mean distance.
- **Mutual influence** (table): see [below](#mutual-influence).

For the Earth row, `bands.cpp` and `annual.cpp` also follow the rays that end in Earth's shadow and find how much of their light would pass the other panels. Light that another panel would block anyway is not counted as a loss to Earth.

## Sunlight reflected by Earth

Earth reflects 29% of sunlight, evenly in all directions and with the same share everywhere on its day side. Part of it reaches the side of the panels that faces the Sun and becomes electricity with the same efficiency as direct sunlight. `heat.cpp` finds this part for every area and band selection: for 32,768 points per band it sends a ray towards a random point of Earth's disk and checks that no other panel is in the way. The change over the year is stored as a mean and three harmonics.

Annual means at 1 km², in percent of the direct sunlight that the band receives:

| Bands | A | B | C | D |
|---|---|---|---|---|
| B | – | 0.55 | – | – |
| All | 0.71 | 0.58 | 0.43 | 0.21 |

For BELT at 1 km² this adds 0.02 PW of electricity. Over the year the share changes between 0.70% and 0.36%.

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

`heat.cpp` finds where this radiation goes. For every area and band selection it follows 262,144 rays per band from both faces, with random dates and orbital phases, until they meet Earth, a panel or space. The table holds annual mean shares. Heat that reaches other panels is radiated again, and the page solves this exchange for the active bands.

Earth reflects 29% of sunlight and radiates the remaining 71% evenly, 242 W/m² on average. The panels intercept some of both, on both sides, and return part to Earth. This is included.

Two results follow from the balance:

- Emissivity sets the panel temperature but not the heat that reaches Earth. All the heat has to leave in any case.
- The panels are nearly edge-on to Earth. In BELT 11–12% of the radiation reaches it directly.

The simulator shows the **temperature in sunlight**: a panel in full sunlight, averaged over the band, for the sunlight of the selected date. The table below gives annual means. Radiation from Earth and other panels enters as its annual mean. Both faces have the same temperature. The effect on Earth is in the Earth column of the [influence table](#mutual-influence):

- **Heating**: the thermal radiation of the panels that reaches Earth.
- **Shading**: the blocked sunlight. Earth would have absorbed 71% of it.
- **Net**: heating minus these 71%. W/m² refers to the whole surface of Earth.

Annual means with the default properties:

| Area, km² | Bands | Temperature in sunlight, °C | Heat from panels, W/m² | Shading of Earth, W/m² | Net effect, W/m² |
|---|---|---|---|---|---|
| 1 | B | 49 | +2.42 | 0.00 | +2.42 |
| 1 | A+B | 50–51 | +5.89 | −0.20 | +5.69 |
| 1 | A+B+C | 50–52 | +7.72 | −0.20 | +7.52 |
| 1 | All | 50–53 | +13.42 | −5.35 | +8.07 |
| 10,000 | A+B+C | 48–50 | +7.64 | −0.16 | +7.48 |
| 241,000 | B | 43 | +4.75 | 0.00 | +4.75 |
| 11,750,000 | B | 40 | +17.26 | −1.84 | +15.42 |

For B at 1 km², sending all electricity away from Earth lowers the temperature to 7 °C and the net effect to +1.38 W/m². An absorptance of 75% with on-board use gives 35 °C and +1.84 W/m². Panels that deflect nothing would be at 73 °C.

For comparison, the total human influence on climate from 1750 to 2019 is 2.72 W/m² ([IPCC AR6, chapter 7](https://www.ipcc.ch/report/ar6/wg1/chapter/chapter-7/)). The table is for Rhombi. For Surface see [Surface mode](#surface-mode).

### Change of Earth's temperature

The simulator converts the net effect ΔF into degrees with the simplest climate model, in which warming is proportional to the change in the energy balance:

ΔT = κ · ΔF, with κ = 0.8 °C per W/m², likely range 0.6–1.0

ΔT is the final warming, after the climate has adjusted. The paper uses the same value. It is the rounded middle of two estimates:

- **Carbon dioxide.** Doubled CO₂ changes the energy balance by 3.93 W/m² and finally warms Earth by 3 °C, likely range 2.5–4 °C ([IPCC AR6, chapter 7](https://www.ipcc.ch/report/ar6/wg1/chapter/chapter-7/)). This gives 0.6–1.0 °C per W/m².
- **A brighter Sun.** In two climate models of Wolf and Toon ([2014](https://doi.org/10.1002/2013GL058376), [2015](https://doi.org/10.1002/2015JD023302)) an addition of 27–34 W/m² gives 0.7–0.9 °C per W/m².

The likely range is the wider one, from CO₂.

| Area, km² | Bands | Net effect, W/m² | Temperature change, °C | Range, °C |
|---|---|---|---|---|
| 1 | B | +2.42 | +1.9 | 1.5–2.4 |
| 1 | A+B+C | +7.52 | +6.0 | 4.5–7.5 |
| 1 | All | +8.07 | +6.5 | 4.8–8.1 |
| 241,000 | B | +4.75 | +3.8 | 2.9–4.8 |
| 11,750,000 | B | +15.42 | +12 | 9–15 |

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

- **Total** is the effect of all rows together. For panels, its shading is the difference between full sunlight and the light received. Light blocked by two rows at once would not return if only one of them were removed, so it is in no single cell and the total can exceed their sum. With A+B+C at 1 km² the difference is 0.03 PW for C, with all bands at 10,000 km² up to 0.38 PW. Heating cells add up exactly.
- Total °C for panels compares them with a lone panel in constant full sunlight that receives nothing from Earth.
- For panels, °C is the change in the temperature that matches the average heat load over sunlight and shade. It is lower than the temperature in sunlight.
- For Earth, °C uses the climate estimate above, with the same limits.
- Values below 0.001 PW in the Earth column are treated as zero, because the table is rounded.
- Surface mode has the same table for the continuous surfaces.

## Sunlit side and deflected light in the scene

**Sunlit side.** The panels look dark and glossy, like glass over solar cells. The panels deflect only light that their cells cannot use, which is infrared. So of visible light they reflect the whole share 1 − α, 10% by default, or 7% of all sunlight. The model takes this reflection as that of a mirror, in the light pressure and in the heat too. Real panels come close to it: for the solar cells of the Galileo satellites the [published coefficients](https://www.gsc-europa.eu/support-to-developers/galileo-satellite-metadata) are 92% absorbed, 8% reflected as by a mirror and 0% scattered.

- **From most directions** a mirror that faces the Sun shows only the black sky. The scene uses blue for A, cool gold for B, silver for C and indigo for D. The gold is brighter to make BELT stand out. This is brighter than in reality, otherwise the bands would be lost against the sky. So the brightness of the bands cannot be compared with that of the ground, and it does not depend on α.
- **The Sun is reflected in the panels.** All of them face the Sun, so together they are one large flat mirror made of pieces, and the image of the Sun is exactly opposite to the Sun in the sky. It is as large as the Sun itself, 0.53°. The scene draws it for the same camera as the Sun in the background. At 1× zoom with BELT alone this camera is 22,600 km from the middle of Earth, so the image covers about 210 km of the belt. In **Sun view** it falls on Earth, where BELT has no panels. When the camera turns about 19° away from the Sun towards an end of the belt, the image lies on BELT and slides along it. The magnifier shows the disk made of single panels.
- **Around the image** there is a weak sheen in the colour of the band, about 9° wide, because real panels are not perfectly flat and parallel. A narrower white highlight surrounds the solar disk. On the curved sheet a broader highlight follows the bend.
- **Earth in the reflection.** For rhombi and the continuous surface, the renderer reflects the viewing ray about the local normal. Where that ray meets Earth, it samples the built-in daytime map and shades it by the local Sun angle. The highlights and the strength of the reflected image are visual approximations. They do not enter the power or temperature calculations.
- **Brightness.** The image is as bright as the share 1 − α of the disk of the Sun. A screen cannot show this, so its strength grows with the square root of 1 − α and is full from 10%. With α = 100% there is no image.
- **From far away**, beyond about 2 million km, the image is larger than the belt, and the whole belt flashes at once. BELT with the default panels would then be about 870 times as bright as the fully lit Earth, for a geometric albedo of 0.4. The scene does not show this.
- **In Surface mode** the sheet is curved and works like a mirror ball. The image of the Sun is smaller than a pixel, so it is drawn about 7 pixels wide. It appears where the sheet is square to the middle between the Sun and the camera. BELT alone is a narrow strip with few such places, so in June the image is seen from only about 10% of all directions, with all bands from about 70%.

The reflected light of BELT alone meets no other panel up to 241,000 km², because nothing stands between its panels and the Sun. If the panels scattered this light evenly instead, BELT at 1 km² would be about 0.5 °C warmer and its net effect on Earth about 7% larger. Where panels shade each other, a part of the reflected light meets the backs of other panels. This is not counted. Not shown are the reflections of Earth and of other panels, and the dust and wiring that scatter a little light.

**Deflected light.** It is visible only from inside the [fan](#light-pressure-and-deflected-light), so the camera has to be 0° to 6.94° above the panels, towards the Sun. The directions of the beams around the Sun are those of the calculation of the orbits, for each altitude and date:

- One beam steers. It has nearly the same direction in neighbouring orbits, except where it has to turn away from Earth. From there the whole belt flashes.
- The rest of the light leaves in two opposite beams along the edge of Earth. From any other direction only the two ends of the belt flash.

So each panel sends at most three narrow beams, but all panels together shine in every direction around the Sun. For BELT with the default panels 56–80% of the light steers on the dates checked. **Panel view** shows the shares of the directions for all panels of the selected belts. Its rays follow the share to the power of 0.4, otherwise the weak directions would be invisible.

No beam is brighter than its source. With 30% of the light deflected, a panel inside a beam is up to 0.3 times as bright as the disk of the Sun. The scene cannot show this, so a panel in a beam has one full brightness, and the glare around it grows with the square root of the total brightness. A beam is 0.53° wide around the Sun and is drawn 5° wide with soft edges.

The line at the top of the scene compares the light of all panels with Earth lit by half, both in the infrared that the panels deflect, for a geometric albedo of 0.25. The beams are spread over the width in which they are drawn. For distant observers the mean over a flash is:

| Direction of the observer | Brightness, × Earth | Flashes, days |
|---|---|---|
| in the plane of Earth's orbit | 1.7 | 7, twice a year |
| 30° from it | 2.1 | 8, twice a year |
| 60° from it | 5.2 | 14, twice a year |

A few directions lie in the main beams, and there the flash can be over 100 times as bright as Earth. **Side view** looks from such a direction. The colour is false.

**Surface mode.** The surface deflects the same share of light, which keeps it cooler. It needs no steering, so the direction around the Sun is a choice. Here each part sends its light along the edge of Earth, to the side where the surface itself is not in the way. The angle to the sunlight is the same as for the panels. From most directions on one side of the surface its two ends flash, and from the other side nothing is seen. The brightness leaves out light that Earth or another part of the surface blocks.

## Dark side of the panels in the scene

The side away from the Sun is coloured by its temperature, from dark red to amber. The scale is steepest from 36 to 53 °C: with the default properties the temperature in sunlight is 40–53 °C as an annual mean and 38–55 °C over the seasons, depending on area, bands and date. This is false colour: thermal radiation at these temperatures is invisible. The temperature follows from the sunlight of the date at each point and the annual mean radiation from Earth and other panels.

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

With ribbons of 28.9 km × 17 m and the default properties the BELT has 10 orbits with 28.9 million ribbons. They receive 17.95 PW of direct sunlight in the annual mean, from 14.86 PW in June to 19.81 PW at the end of January, and 0.17 PW from Earth. All four belts give 28.06 PW of electric power. The rest of this section is about rhombic panels.

Annual mean electric power in PW, Rhombi mode, with the light reflected by Earth and the default panel properties. Light pressure is included:

| Area, km² | Panels in BELT | B | A+B | A+B+C | All bands |
|---|---|---|---|---|---|
| 1 | 9,759,280 | 4.01 | 8.21 | 12.35 | 25.22 |
| 10 | 992,017 | 4.07 | 8.26 | 12.50 | 25.48 |
| 100 | 101,689 | 4.18 | 8.48 | 12.65 | 25.81 |
| 1,000 | 11,177 | 4.59 | 8.78 | 12.79 | 26.42 |
| 10,000 | 899 | 3.69 | 8.73 | 12.38 | 27.06 |
| 241,000 | 94 | 9.30 | 9.30 | 9.30 | 26.71 |
| 11,750,000 | 7 | 33.36 | 33.36 | 33.36 | 33.36 |

Equal values in a row mean that the added band is empty at that size. At 1 km² all bands hold 80,367,084 panels on 1,513 orbits. The panels of A at 1 km² lose 1.1% of their sunlight to the shadow of Earth, and lose none to other panels unless D is on.

Surface mode gives 17.60 PW for B, 28.72 for A+B, 42.27 for A+B+C and 97.54 for all bands.

### Panel shapes

![Direct sunlight on BELT by panel area for six panel shapes](panel_shapes.svg)

The figure compares shapes of equal area in band B alone, without light pressure. `layout.cpp` gives the rhombus and a parallelogram whose side along the orbit is a third of the other one, both with the acute angle of 50° and with the turn described [above](#panels). `core_A.py` gives the square, circle, hexagon and triangle, without a turn. The last four use the conservative packing at every size.

- At 1 km² rhombi receive 14.57 PW, 25% more than squares, 11.62 PW.
- The parallelogram 1:3 receives almost the same as the rhombus at small areas, 0.1% less at 1 km². It reaches further across the orbit, so it stays without shade only up to 81,000 km².
- The lines jump where one orbit fewer fits. Rhombi have a single orbit from 25,500 km².

## Accuracy

| Check | Result |
|---|---|
| Satellite shading against the outlines of individual panels at random positions, 1,000 and 10,000 km² | within about 0.3 percentage points of received light |
| The same formulas for squares, with an angle of 90° and no turn, 1 km², 100, 300 and 1,000 g/m² | the orbits and panels of the earlier version with squares |
| Gaps in A and B without light pressure, real outlines, all areas | no shade, see the [table](#gaps) |
| Surface table against separate ray tracing | within 0.4 PW of intercepted sunlight per band |
| Sunlight in `surface_heat.cpp` against the Surface table | within 0.07 PW of 244 for D, 0.002 PW for the other bands |
| Surface heat that reaches Earth against rays followed through every reflection and re-emission | within 1% for B, A+B and A+B+C, up to 6% low with D |
| Surface table of B alone against its projected area | within 0.001% |
| Layout with negligible light pressure against `layout.bin`, all areas and bands | same orbits, altitudes within 0.01 km, number of panels within 1 |
| Motion of BELT under light pressure and real beams, 1 km², all pairs of neighbouring orbits, three years | no pair shades another. Smallest free gap seen from the whole solar disk 24, 14, 13 and 13 m at 100, 200, 300 and 500 g/m². At 300 g/m² the shift stays within 70 m of the plan and the altitude within 50 m. B stays at least 12 km clear of Earth's half-shadow |
| Two neighbours on every orbit of BELT, one 1% heavier, three years, the same densities | no shade. Smallest free gap 8 m of the planned 8.6 m, at most 1.1 m off the place. This takes up to 2.7% of the sunlight |
| Motion of A, three years, 100 and 300 g/m² | no pair shades another. Smallest free gap 33 and 58 m |
| Motion of C and D, three years, 100 and 300 g/m² | panels of neighbouring orbits never touch: for every place and day their centres stay at least 1.8 and 1.3 times as far apart as at contact in C, 1.16 and 1.12 times in D |
| Deflected light followed through all the shifted orbits, 1 km², 300 g/m², all bands on | meets a panel: 11% of the light of A and B, 7% of C, 3% of D. No ray meets Earth |
| Light with fewer orbits against `bands.cpp` with the real orbits, 1 km², 100 and 300 g/m² | within about 2 percentage points |

The first check is built into `bands.cpp` (`check`). `pressure_check.cpp` runs the checks of motion and of deflected light, `bands.cpp` (`orbits`) the one of light with fewer orbits, and `layout.cpp` (`check`) the one of the gaps. In the motion check the program measures every orbit once a day and finds the beam for the next day from one supply of light. This beam corrects the shift, the altitude and the plane together, passes 100 km above Earth and is off in Earth's shadow. If the light is not enough, the plane waits. In B this never happens from 100 g/m². In A it happens on 1–3% of the days, when the orbits cross Earth's shadow in summer. Their planes then move by several kilometres, all together, and return. In C and D it happens at 100 g/m², on 14% and 9% of the days, but not at 300 g/m².

A panel keeps its place next to its neighbour by the smallest push that corrects the error over a whole turn (a Riccati equation in `pressure_check.cpp`). Light cannot push it along the line to the Sun, so a control that corrects every error at once needs more light, up to 6% of the sunlight, and can lose the panel.

The projected-area and single-orbit geometry are also covered by the tests. The checks of the Surface tables were one-off programs run in December 2026 and are not kept in the project.

## Simplifications

- Satellites move at constant speed on their orbits. The orbits start 137.508° apart in phase.
- Earth is an opaque sphere without an atmosphere. Atmospheric refraction and absorption are ignored. Drag sets only the [lower limit](#bands) of the belts. The plan of the orbits does not reserve light against it, although at 800 km in years of high solar activity it takes almost all the deflected light. The light that BELT loses at 1 km² because its rays pass through the air near Earth's edge is about 0.002% over the year, for A it is 0.1%.
- Orbits are ideal: J₂ sets the precession, and other perturbations and orbital errors are ignored. Light pressure is [included](#light-pressure-and-deflected-light).
- Panels are flat and rigid, and point at the Sun perfectly. Forces that bend or turn such large bodies are ignored.
- Every panel deflects exactly the light that its cells cannot use, into the narrowest possible [fan](#light-pressure-and-deflected-light) and without loss.
- The solar disk is uniformly bright.
- Efficiency does not depend on temperature. Degradation and power transmission are ignored.
- Panels radiate evenly in all directions. They reflect sunlight as flat mirrors that face the Sun, so it never reaches Earth, and what meets other panels is not counted.
- Earth reflects 29% of sunlight everywhere, evenly in all directions. Shade of the panels on Earth does not reduce it.
- Panel heat uses annual mean shares and powers. Combining them date by date would lower the heat that reaches Earth by less than 1%.
- The gaps are geometric. Navigation errors and collision avoidance need a separate study.
- The spacing in A, C and D is a design choice, not a physical limit.
