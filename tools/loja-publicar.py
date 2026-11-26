#!/usr/bin/env python3
"""Publica um plugin na loja mínima do 4clip (docs/plugins/LOJA.md, "Loja mínima").

A loja é estática: o catálogo e as páginas dos plugins são arquivos JSON na pasta loja/ do
repositório do site (4clip/site), publicada em https://4clip.io/loja/ pelo deploy do site. O
Caddy do site entrega /loja/api/v1/catalog?platform=P como loja/api/v1/catalog/P.json e
/loja/api/v1/plugins/ID?platform=P como loja/api/v1/plugins/P/ID.json.

Uso:
  1. Monte e assine o pacote com a chave da loja (a privada fica fora do repositório):
       fourclip-plugin-pack <pasta do plugin> <saida.4clipplugin> \\
           --sign ~/4clip-loja-2026-11.key --key-id loja-2026-11
  2. Publique:
       tools/loja-publicar.py --site ~/Projects/4clip-site --info <loja.json> <saida.4clipplugin>
  3. Confira o diff do site, faça o commit e o push: o site publica sozinho em até um minuto.

<loja.json> tem os textos da loja, que não vêm do pacote: summary, description, category,
publisher ({name, site, verified}), icon, howTo, permissions ([{permission, reason}]),
screenshots, requirements, fourclipMin, notes (notas desta versão) e channel (padrão "stable").
Ícone e capturas são caminhos relativos à loja (ex.: "media/<id>/icon.png"), com os arquivos
colocados pela mão em loja/media/<id>/.
"""
import argparse
import datetime
import hashlib
import json
import os
import re
import shutil
import sys
import zipfile

STORE_KEY_ID = "loja-2026-11"
PLUGIN_ID = re.compile(r"^[a-z0-9]+(\.[a-z0-9-]+)+$")
VERSION = re.compile(r"^\d{1,6}\.\d{1,6}\.\d{1,6}$")


def fail(message):
    sys.exit(f"loja-publicar: {message}")


def read_package(path):
    """plugin.json e SIGNATURE de dentro do pacote (um zip)."""
    try:
        with zipfile.ZipFile(path) as package:
            manifest = json.loads(package.read("plugin.json"))
            signature = json.loads(package.read("SIGNATURE"))
    except KeyError as missing:
        fail(f"o pacote não tem {missing}: monte com fourclip-plugin-pack --sign")
    except (zipfile.BadZipFile, json.JSONDecodeError) as error:
        fail(f"pacote inválido: {error}")
    if signature.get("keyId") != STORE_KEY_ID or signature.get("algorithm") != "ed25519":
        fail(f"o pacote precisa estar assinado com a chave da loja ({STORE_KEY_ID})")
    if not PLUGIN_ID.match(manifest.get("id", "")) or not VERSION.match(manifest.get("version", "")):
        fail("id ou versão inválidos no plugin.json")
    if not manifest.get("platforms"):
        fail("o plugin.json não declara plataformas")
    return manifest, signature


def sha256(path):
    digest = hashlib.sha256()
    with open(path, "rb") as file:
        for chunk in iter(lambda: file.read(1 << 20), b""):
            digest.update(chunk)
    return digest.hexdigest()


def load_json(path, default):
    if not os.path.exists(path):
        return default
    with open(path, encoding="utf-8") as file:
        return json.load(file)


def write_json(path, data):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    temporary = path + ".tmp"
    with open(temporary, "w", encoding="utf-8") as file:
        json.dump(data, file, ensure_ascii=False, indent=2)
        file.write("\n")
    os.replace(temporary, path)


def release_for(manifest, signature, package_url, size, digest, now):
    return {
        "version": manifest["version"],
        "apiMin": manifest.get("apiMin"),
        "apiMax": manifest.get("apiMax"),
        "size": size,
        "sha256": digest,
        "url": package_url,
        "signature": signature["signature"],
        "releasedAt": now,
    }


def catalog_entry(manifest, info, release):
    return {
        "id": manifest["id"],
        "name": manifest["name"],
        "summary": info.get("summary", manifest.get("description", "")),
        "icon": info.get("icon", ""),
        "category": info.get("category", "utilidades"),
        "publisher": info.get("publisher", manifest.get("vendor", "")),
        "latest": release,
        "recalled": [],
    }


def details_for(manifest, info, release, previous, platforms, now):
    versions = [v for v in previous.get("versions", []) if v.get("version") != manifest["version"]]
    versions.insert(0, {"version": manifest["version"], "releasedAt": now,
                        "channel": info.get("channel", "stable"), "notes": info.get("notes", ""),
                        "recalled": False})
    details = {key: info[key] for key in ("description", "howTo", "permissions", "screenshots") if key in info}
    details.update({
        "id": manifest["id"],
        "name": manifest["name"],
        "summary": info.get("summary", manifest.get("description", "")),
        "icon": info.get("icon", ""),
        "category": info.get("category", "utilidades"),
        "publisher": info.get("publisher", manifest.get("vendor", "")),
        "compatibility": {"fourclipMin": info.get("fourclipMin", "0.2.2"), "platforms": platforms,
                          "requirements": info.get("requirements", [])},
        "versions": versions,
        "latest": release,
    })
    return details


def publish(site, package, info):
    manifest, signature = read_package(package)
    plugin_id, version = manifest["id"], manifest["version"]
    store = os.path.join(site, "loja")
    relative = f"files/{plugin_id}/{version}/{plugin_id}-{version}.4clipplugin"
    target = os.path.join(store, relative)
    if os.path.exists(target):
        fail(f"a versão {version} de {plugin_id} já foi publicada; suba a versão do plugin")
    os.makedirs(os.path.dirname(target), exist_ok=True)
    shutil.copyfile(package, target)

    now = datetime.datetime.now(datetime.timezone.utc).replace(microsecond=0).isoformat().replace("+00:00", "Z")
    release = release_for(manifest, signature, relative, os.path.getsize(target), sha256(target), now)
    platforms = sorted(manifest["platforms"])
    for platform in platforms:
        catalog_path = os.path.join(store, "api", "v1", "catalog", f"{platform}.json")
        catalog = load_json(catalog_path, {"plugins": []})
        plugins = [p for p in catalog["plugins"] if p.get("id") != plugin_id]
        plugins.append(catalog_entry(manifest, info, release))
        write_json(catalog_path, {"generatedAt": now, "plugins": sorted(plugins, key=lambda p: p["name"])})

        details_path = os.path.join(store, "api", "v1", "plugins", platform, f"{plugin_id}.json")
        previous = load_json(details_path, {})
        write_json(details_path, details_for(manifest, info, release, previous, platforms, now))
    print(f"{plugin_id} {version} publicado em {store} para {', '.join(platforms)}.")


def main():
    parser = argparse.ArgumentParser(description="Publica um plugin na loja mínima do 4clip.")
    parser.add_argument("--site", required=True, help="clone do repositório 4clip/site")
    parser.add_argument("--info", required=True, help="loja.json com os textos da loja")
    parser.add_argument("package", help=".4clipplugin assinado com a chave da loja")
    args = parser.parse_args()
    if not os.path.isdir(os.path.join(args.site, "loja")):
        fail(f"{args.site} não tem a pasta loja/")
    publish(args.site, args.package, load_json(args.info, None) or fail("loja.json vazio ou ausente"))


if __name__ == "__main__":
    main()
