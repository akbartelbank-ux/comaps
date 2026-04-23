# Reviews

## Operation

TODO: describe how to set up a map generator pipeline

## Development

The code to support reviews is split into three categories:

1. the review library with shared functionality;
2. the map generator stage;
3. the app code that reads and displays the reviews.

### The library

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

TODO

