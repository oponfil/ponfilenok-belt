# Using the simulator

Open `ponfilenok-belt.html` in Chrome. It starts with the BELT alone and ribbons of 28.9 km × 17 m, the baseline design. While it loads, a bar shows the progress, and then the scene and the controls appear together. Reload the page to return every setting to its default. The physics is described in [model.md](model.md).

The line with the name stands above the panel on the right, on a phone above the scene. The black hole and the cat next to it open the website of Entropianism and the source code on GitHub, and the button switches between English and Russian. The first visit follows the language of the browser, later ones your last choice. An address with `?lang=ru` or `?lang=en` always opens in that language.

## Belt colours

The letters A–D identify the belts in order of increasing altitude. When describing the scene, you can also refer to each belt by colour. For example, the **Golden Belt** is belt B, the **Belt of Eternal Light (BELT)**.

| ID | Belt | Colour | Base colour (HEX) | Informal name |
| --- | --- | --- | --- | --- |
| A | Lower belt | Blue | `#276583` | Blue Belt |
| B | Belt of Eternal Light (BELT) | Gold | `#938B69` | Golden Belt |
| C | Upper belt | Silver | `#535C70` | Silver Belt |
| D | Outer belt | Indigo | `#31275B` | Indigo Belt |

The HEX values give the base colours of the sunlit faces. Shadows and reflections change how they appear. On the reverse side, colour shows temperature. Use the letters A–D in tables and calculations so each belt is identifiable from either side.

## Scene

- **Drag** to orbit, **scroll** to zoom up to 20×. The camera follows the Sun through the year until you drag.
- **Sun view** looks from the Sun towards Earth and restores 1× zoom.
- **Side view** looks along the panels into the infrared light that they send sideways, from the side where it is brightest. It holds like Sun view: when the date changes, the camera turns with the beam, until you drag. With BELT alone the beam swings quickly to another side twice a year, in mid-February and in early November. Where several sides are almost equally bright, the camera stays with the nearest one.
- The upper right corner shows the power now and the annual mean. The Sun marks the light that the panels receive, direct and reflected by Earth. The lightning bolt marks electric power. The percentage is the share of the annual peak and applies to both.
- **Panel view** in the lower left corner shows the direction of the Sun from the camera, and how a panel is turned. The rotation along the orbit is removed there for clarity. The scene keeps it. The pink rays show where all panels of the selected belts together send their deflected light on this date, at its real angle of 0° to 7° above the panel. The longer and brighter a ray, the more light goes there. Most of it goes in one direction, because this beam holds the orbits. The rest spreads around the whole circle, because each panel sends it along the edge of Earth as seen from its own place. A glow over the panel means that the light comes towards the camera. The lower line gives the temperature of panels in full sunlight in each belt on the selected date. Earth is closest to the Sun in early January, so panels are about 5 °C warmer then than in early July. The gear opens the panel properties. In Surface mode only the Sun is shown, with a note whether it is on the near or the far side. The colour bar at the bottom shows which temperature in °C each colour of the unlit side means. It runs from the lowest to the highest temperature that the selected belts have within the year. The low end is that of places in shade or, in Surface mode, almost edge-on to the Sun. With BELT alone and areas up to 241,000 km² no panel is ever in shade, so the bar covers only the few degrees between July and January. The scale is not even: equal distances are equal changes of colour.

What the scene shows:

