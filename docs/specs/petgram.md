# PetGram — Community Gallery for M5PetStick Pets (Parked)

Status: **Spec only (parked in `## Later`).**

## What for
A lightweight, Instagram-style public gallery where M5PetStick owners can share their pet's 240x135 pixel photos, postcards, and milestones — without needing a real Instagram business account.

## Rules
- **Opt-in only**: off by default on every Hub. Nothing leaves home unless the owner clicks Share (or enables per-pet auto-share).
- **Privacy first**: every caption passes through the existing `social::sanitize()` filter (strips owner name, home town, address, Wi-Fi, work words, emails, IPs, URLs, times, and Claude references).
- **Pixel-art native**: 240x135 PNGs (~8 KB each), rendered crisp (`image-rendering: pixelated`) in the same Day Island / Starry Night theme.
- **Zero guilt, zero ads**: likes/stars only, no algorithmic feed, no comments or DMs in v1.

## Hosting Options

| Option | How it works | Pros | Trade-offs |
|---|---|---|---|
| **A. GitHub Pages + Actions** | Hub exports a signed JSON + PNG bundle or opens a GitHub Issue/PR; a GitHub Action validates PNG dimensions (240x135, <= 32 KB) and rebuilds the static gallery on GitHub Pages | $0 hosting, built-in moderation via PR/Issue approval, GitHub accounts stop spam | 1–2 min publish delay, requires GitHub token to post |
| **B. Cloudflare Workers + R2 + Pages** *(Recommended when built)* | Hub sends `POST /share` with PNG + sanitized caption; Worker verifies size/PNG header, stores in R2 (10 GB free ≈ 1M+ pet photos), and serves a live feed + simple mod queue | Instant one-click publish from any Hub, no GitHub account needed, free at hobby scale | Needs a Cloudflare account and a small Worker (~150 LOC) |

## Hub Integration (when unparked)
- One new toggle in each home's **World** tab (`/h/<slug>?tab=social`): `PetGram: off | ask | auto`.
- One-click **Share to PetGram** button on each photo in `/p/<slug>/pics` and `/p/<slug>/life`.
- Public gallery shows pet name, species/stage badge, photo, sanitized caption, and date — never IP, owner name, or local Hub URL.

## Done when
- PG1: Uploading a non-240x135 or >32 KB file is rejected.
- PG2: Planted owner secrets in captions are stripped before upload (`social::sanitize`).
- PG3: One click from the Hub publishes a photo and it appears in the public feed.
