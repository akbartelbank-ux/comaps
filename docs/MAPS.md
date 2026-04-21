# Maps
## The maps_generator

Please refer to the maps_generator tool [instructions](../tools/python/maps_generator/README.md). 

## Publishing `countries.txt`

CoMaps supports updating map metadata independently of app releases 
by downloading a fresh `countries.txt` from the active map server. 
For official CDNs, we require an Ed25519 signature (`countries.txt.sig`) 
to verify integrity/authenticity.

### Files and paths

The app expects these two files at (`MIN_COMPAT_APP_V` defined in private.h, e.g., `2026.02.09`):

- `maps/<MIN_COMPAT_APP_V>/countries.txt`
- `maps/<MIN_COMPAT_APP_V>/countries.txt.sig` (raw 64-byte Ed25519 signature)

Map `.mwm` files are downloaded from versioned directories, e.g.:

- `maps/<MIN_COMPAT_APP_V>/260106/<region>.mwm`

So `/<MIN_COMPAT_APP_V>` contains both the metadata files + signature and map (MWM) files.

---

### 1) Generate a keypair

Generate an Ed25519 keypair:

```bash
openssl genpkey -algorithm Ed25519 -out countries_ed25519_sk.pem
openssl pkey -in countries_ed25519_sk.pem -pubout -out countries_ed25519_pk.pem
```

Store the private key securely. Only the 
public key is embedded in the app for official builds.

---

### 2) Extract the raw 32-byte public key (for embedding)

The app embeds the raw 32-byte Ed25519 public key. Extract it from 
the PEM public key as hex:

```bash
openssl pkey -pubin -in countries_ed25519_pk.pem -outform DER \
  | tail -c 32 | xxd -p -c 32
```

Take the resulting 32-byte hex string and put it in the [`private.h`](../private.h).

### 3) Sign countries.txt (every release)

Create a raw 64-byte signature file:

```bash
openssl pkeyutl -sign -inkey countries_ed25519_sk.pem -rawin \
  -in countries.txt -out countries.txt.sig
```

### 4) Verify locally

```bash
openssl pkeyutl -verify -pubin -inkey countries_ed25519_pk.pem -rawin \
  -in countries.txt -sigfile countries.txt.sig
```

### 5) Publish to the CDN

For a new map release (e.g., `260106`):

1. Upload MWMs to:
    * `maps/<MIN_COMPAT_APP_V>/260106/...`
2. Publish metadata + signature to:
   * `maps/<MIN_COMPAT_APP_V>/countries.txt`
   * `maps/<MIN_COMPAT_APP_V>/countries.txt.sig`

### Notes about custom servers

* There is no option to change the used pubkey, only official maps are supported, ATM. 
* A future enhancement may allow configuring a trusted public key for custom servers so custom maps will be possible.