- **The Sun** appears in the background when the camera looks towards it, at its true angular size of about half a degree. The glow around it is wider: it makes the Sun look at least as bright as its reflection in the panels. Earth and the orbits are drawn without perspective, so zooming does not move the Sun.
- **The sunlit side of the panels** is dark and glossy, like glass over solar cells. The Sun is reflected in them as in a mirror. To see it on BELT, start from **Sun view** and drag sideways by about 19°: a small bright disk slides along the belt, and the magnifier shows it made of single panels. In Surface mode the sheet is curved, so the reflection is a bright point. Turn the view to see a broader highlight follow the curve. Both the sheet and the rhombi can also reflect Earth. With BELT alone it is seen from few directions, with all belts from most. The less light the panels absorb, the stronger the reflection. In reality the belts would be darker and the reflected Sun much brighter. See [model.md](model.md#sunlit-side-and-deflected-light-in-the-scene).
- **Deflected light** shows as a pink flash when the camera looks along the panels: 0° to 7° above them, on the side of the Sun. From most sides the two ends of the belt flash. From the side to which the panels send their main beams, the whole belt does. **Side view** turns the camera there. A line at the top tells how many times as bright as Earth the flash is from this direction. It compares all panels with Earth lit by half, only in infrared light beyond 0.97 µm. In Surface mode the ends of the sheet flash too. The pink is a false colour, because this light is infrared. If the camera stays in place and the date changes, a flash comes and goes in about a week or two, as a distant observer would see it. The beams are drawn about ten times wider than they are, otherwise they would be hard to find. See [model.md](model.md#sunlit-side-and-deflected-light-in-the-scene).
- **The dark side of the panels** has a false colour that shows the temperature, from dark red to amber. At the default settings sunlit panels are at 38–55 °C, and most of the scale lies there, so a difference of one or two degrees is visible. Panels in shade are much darker. In Surface mode the side away from the Sun has the same colours. Parts that the Sun meets at a low angle are colder and darker.
- **Shadows** on Earth and on the panels show one moment and the central solar ray. Panels too small for the picture cast an even shadow with their average density. The power figures do not come from the picture. They include the whole solar disk and all overlaps.
- **Earth's rotation** is fixed, so that the shadow is easy to follow.
- Up to 100 km², continuous strips stand for the many small panels, and also for ribbons that are too narrow for the picture. Their brightness hardly depends on the gaps between the panels, so each belt stays visible. With the gaps the belt would be several times fainter in most places. The magnifier shows them one by one.
- One step of the date is one day, so satellites can seem to jump.

## Magnifier

Press **M** or the Magnifier button in the upper left corner and move the pointer over the belt. On a touch screen, drag. Every panel appears at its calculated position, size and orientation, with the orbits as circles. Magnification goes from 4× to 1200×. **Auto** matches it to the panel size, and the slider or scrolling sets a fixed value. The gaps between ribbons of one orbit are too narrow to be seen. The scale bar applies to lengths perpendicular to the line of sight. The magnifier passes over everything else in the scene, and what lies under it does not react to the mouse until you close it with **M** or **Esc**. Over its own controls it stays where it was, so you can adjust it there. The magnifier does not affect any calculation.

## Annual cycle

The graph is in the lower right corner of the scene, or below it in a narrow window. It has one point for each day from 1 January to 31 December. The button with two arrows stretches it across the scene.

- **Power**: electric power as a share of the annual peak.
- **Shading**: share of the panels' sunlight lost to Earth's shadow and to other panels. For BELT alone it is zero up to 241,000 km².

Click or drag to choose a date. After a click, the arrow keys move it by one day. Two points mark the maximum and the minimum, and a click moves exactly to them. If an extreme lasts for some time, its point marks the middle of that period.

## Orbital belts

All orbits are Sun-synchronous with an 18:00 LTAN (local time of the ascending node): they cross the equator northwards at 18:00 local mean solar time and follow the line between day and night.

- **Ribbons** shows flat rectangles in the plane of their orbit, with the long side towards the middle of Earth. They do not turn to the Sun, so they receive its light at an angle. **Rhombi** shows rhombic panels that always face the Sun. **Surface** turns each belt into a continuous opaque sheet, the geometric limit of the belt.
- **Ribbon area**: every ribbon is 17 m wide, and the area sets its length, from 0.17 km² or 10 km up to 10.6 km² or 623 km with the default properties. The last button and the end of the graph are the longest ribbon whose lower end stays out of the shadow of Earth all year. The page finds it again when the density, the deflected light or the absorptance changes: 12.2 km² at 100 g/m², 8.11 km² at 300 g/m² without deflected light. A chosen area above this limit gives way to it until it fits again. The largest ribbons with all four belts are about 5.6 km², and from 8.2 km² only B and D have room. The buttons choose five areas. The graph has about 130, in steps of 2% to 6%, and after a click on it or on a button the arrow keys go to the next one. The steps are fixed because the shade between the ribbons is calculated in advance for every area. The line of the graph falls wherever one orbit fewer fits. The length and the width stand next to the area. Hover over them to see the gap between neighbours on one orbit, which the page calculates from the density. The first button is the baseline design: the longest ribbon with ten orbits in the BELT. The page finds its length for the chosen density, deflected light and absorptance. At 300 g/m² it is 28.9 km, or 0.491 km² and 147 t, at 100 g/m² 26.9 km. If you choose another area, it stays when the density changes. The teeth of the curve appear where one orbit fewer fits, and with BELT alone no ribbon is ever in shade.
- **Panel area** in Rhombi mode: every panel is a rhombus with an acute angle of 50°. The buttons choose seven areas, the graph more between them, also with the arrow keys. 1 km² is the baseline design, with a side of 1.14 km. 241,000 km² is the largest area with which all of BELT stays without shade all year, and 11.75 million km² the largest whose edges stay 800 km above the ground.
- The graph shows the annual mean light that the selected belts receive, direct and reflected by Earth, for 229 panel areas. Electric power is this value times the efficiency. The power scale is logarithmic up to the power of 1 km² panels, and above it every doubling takes half the room of the one before. After a change of the panel properties a wheel turns for a few seconds until the new curve is ready. Click or drag to choose an area. Teal marks BELT designs without shading, amber designs with some shading. The line drops where one orbit or panel fewer fits.
- **Belt rows** give the annual mean light received. In Surface mode they show the altitude limits of the belt. In the other modes they show the orbits it really has with the chosen size: their number and altitudes, the number of panels and the average per orbit. Large numbers are shortened, and the tooltip gives them in full.
- **Panel properties** (the gear in Panel view): efficiency, absorptance, deflected light, emissivity, on-board use of electricity and density. Each has a slider with its range and a field for an exact value. Efficiency, absorptance and deflected light limit each other, so the ends of their sliders move. Density goes from 50 to 5,000 g/m². The orbits of BELT are checked from 100 g/m² up, see [model.md](model.md#accuracy). Hover over a row for its meaning. They open in Ribbons and Rhombi modes and, except density, also apply to Surface. Density, deflected light and absorptance change the number of orbits and panels in every belt. The new orbits appear about a second after the slider is released, and the graph follows. If a typed value is not possible, the nearest possible one is set.

## Mutual influence

These values are annual means and do not depend on the selected date.

- Each row acts on each column. The diagonal is the effect of a belt on itself.
- **Net** combines both effects, **Shading** and **Heating** show them separately. **PW** and **°C** switch between power and temperature.
- Red means warming, blue means cooling. The stronger the effect, the stronger the colour.
- **Total** is the effect of all rows together. For shading it can exceed the sum of the cells, because some light is blocked twice.
- Point at any cell to see heating, shading and net effect of that pair, and the share of sunlight it blocks. Point at a value in the Total row to see heating, shading and net effect in PW and °C. For Earth it also gives the share of blocked sunlight, W/m² of its surface and the approximate warming with its likely range.

## Earth imagery

The built-in maps have a resolution of about 20 km at the equator and work offline. With a connection, the magnifier and the enlarged scene load satellite imagery once the view rests: up to 10 m on the day side, with colours adjusted to the built-in map, and 500 m night lights on the night side.

The line at the bottom of the scene names the imagery in use, in the scene and in the magnifier.

- Day: Sentinel-2 cloudless 2016, [cloudless.eox.at](https://cloudless.eox.at) by EOX IT Services GmbH (contains modified Copernicus Sentinel data 2016), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/), colours modified.
- Night: Black Marble 2016 (VIIRS, Suomi NPP) by NASA, provided by [NASA's Global Imagery Browse Services (GIBS)](https://earthdata.nasa.gov/gibs), part of NASA's Earth Science Data and Information System (ESDIS).
- Built-in maps: from the three.js examples.

Licences are in [THIRD_PARTY.md](../THIRD_PARTY.md).
