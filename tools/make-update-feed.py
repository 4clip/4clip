#!/usr/bin/env python3
"""Monta o 4clip-update.json de uma release (docs/ATUALIZACOES.md).

Uso: tools/make-update-feed.py --version 0.1.3 --base-url <url da pasta da release> \
         [--notes-file notas.md] --out dist/4clip-update.json dist/4clip-*.dmg dist/4clip-*.zip ...

Cada pacote entra na chave do seu sistema pelo nome fixo do arquivo (BUILD.md). O feed sai sem
assinatura: quem assina é o tools/sign-update-feed.sh, sobre os bytes exatos deste arquivo.
"""
import argparse
import datetime
import hashlib
import json
import os
import re
import sys

PLATFORMS = {
    "4clip-macOS-arm64.dmg": "macos-arm64",
    "4clip-Windows-x64.zip": "windows-x64",
    "4clip-Linux-x86_64.AppImage": "linux-x86_64",
}
MAX_NOTES = 8000  # UpdateFeed::MaxNotesLength


def sha256(path):
    digest = hashlib.sha256()
    with open(path, "rb") as file:
        for chunk in iter(lambda: file.read(1 << 20), b""):
            digest.update(chunk)
    return digest.hexdigest()


def plain_notes(markdown):
    """Notas da release em texto simples: uma novidade por linha, sem links nem cabeçalhos."""
    lines = []
    for line in markdown.splitlines():
        line = line.strip()
        if not line or line.startswith("#") or line.startswith("**Full Changelog**"):
            continue
        line = re.sub(r"\[([^\]]*)\]\([^)]*\)", r"\1", line)  # [texto](link) -> texto
        line = re.sub(r"\s+by @\S+ in \S+$", "", line)          # "by @fulano in <PR>" do GitHub
        line = re.sub(r"^[-*]\s*", "", line)
        if line:
            lines.append(line)
    text = "\n".join(lines)
    return text[:MAX_NOTES]


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--version", required=True)
    parser.add_argument("--base-url", required=True)
    parser.add_argument("--notes-file")
    parser.add_argument("--out", required=True)
    parser.add_argument("packages", nargs="+")
    args = parser.parse_args()

    if not re.fullmatch(r"\d+(\.\d+){1,3}", args.version):
        sys.exit(f"versão inválida: {args.version}")
    notes = ""
    if args.notes_file:
        with open(args.notes_file, encoding="utf-8") as file:
            notes = plain_notes(file.read())

    packages = {}
    for path in args.packages:
        name = os.path.basename(path)
        if name not in PLATFORMS:
            sys.exit(f"pacote desconhecido: {name}")
        packages[PLATFORMS[name]] = {
            "name": name,
            "url": f"{args.base_url.rstrip('/')}/{name}",
            "size": os.path.getsize(path),
            "sha256": sha256(path),
        }

    feed = {
        "format": 1,
        "channel": "stable",
        "version": args.version,
        "publishedAt": datetime.datetime.now(datetime.timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ"),
        "notes": notes,
        "packages": packages,
    }
    with open(args.out, "w", encoding="utf-8") as file:
        json.dump(feed, file, ensure_ascii=False, indent=2)
        file.write("\n")


if __name__ == "__main__":
    main()
