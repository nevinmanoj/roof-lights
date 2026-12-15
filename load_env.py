Import("env")
import os

# Loads WIFI_SSID / WIFI_PASSWORD (required) and the Sinric Pro keys and
# device IDs (optional: empty = AC/fan Alexa control disabled) from .env
# (gitignored) and injects them
# as string CPPDEFINES directly, since ${sysenv.*} in platformio.ini is
# resolved before this script runs and would always see them as unset.
env_path = os.path.join(env.get("PROJECT_DIR"), ".env")
config = {}

if os.path.isfile(env_path):
    with open(env_path) as f:
        for line in f:
            line = line.strip()
            if not line or line.startswith("#") or "=" not in line:
                continue
            key, _, value = line.partition("=")
            config[key.strip()] = value.strip().strip('"').strip("'")

REQUIRED = ("WIFI_SSID", "WIFI_PASSWORD")
OPTIONAL = ("SINRIC_APP_KEY", "SINRIC_APP_SECRET", "SINRIC_AC_ID", "SINRIC_FAN_ID")

for name in REQUIRED + OPTIONAL:
    value = config.get(name, os.environ.get(name, ""))
    if not value and name in REQUIRED:
        print("WARNING: %s is not set in .env" % name)
    # Windows argv parsing strips bare double quotes, so escape them to
    # survive as literal quote characters in the resulting macro text.
    env.Append(CPPDEFINES=[(name, '\\"%s\\"' % value)])
