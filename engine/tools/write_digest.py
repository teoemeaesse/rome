import json
import sys

json_path = sys.argv[1]
digest = sys.argv[2]

with open(json_path, "r", encoding="utf-8") as f:
    data = json.load(f)

data["digest"] = digest

with open(json_path, "w", encoding="utf-8") as f:
    json.dump(data, f, indent=2)
    f.write("\n")
