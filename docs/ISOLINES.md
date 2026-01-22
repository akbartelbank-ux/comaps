# ISOLINES generation

## Understanding SRTM data
This refers to "elevation data" : files containing the altitude of many points on earth

People  may use different names for this:
- DEM  data ( digital elevation model )
- DTM  data ( digital terrain model )

SRTM  (Shuttle Radar Topography Mission) is just a provider for such data

The standard format is .hgt files, which contain elevation data for points in a square having a one degree longitude width, and one degree latitude width. Values are 16 bits integers

A file named  N41E003.hgt means that the botton-left corner of the square is latitude N41 and longitude E3

Two levels of precision exist:
- srtm1/dem1/dtm1:  1 arc-second precision : each file contains 3601*3601 values  
- srtm1/dem1/dtm1:  3 arc-second precision : each file contains 1201*1201 values  

There are different providers for .hgt files.  ( often coming from other sources than the original SRTM ) .  Examples for Europe :
- [viewfinderpanorama](https://viewfinderpanoramas.org/Coverage%20map%20viewfinderpanoramas_org1.htm)  Note: this url is not obvious to find from the root of the web site
- [sonny](https://sonny.4lima.de/)

Note:  some areas in Eastern Europe have only 3 arc-seconds precision files

## Generation


### Step1: Download .hgt files

Create a directory like `../SRTM` to store the downloaded files

Find out the areas needed to cover the country you want to generate. Download and uncompress files, so that  the directory contains .hgt files 

Caution! If you do not  get 1 arc-second precision .hgt files, the topography_generator tool main complain with "bad file size" error...

### Step2: Generate isolines

Fron the root of the repository:

Create a directory like `../isolines` to contain the isolines which will be generated 

Create a subdirectory like `../isolines/tmp`   to contain intermediate results

Inside directory `data/conf/isolines/` , create 2 files `mycountries.json`  and `myprofiles.json`  from `countries-to-generate.json` and `isolines-profiles.json` 
- `mycountries.json` : keep only the countries/regions you want
- `myprofiles.json` :  if you want to generate 10m isolines, instead of 20m isolines, modify the value `alitudesStep` inside profile named `high`

Go to comaps directory, and launch generation

```
../omim-build-release/topography_generator_tool  --profiles_path=data/conf/isolines/myprofiles.json  --countries_to_generate_path=data/conf/isolines/mycountries.json --tiles_isolines_out_dir=../isolines/tmp/ --countries_isolines_out_dir=../isolines/    --data_dir=data/ --srtm_path=../SRTM/  --threads=96 

```

Note:  while bug  #3198 is not fixed,  10m isolines are generated without label
