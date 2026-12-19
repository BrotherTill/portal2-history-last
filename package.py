"""Produce a deterministic ZIP with exactly the two paths expected by the game."""
import hashlib
import pathlib
import zipfile

output = pathlib.Path("dist/history-last.zip")
with zipfile.ZipFile(output, "w") as archive:
    for source, target in [
        ("dist/historylast.dll", "historylast.dll"),
        ("portal2/addons/historylast.vdf", "portal2/addons/historylast.vdf"),
    ]:
        entry = zipfile.ZipInfo(target)
        entry.external_attr = 0o100644 << 16
        archive.writestr(entry, pathlib.Path(source).read_bytes())
checksum = hashlib.sha256(output.read_bytes()).hexdigest()
output.with_suffix(".zip.sha256").write_text(f"{checksum}  {output.name}\n")
print(f"{output}  SHA-256 {checksum}")
