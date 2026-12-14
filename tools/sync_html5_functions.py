"""Copies the function list of GMAsio.ext (written by extgen) into the GMAsio_html5.js file entry of GMAsio.yy.

Run it after every extgen run (python tools/sync_html5_functions.py). The JS file gets the same functions as the
native library, as kind 5 (JavaScript) with externalName = name, and the native file stays off HTML5
(copyToTargets -33: every target but HTML5). It also lists functions GMAsio_html5.js does not define yet.
"""
import json
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
EXT = ROOT / "source/GMAsio_gml/extensions/GMAsio"
YY = EXT / "GMAsio.yy"
JS = EXT / "GMAsio_html5.js"
HTML5 = 32


def main():
    d = json.loads(re.sub(r",(\s*[}\]])", r"\1", YY.read_text(encoding="utf-8")))
    native = next(f for f in d["files"] if f["filename"] == "GMAsio.ext")
    native["copyToTargets"] = -1 & ~HTML5
    native["ProxyFiles"] = [p for p in native["ProxyFiles"] if not p["name"].endswith(".js")]
    web = next((f for f in d["files"] if f["filename"] == "GMAsio_html5.js"), None)
    if web is None:
        web = json.loads(json.dumps(native))
        web.update({"filename": "GMAsio_html5.js", "%Name": "", "kind": 5, "ProxyFiles": []})
        d["files"].append(web)
    web["copyToTargets"] = HTML5
    web["final"] = native["final"]
    web["functions"] = []
    for f in native["functions"]:
        g = dict(f)
        g["kind"] = 5
        g["externalName"] = f["name"]
        web["functions"].append(g)
    d["copyToTargets"] = -1
    YY.write_text(json.dumps(d, indent=2, ensure_ascii=False) + "\n", encoding="utf-8", newline="")
    js = JS.read_text(encoding="utf-8")
    missing = [f["name"] for f in native["functions"] if not re.search(r"\bfunction " + re.escape(f["name"]) + r"\(", js)]
    print(f"{len(web['functions'])} functions copied to GMAsio_html5.js")
    if missing:
        print("GMAsio_html5.js does not define: " + ", ".join(missing))
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
