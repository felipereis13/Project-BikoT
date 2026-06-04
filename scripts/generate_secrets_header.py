from pathlib import Path
from typing import Any, Callable, cast


def carregar_env_platformio():
    scons_import = cast(Callable[[str], None] | None, globals().get("Import"))

    if scons_import is None:
        raise RuntimeError("Este script deve ser executado pelo PlatformIO/SCons.")

    scons_import("env")

    platformio_env = globals().get("env")
    if platformio_env is None:
        raise RuntimeError("Ambiente do PlatformIO nao encontrado.")

    return cast(Any, platformio_env)


pio_env = carregar_env_platformio()

PROJECT_DIR = Path(pio_env.subst("$PROJECT_DIR"))
ENV_FILE = PROJECT_DIR / ".env"
HEADER_FILE = PROJECT_DIR / "include" / "secrets.h"
REQUIRED_KEYS = ("WIFI_SSID", "WIFI_PASSWORD", "API_BASE_URL", "API_KEY")


def parse_env_line(line):
    line = line.strip()
    if not line or line.startswith("#") or "=" not in line:
        return None

    key, value = line.split("=", 1)
    key = key.strip()
    value = value.strip()

    if len(value) >= 2 and value[0] == value[-1] and value[0] in ("'", '"'):
        value = value[1:-1]

    return key, value


def load_env_file(path):
    values = {}

    if not path.exists():
        raise RuntimeError("Arquivo .env nao encontrado na raiz do projeto.")

    for line in path.read_text(encoding="utf-8").splitlines():
        parsed = parse_env_line(line)
        if parsed:
            key, value = parsed
            values[key] = value

    missing = [key for key in REQUIRED_KEYS if not values.get(key)]
    if missing:
        raise RuntimeError("Variaveis ausentes no .env: " + ", ".join(missing))

    return values


def cpp_string(value):
    return value.replace("\\", "\\\\").replace('"', '\\"')


config = load_env_file(ENV_FILE)
content = """#pragma once

// Gerado automaticamente por scripts/generate_secrets_header.py.
// Nao versionar este arquivo.
const char* WIFI_SSID = "{wifi_ssid}";
const char* WIFI_PASSWORD = "{wifi_password}";
const char* API_BASE_URL = "{api_base_url}";
const char* API_KEY = "{api_key}";
""".format(
    wifi_ssid=cpp_string(config["WIFI_SSID"]),
    wifi_password=cpp_string(config["WIFI_PASSWORD"]),
    api_base_url=cpp_string(config["API_BASE_URL"]),
    api_key=cpp_string(config["API_KEY"]),
)

HEADER_FILE.parent.mkdir(parents=True, exist_ok=True)

if not HEADER_FILE.exists() or HEADER_FILE.read_text(encoding="utf-8") != content:
    HEADER_FILE.write_text(content, encoding="utf-8")
