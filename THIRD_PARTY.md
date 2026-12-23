# Third-party material

## Embedded in the simulator

The Earth maps `data/earth.jpg` and `data/night.png` are `earth_atmos_2048.jpg` and `earth_lights_2048.png` from the [three.js](https://github.com/mrdoob/three.js) examples, unchanged. They are also part of `ponfilenok-belt.html`.

```
The MIT License

Copyright © 2010-2026 three.js authors

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.
```

## Loaded from the internet

These images are not stored in this repository. The simulator requests them from the providers when it is online, and shows the credit in the scene.

- Day: [Sentinel-2 cloudless 2016](https://cloudless.eox.at) by EOX IT Services GmbH (contains modified Copernicus Sentinel data 2016), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). The simulator adjusts the colours.
- Night: Black Marble 2016 (VIIRS, Suomi NPP) by NASA, provided by [NASA's Global Imagery Browse Services (GIBS)](https://earthdata.nasa.gov/gibs), part of NASA's Earth Science Data and Information System (ESDIS).

## Used by the tests only

- [@napi-rs/canvas](https://github.com/Brooooooklyn/canvas), MIT. Installed by `npm install`.
