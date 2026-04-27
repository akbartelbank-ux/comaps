# Reviews

This file documents how place reviews are handled in CoMaps. It contains both the ops instructions as well as pointers
to the relevant parts of codebase. If you're primarily interested in generating MWM files with reviews, see
the [Operation](#operation) section. If you'd like to make changes to where the reviews are sourced, how they are stored
or displayed, head to [Development](#development).

## Operation

TODO: overview of the reviews pipeline

TODO: describe how to set up a map generator pipeline

## Development

The code to support reviews is split into three categories:

1. the review library with shared functionality;
2. the map generator stage;
3. the app code that reads and displays the reviews.

### The Library

The library resides in `libs/reviews` and contains:

* the logical model of reviews;
* the serialisation/deserialisation logic.

To test the library run in the root of the project:

```shell
tools/unix/build_omim.sh -d reviews_tests && \
  pushd ../omim-build-debug && \
  ./reviews_tests; \
  popd
```

### Map Generator

The generator processes a single region MWM file at the time. It parses the reviews JSON file, identifies the reviews
which correspond to features in the current region and uses the library to write a `reviews` section to the MWM file.

To test the generation run in the root of the project:

```shell
tools/unix/build_omim.sh -d generator_tests && \
  pushd ../omim-build-debug && \
  ./generator_tests --filter="Reviews"; \
  popd
```

### Apps

#### Common

The review information is stored as a part of `place_page::Info` object.

#### Android

TODO

#### iOS

TODO

#### Qt

The review summaries are displayed in `PlacePageDialogUser` and `PlacePageDialogDeveloper`. They use a custom
`qt::StarRatingWidget` to render the star rating.

### Manual End-to-End Testing

1. prepare a reviews file (TODO: how)
2. build the generator
    ```shell
    tools/unix/build_omim.sh -d generator_tool mwm_diff_tool
    ```
3. configure the generator (TODO: how)
4. run the generator
    ```shell
    cd tools/python
    source .venv/bin/activate
    python3 -m maps_generator \
      --countries="Poland_Masovian Voivodeship" \
      --skip="Coastline,CitiesIdsWorld,RoutingWorld,Ugc,Popularity,PopularityWorld,Srtm,IsolinesInfo,Descriptions,Routing,RoutingTransit,MwmDiffs" \
    ```
5. build the desktop app
   ```shell
   tools/unix/build_omim.sh -d desktop
   ```

When we are iterating on the MWM generator code changes, it is useful to be able to rerun just the reviews stage of the
generator. This can be done using the python tool:

```shell
    python3 -m maps_generator \
      --countries="Poland_Masovian Voivodeship" \
      --skip="Coastline,CitiesIdsWorld,RoutingWorld,Ugc,Popularity,PopularityWorld,Srtm,IsolinesInfo,Descriptions,Routing,RoutingTransit,MwmDiffs" \
      --continue
      --from_stage=Reviews
```

Alternatively, the `generator_tool` can be run directly to just process the reviews data (set the `BASE` and `TS`
variables as appropriate for your system and maps build):

```shell
cd ../omim-build-debug
BASE='/home/me/Projects/OSS/comaps/'
TS='2026_04_17__14_03_23'
MAPS_BUILD="$BASE/maps_build/$TS/"
./generator_tool \
  --threads_count=1 \
  --data_path=$MAPS_BUILD/intermediate_data \
  --intermediate_data_path=$MAPS_BUILD/intermediate_data \
  --cache_path=$MAPS_BUILD/intermediate_data \
  --osm_file_type=o5m \
  --osm_file_name=$MAPS_BUILD/planet.o5m \
  --node_storage=map \
  --user_resource_path=$BASE/comaps/data \
  --cities_boundaries_data=$MAPS_BUILD/intermediate_data/cities_boundaries.bin \
  --generate_features=true \
  --addresses_path= \
  --generate_packed_borders=true
```

This is more direct, but also more sensitive to changes in the `generator_tool` command line interface, so if you
struggle to get that to work using the python `maps_generator` tool is a safer option.