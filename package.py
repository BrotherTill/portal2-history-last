# SPDX-License-Identifier: GPL-3.0-only
"""Bundle install files and a self-contained, rebuildable GPL source tree."""
import hashlib
import pathlib
import zipfile

output = pathlib.Path("dist/history-last.zip")
with zipfile.ZipFile(output, "w") as archive:
    sources = [
        "LICENSE", "README.md", "build", "check.cpp", "check.py", "layout.hpp",
        "order.hpp", "package.py", "plugin.cpp", "runtime.hpp", "smoke", "smoke.cpp",
        "test.cpp", "portal2/addons/historylast.vdf",
    ]
    for source, target in [
        ("dist/historylast.dll", "historylast.dll"),
        ("portal2/addons/historylast.vdf", "portal2/addons/historylast.vdf"),
    ] + [(path, "History-Last-source/" + path) for path in sources]:
        entry = zipfile.ZipInfo(target)
        entry.external_attr = (0o100755 if source in ("build", "smoke") else 0o100644) << 16
        archive.writestr(entry, pathlib.Path(source).read_bytes())
checksum = hashlib.sha256(output.read_bytes()).hexdigest()
output.with_suffix(".zip.sha256").write_text(f"{checksum}  {output.name}\n")
print(f"{output}  SHA-256 {checksum}")
