# CoMaps Region GTFS Packager Tool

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
