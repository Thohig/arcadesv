# Den gemensamma servern

Tre spel delar en server hos Hetzner: **Midsommarnattens tjuv** (arcadesv), **Kille** och
**Ormtornet**. Servern beskrivs i serverns eget repo, **`thohig-server-hetzner`** (privat), i
`docs/gemensam-server.md`. Där står också `cloud-init.yaml`, hela Caddyfile, portlistan och de
gemensamma reglerna.

**Gränsen:** serverrepot äger Ubuntu-grunden, Node, Caddy med alla vägar, `ufw` och portlistan.
Midsommarnattens tjuv äger bara sin tjänst, sitt utläggningsskript och sin kod: `tools/relay/server/` och `tools/relay/relay.mjs`.

- **Caddy rörs aldrig härifrån.** Behövs en ny väg eller en ny port ändras det i serverrepot, och
  Caddy laddas om därifrån när ingen spelar.
- **Utläggningen** fungerar som förut: en timer på servern hämtar en ny `relay.mjs` från GitHub varje timme och byter när ingen spelar, eller när den nya versionen har väntat ett dygn.
- **Byggs servern om** sätts grunden upp från serverrepot först, och spelet installeras sedan med
  `sh tools/relay/server/installera.sh` som root.

Läget 2026-12-14.
