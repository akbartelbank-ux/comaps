# CoMaps Region GTFS Packager Tool

## Building and running
```bash
# CMake
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j
./build/comaps-transit-packager -v -d ../../../data -o ../../../data/transit
```

<details>
<summary>g++/clang++</summary>

```bash
# g++
g++ transit.cpp gtfs_export.cpp region_polygon.cpp -o transit-region-gtfs $(pkg-config --cflags --libs libzip libcurl) \ 
    && ./transit-region-gtfs -v -d ../../../data -o ../../../data/transit
# clang++
clang++ transit.cpp gtfs_export.cpp region_polygon.cpp -o transit-region-gtfs $(pkg-config --cflags --libs libzip libcurl) \ 
    && ./transit-region-gtfs -v -d ../../../data -o ../../../data/transit
```

</details>


* `-v` enables verbose logging.
* `-d` points to the CoMaps `data/` directory (used for `borders/*.poly` and `transit/regions/*.region`).
* `-o` sets the output directory for generated region packages.

> Note: Install the required dev packages first.

## Region file
Transit regions are defined in `.region` files that hold all information 
(excluding `.poly` definitions) needed to generate a single matching GTFS feed.

For example, `data/transit/regions/Canada_British Columbia_Islands.region`:
```
# Region -> CoMaps MWM region id
region_id=Canada_British Columbia_Islands
name=Vancouver Island Transit
data_version=251123

# Default Transitous (or mirror) API base for feeds in this region:
api_base=https://api.transitous.org/gtfs

# One feed per line; ID is the filename on the API
feed=ca-bc_Nanaimo-Transit.gtfs.zip
feed=ca-bc_Victoria-Transit.gtfs.zip
feed=ca-bc_Cowichan-Valley-Transit.gtfs.zip
feed=ca-bc_Campbell-River-Transit.gtfs.zip
feed=ca-bc_BC-Ferries.gtfs.zip
feed=ca-bc_Port-Alberni-Transit.gtfs.zip
```
