#!/bin/sh
# Ställer in reläet för Midsommarnattens tjuv på den gemensamma servern. Körs som root, och går
# att köra igen:
#
#   sh installera.sh
#
# Filerna msnt-relay.service, msnt-relay-update och msnt-relay-update.service/.timer ska ligga i
# samma mapp som skriptet. Servern ska redan vara uppsatt med cloud-init.yaml från serverrepot
# (Node, Caddy med vägarna /net, /health och /mac*, och ufw med port 8661 öppen). Skriptet rör
# inte Caddy eller ufw. Själva reläet (relay.mjs) hämtas från GitHub, nu och sedan varje timme.
# Den gemensamma servern: docs/gemensam-server.md.
set -eu
cd "$(dirname "$0")"

[ "$(id -u)" -eq 0 ] || { echo "Kör som root." >&2; exit 1; }
command -v node > /dev/null || { echo "Node saknas." >&2; exit 1; }
command -v curl > /dev/null || { echo "curl saknas." >&2; exit 1; }

# 1. Tjänsten och uppdateringen med sin timer.
install -m 644 msnt-relay.service /etc/systemd/system/msnt-relay.service
install -m 755 msnt-relay-update /usr/local/bin/msnt-relay-update
install -m 644 msnt-relay-update.service /etc/systemd/system/msnt-relay-update.service
install -m 644 msnt-relay-update.timer /etc/systemd/system/msnt-relay-update.timer
systemctl daemon-reload

# 2. Hämta reläet. Är det redan på plats och någon spelar byts det inte nu, utan av timern
#    senare, som vanligt.
/usr/local/bin/msnt-relay-update || echo "Kunde inte hämta reläet nu; timern försöker igen." >&2

# 3. Starta. En tjänst som redan körs startas inte om.
systemctl enable --now msnt-relay > /dev/null
systemctl enable --now msnt-relay-update.timer > /dev/null

# Caddy har vägarna sedan servern sattes upp, så ingen omladdning behövs.
if curl -fsS -m 3 "${CADDY_ADMIN:-http://127.0.0.1:2019}/config/" 2> /dev/null | grep -q '127.0.0.1:8660'; then
  echo "Caddy skickar /net, /health och /mac till reläet."
else
  echo "Obs: Caddy skickar inte vägarna till reläet. Se caddy/ i serverrepot." >&2
fi
echo "Klart. Webben: wss://<namn>/net. Macen: port 8661."
