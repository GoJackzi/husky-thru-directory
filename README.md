# husky-directory 🐺

An on-chain wallet profile directory on the [Thru](https://thru.org) Betanet:
anyone registers one profile linking their wallet to a display name, X handle
and GitHub username, stored on-chain in a single index account, plus a
dependency-free static web page that lists and searches profiles live.

**Live frontend: https://gojackzi.github.io/husky-thru-directory/**

## Deployed on Betanet

- Program: `ta9hESbv4K6K7IC7dv1ulklRcmCJR--WW1Z9IsTRl7GJ48`
  ([explorer](https://scan.thru.org/address/ta9hESbv4K6K7IC7dv1ulklRcmCJR--WW1Z9IsTRl7GJ48?network=betanet))
- ABI account: `tafW1WO9Yi8tjrAS82-VXopbrlbXCNmgvD0OeOo9zjUiH0` (revision 0)
- Index account: `taNl4QUVv9vuhS30TRNLXIHWXRkZWdUtFvilLcKA8XOOCw`
  ([explorer](https://scan.thru.org/address/taNl4QUVv9vuhS30TRNLXIHWXRkZWdUtFvilLcKA8XOOCw?network=betanet))
- Deployer / first profile: `tagxZM0C0t4Ta4wr3H7bUM11FU7VUi2CBlltWm2uRxJ17U`
  (husky · X @tardhus · GitHub GoJackzi)

Deploy tx: `tssz4Vr8oaX34reLJ6I9D8Kxo3O9aeoWZKh7fWknw4P4NZAwPY96QBIqNYn88iZZsjsBSNGsSLCYaxiuudI7WvBh0I`
· First register tx: `tseZEFeC79hM-9BvqPr5XlPIN-yFlJRAsNoJZEq_xWe9XBilvGuSpWkrvlqJfy_5LpbS2LB0rmjgjoqkthUzpyCyEA`

## Register your profile

**In the browser:** open the live frontend, tap **Connect wallet**, fill in
your name / X / GitHub, tap **Register with wallet**, and approve in Thru's
wallet popup (Thru's own sheet overlay). Signing uses the official
`@thru/wallet@0.5.6` BrowserSDK, loaded as a single bundled file
(`esm.sh/@thru/wallet@0.5.6?bundle`) and preloaded on page open, with Thru's
hosted wallet iframe (`https://app.tid.sh/embedded`). Note: the browser
wallet creates its own passkey account, separate from any CLI wallet. This
page never sees keys or passkeys, has no backend, and stores nothing.

**Via CLI:** you need the [Thru CLI](https://thru.org/docs) and a Betanet
key funded with test THRU from the
[Developers faucet](https://dev.thru.org/faucet). The web page also
generates this command for your profile; by hand:

```bash
# instruction = 01000000 0200 <name-len> <x-len> <github-len> <name><x><github>
thru txn execute --fee 0 --compute-units 200000 --state-units 100 --memory-units 100 \
  --fee-payer <your-key> \
  --readwrite-accounts taNl4QUVv9vuhS30TRNLXIHWXRkZWdUtFvilLcKA8XOOCw \
  ta9hESbv4K6K7IC7dv1ulklRcmCJR--WW1Z9IsTRl7GJ48 <instruction-hex>
```

Note: `txn execute` needs explicit resource units — the 0 defaults fail in
the VM. Your fee-payer pubkey is the profile owner: registering again from
the same wallet updates your record; nobody can edit anyone else's.

## Program

| Type | Name | Args |
| --- | --- | --- |
| 0 | create_index | `account_index: u16`, `seed: [u8; 32]`, `proof_size: u32`, `proof: [u8]` |
| 1 | register | `account_index: u16`, `name_len/x_len/github_len: u8`, then the three field byte strings |

Field rules (enforced on-chain): display name 1–32 printable ASCII; X handle
0–24 of `[A-Za-z0-9_]`; GitHub username 0–40 of `[A-Za-z0-9-]`, not starting
or ending with a hyphen.

Index account (4,233 bytes): `account_type` (1), `profile_count` (u64),
`creator_pubkey` (32), then 32 profile records of 131 bytes each:
`owner_pubkey` (32), `name_len` + name (32, zero-padded), `x_len` + X handle
(24), `github_len` + GitHub username (40). Full layout in
`program/directory.abi.yaml`. Each register emits an event with the new
`profile_count` (u64 LE).

### Build

Prerequisites: Thru CLI, C SDK at `~/.thru/sdk/c/`, toolchain at
`~/.thru/sdk/toolchain/`.

```bash
thru dev toolchain install
thru dev sdk install c
cd program
thru abi analyze --files directory.abi.yaml   # validate the ABI
make -j   # -> build/thruvm/bin/husky_directory_c.bin
```

### Deploy your own

```bash
cd program
thru program create <your-seed> ./build/thruvm/bin/husky_directory_c.bin \
  --abi directory.abi.yaml --fee-payer <your-key>

thru program derive-address <program> husky_directory_main
thru program seed-to-hex husky_directory_main
thru txn make-state-proof creating <index-account>
# create instruction = 00000000 0200 <seed-hex-32> <proof-size-le-u32> <proof-hex>
thru txn execute --fee 0 --compute-units 200000 --state-units 100 --memory-units 100 \
  --fee-payer <your-key> --readwrite-accounts <index-account> <program> <instruction-hex>
```

## Web app

`web/` is a static site — no build step, no dependencies. Serve it anywhere:

```bash
cd web && python3 -m http.server 8000   # then open http://localhost:8000
```

It reads Betanet directly from the browser over gRPC-web
(`QueryService/GetHeight` and `GetAccount`); `web/thru.js` hand-encodes those
calls and decodes the index account. Thru addresses are `ta` +
base64url(pubkey ‖ checksum), checksum = sum of pubkey bytes mod 256.

Verify the live reads headlessly (same code path as the page):

```bash
node tools/verify-live.mjs
```

## Layout

```
program/   C program (examples/husky_directory.c/.h), ABI yaml, makefiles
web/       index.html + styles.css + thru.js (gRPC-web read client) + wallet.js (@thru/wallet signing)
tools/     verify-live.mjs headless live-data check
```

Based on the official Thru C SDK counter quickstart. Betanet is a test
network — tokens have no value.

## License

MIT — see [LICENSE](LICENSE).
