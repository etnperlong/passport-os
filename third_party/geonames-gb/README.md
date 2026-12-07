# UK city directory

Source: [GeoNames](https://www.geonames.org/) `cities15000.zip`
(<https://download.geonames.org/export/dump/cities15000.zip>), retrieved
2026-12-07. `GB_cities15000.txt` keeps the original tab-separated rows whose
country code is `GB` (populated places with at least 15,000 inhabitants), unchanged.

GeoNames data is licensed under the Creative Commons Attribution 4.0 License
(<https://creativecommons.org/licenses/by/4.0/>). Attribution: GeoNames
(www.geonames.org).

`tools/generate_city_catalog.py` builds the phone city picker from it: ASCII
names, coordinates rounded to four decimals, regions from admin1 (England,
Scotland, Wales, Northern Ireland), largest places first, one entry per name and
region, and `London` as the radio city for Greater London places. It is a
weather-location list, not an administrative register; the phone page still
accepts a custom place name and coordinates.

Regenerate with `python3 tools/generate_city_catalog.py`; `--check` verifies the
checked-in JSON and deterministic gzip.
