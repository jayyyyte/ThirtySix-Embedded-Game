"""Create a local, importable CubeIDE project from the ARM CMake manifest."""
from pathlib import Path
from collections import defaultdict
import sys
import xml.etree.ElementTree as ET
import shutil

root = Path(__file__).resolve().parents[1]
build = root / "build"
manifest = Path(sys.argv[1]) if len(sys.argv) > 1 else build / "arm-Debug/cubeide.txt"
data = defaultdict(list)
for line in manifest.read_text(encoding="utf-8").splitlines():
    key, value = line.split("=", 1)
    data[key].append(value)

template = Path(data["template"][0])
dest = build / "cubeide/ThirtySix"
dest.mkdir(parents=True, exist_ok=True)
shutil.copyfile(data["linker"][0], dest / "STM32F429ZITX_FLASH.ld")
project = ET.parse(template / ".project").getroot()
project.find("name").text = "ThirtySix"
links = project.find("linkedResources")
links.clear()
files = [Path(s) for s in data["source"]]
files.extend(p for p in (root / "Firmware").rglob("*.h") if "Host" not in p.parts)
for path in files:
    if not path.is_file():
        raise FileNotFoundError(path)
    name = path.relative_to(root) if path.is_relative_to(root) else Path("Drivers") / path.name
    (dest / name.parent).mkdir(parents=True, exist_ok=True)
    link = ET.SubElement(links, "link")
    ET.SubElement(link, "name").text = name.as_posix()
    ET.SubElement(link, "type").text = "1"
    ET.SubElement(link, "locationURI").text = path.resolve().as_uri()

cproject = ET.parse(template / ".cproject").getroot()
settings = cproject.find("storageModule[@moduleId='org.eclipse.cdt.core.settings']")
for item in settings.findall("cconfiguration"):
    config = item.find(".//configuration")
    if not config.get("name").startswith("Discovery_"):
        settings.remove(item)
        continue
    mode = config.get("name").removeprefix("Discovery_")
    config.set("name", mode)
    item.find("storageModule").set("name", mode)
    config.find(".//builder").set("buildPath", "${workspace_loc:/ThirtySix}/" + mode)
    for obsolete in config.findall("fileInfo"):
        config.remove(obsolete)
    config.find(".//sourceEntries/entry").attrib.pop("excluding", None)
    for opt in config.findall(".//option"):
        cls = opt.get("superClass", "")
        if cls.endswith(".c.compiler.option.includepaths"):
            values = data["include"]
        elif cls.endswith(".c.compiler.option.definedsymbols"):
            values = data["define"] + (["DEBUG"] if mode == "Debug" else [])
        elif cls.endswith(".option.defaults"):
            opt.set("value", opt.get("value").replace("Discovery_", ""))
            continue
        else:
            continue
        opt[:] = []
        for value in values:
            ET.SubElement(opt, "listOptionValue", builtIn="false", value=value)
cproject.find(".//project").set("name", "ThirtySix")
cproject.find(".//project").set("id", "ThirtySix.null.125398624")
for filename, xml in [(".project", project), (".cproject", cproject)]:
    ET.indent(xml)
    prefix = '<?xml version="1.0" encoding="UTF-8"?>\n'
    if filename == ".cproject":
        prefix += '<?fileVersion 4.0.0?>\n'
    (dest / filename).write_text(prefix + ET.tostring(xml, encoding="unicode"), encoding="utf-8")
print(dest)
