#!/bin/bash
# the firmware itself, compiled and linked for the FM-1 (fm1/build.py checks it): how much of the storage and the memory it takes
cd "$(dirname "$0")/.." || exit 1
python3 fm1/build.py > build/fm1.log 2>&1 || { cat build/fm1.log; exit 1; }
python3 -c "import json; i = json.load(open(\"build/fm1/info.json\")); print(json.dumps({\"flash\": i[\"flash\"], \"ram\": i[\"ram\"], \"note\": \"the firmware as it is installed, linked: %s, %s\" % (i[\"package\"], i[\"identity\"])}))"
