# Den gemensamma servern

Tre spel delar en server hos Hetzner: **Midsommarnattens tjuv** (arcadesv), **Kille** och
**Ormtornet**. Servern beskrivs i serverns eget repo, **`thohig-server-hetzner`** (privat), i
`docs/gemensam-server.md`. Där står också `cloud-init.yaml`, hela Caddyfile, portlistan och de
gemensamma reglerna.

**Gränsen:** serverrepot äger Ubuntu-grunden, Node, Caddy med alla vägar, `ufw`, portlistan och
trafikvakten för hela servern.
Midsommarnattens tjuv äger bara sin tjänst, sitt utläggningsskript och sin kod: `tools/relay/server/` och `tools/relay/relay.mjs`.

- **Tjänsten följer de gemensamma reglerna**, bland annat en minnesgräns, en processorgräns
  (`CPUQuota`) och `IPAccounting=yes`, så att trafikvakten i serverrepot ser spelets trafik och kan
  stoppa just det spelet om servern skickar för mycket.
- **Caddy rörs aldrig härifrån.** Behövs en ny väg eller en ny port ändras det i serverrepot, och
  Caddy laddas om därifrån när ingen spelar.
- **Utläggningen** fungerar som förut: en timer på servern hämtar en ny `relay.mjs` från GitHub varje timme och byter när ingen spelar, eller när den nya versionen har väntat ett dygn. Ingen spelar när `/health` visar både `connections` 0 och `held` 0: ett spel som reläet håller åt någon som tappat förbindelsen räknas som spel, också när båda har tappat den och ingen anslutning finns kvar. Reläet släpper ett sådant spel efter en minut, så det skjuter bara upp bytet till nästa timme. Svarar reläet inte på `/health` (nere eller hängt) byts det på en gång.
- **Byggs servern om** sätts grunden upp från serverrepot först, och spelet installeras sedan med
  `sh tools/relay/server/installera.sh` som root.

Läget 2026-12-14, efter att trafikvakten flyttade till serverrepot.
