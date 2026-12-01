"""Compile a SmartDeck board with Arduino-ESP32 2.0.17, then install its verified output."""
import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
ARDUINO = ROOT / "JC8048W550" / "Arduino"
FW = ROOT / "desktop" / "assets" / "firmware"
S3 = "esp32:esp32:esp32s3:FlashSize=16M,PartitionScheme=huge_app,PSRAM=opi"
CLASSIC = "esp32:esp32:esp32:PartitionScheme=huge_app"
TARGETS = {
    "ESP32-8048S043C": (S3, "SMARTDECK_43C"),
    "ESP32-8048S050C": (S3, "SMARTDECK_50C"),
    "Waveshare ESP32-S3-Touch-LCD-4.3": (S3.replace("16M", "8M"), "SMARTDECK_WAVE43"),
    "Waveshare ESP32-S3-Touch-LCD-7": (S3.replace("16M", "8M"), "SMARTDECK_WAVE7"),
    "MaTouch7-800x480": (S3, "SMARTDECK_MATOUCH_HD"),
    "MaTouch7-1024x600": (S3, "SMARTDECK_MATOUCH_UHD"),
    "JC8048W550": (S3, None),
    "ESP32-8048S070C": (S3.replace("16M", "8M"), "SMARTDECK_70C"),
    "ESP32-3248S035C": (CLASSIC, "SMARTDECK_35C"),
    "ESP32-2432S028R-ILI9341": (CLASSIC, "SMARTDECK_CYD_ILI9341"),
}

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("board", choices=TARGETS)
    parser.add_argument("--arduino-cli", default="arduino-cli")
    parser.add_argument("--output", type=Path, help="Export binaries without changing the desktop catalog")
    args = parser.parse_args()
    fqbn, flag = TARGETS[args.board]
    chip = fqbn.split(":")[2]
    with tempfile.TemporaryDirectory() as tmp:
        work = Path(tmp)
        out = work / "bin"
        cmd = [args.arduino_cli, "compile", "--fqbn", fqbn, "--libraries", str(ARDUINO / "libraries"), "--output-dir", str(out)]
        if flag:
            cmd += ["--build-property", "compiler.cpp.extra_flags=-D" + flag]
        subprocess.run(cmd + [str(ARDUINO / "smart_deck")], check=True)
        data_dir = subprocess.check_output([args.arduino_cli, "config", "get", "directories.data"], text=True).strip()
        data = Path(data_dir)
        core = data / "packages/esp32/hardware/esp32/2.0.17"
        files = {"firmware.bin": out / "smart_deck.ino.bin", "partitions.bin": out / "smart_deck.ino.partitions.bin",
                 "bootloader.bin": out / "smart_deck.ino.bootloader.bin", "boot_app0.bin": core / "tools/partitions/boot_app0.bin"}
        if not all(p.is_file() and p.stat().st_size for p in files.values()):
            raise SystemExit("Incomplete build. Check the installed core version.")
        target = args.output or FW / args.board
        target.mkdir(parents=True, exist_ok=True)
        for name, path in files.items():
            shutil.copy2(path, target / name)
        if args.output is None:
            catalog = FW / "boards.json"
            boards = json.loads(catalog.read_text(encoding="utf-8"))
            board = next(b for b in boards if b["id"] == args.board)
            board.update(folder=args.board, chip=chip, flash_mode="dio", flash_freq="80m",
                         boot_addr="0x1000" if chip == "esp32" else "0x0")
            board["name"] = board["name"].replace(" (reference only)", " (experimental)")
            updated = catalog.with_suffix(".tmp")
            updated.write_text(json.dumps(boards, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
            os.replace(updated, catalog)

if __name__ == "__main__":
    main()

