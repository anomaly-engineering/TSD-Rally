# Imported textures remember the full path of their picture, with the name of the Windows user in it. Run this after import.py and before a commit:
# it puts letters x of the same length in its place.
import glob, os

name = os.path.basename(os.path.expanduser("~")); root = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "Content", "Rally", "Roadside"); n = 0
for f in glob.glob(os.path.join(root, "*.uasset")):
    b = open(f, "rb").read(); c = b
    for code in ("ascii", "utf-16-le"):
        for slash in "/\\":
            c = c.replace(("Users" + slash + name + slash).encode(code), ("Users" + slash + "x" * len(name) + slash).encode(code))
    if c != b:
        open(f, "wb").write(c); n += 1
print(n, "files cleaned")
