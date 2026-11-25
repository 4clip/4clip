#!/usr/bin/env bash
# Assina o 4clip-update.json com a chave privada Ed25519 de atualização (docs/ATUALIZACOES.md) e
# grava <feed>.sig no formato que o 4clip lê (UpdateFeedSignature):
#     { "algorithm": "ed25519", "keyId": "<16 hex>", "signature": "<base64>" }
# Antes de assinar, confere que a chave pública correspondente está embutida no 4clip (o arquivo de
# chaves, src/update/UpdateKeys.cpp): assinar com uma chave que o app não conhece faria todos os
# 4clip instalados recusarem a atualização. Depois, confere a assinatura com a pública.
# Uso: tools/sign-update-feed.sh <4clip-update.json> <chave privada .pem> <UpdateKeys.cpp>
# Precisa do OpenSSL 3 (pkeyutl -rawin); $OPENSSL escolhe o executável.
set -euo pipefail

FEED=${1:?uso: sign-update-feed.sh <feed.json> <chave.pem> <UpdateKeys.cpp>}
KEY=${2:?uso: sign-update-feed.sh <feed.json> <chave.pem> <UpdateKeys.cpp>}
KEYS_FILE=${3:?uso: sign-update-feed.sh <feed.json> <chave.pem> <UpdateKeys.cpp>}
OPENSSL=${OPENSSL:-openssl}
WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT

sha256_hex() {
    if command -v sha256sum >/dev/null; then sha256sum "$1" | cut -c1-64; else shasum -a 256 "$1" | cut -c1-64; fi
}

# A pública crua (32 bytes) é o fim do DER SubjectPublicKeyInfo da Ed25519.
"$OPENSSL" pkey -in "$KEY" -pubout -out "$WORK/public.pem"
"$OPENSSL" pkey -pubin -in "$WORK/public.pem" -outform DER -out "$WORK/public.der"
tail -c 32 "$WORK/public.der" > "$WORK/public.raw"
PUBLIC_B64=$(base64 < "$WORK/public.raw" | tr -d '\n')
KEY_ID=$(sha256_hex "$WORK/public.raw" | cut -c1-16)

if ! grep -qF "\"$PUBLIC_B64\"" "$KEYS_FILE"; then
    echo "A chave pública $PUBLIC_B64 (id $KEY_ID) não está em $KEYS_FILE." >&2
    echo "Embuta-a no 4clip e publique essa versão antes de assinar com esta chave." >&2
    exit 1
fi

"$OPENSSL" pkeyutl -sign -inkey "$KEY" -rawin -in "$FEED" -out "$WORK/signature.bin"
"$OPENSSL" pkeyutl -verify -pubin -inkey "$WORK/public.pem" -rawin -in "$FEED" -sigfile "$WORK/signature.bin" >/dev/null
SIGNATURE_B64=$(base64 < "$WORK/signature.bin" | tr -d '\n')
printf '{\n    "algorithm": "ed25519",\n    "keyId": "%s",\n    "signature": "%s"\n}\n' "$KEY_ID" "$SIGNATURE_B64" > "$FEED.sig"
echo "Assinado com a chave $KEY_ID: $FEED.sig"
