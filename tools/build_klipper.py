"""Build the independent Klipper firmware (Arduino ESP32 3.3.2)."""
import argparse, json, subprocess, tempfile, shutil, re
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
TARGETS={"JC8048W550":"DECK_PROFILE_5INCH", "ESP32-8048S070C":"DECK_PROFILE_7INCH", "ESP32-8048S043C":"DECK_PROFILE_43C", "ESP32-8048S050C":"DECK_PROFILE_50C", "Waveshare ESP32-S3-Touch-LCD-4.3":"DECK_PROFILE_WAVE43", "Waveshare ESP32-S3-Touch-LCD-7":"DECK_PROFILE_WAVE7", "MaTouch7-800x480":"DECK_PROFILE_MATOUCH", "MaTouch7-1024x600":"DECK_PROFILE_MATOUCH_UHD"}
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("board",choices=TARGETS)
    p.add_argument("--arduino-cli",default="arduino-cli")
    p.add_argument("--config-file")
    p.add_argument("--output",type=Path,required=True)
    a=p.parse_args()
    cli=[a.arduino_cli]+(["--config-file",a.config_file] if a.config_file else [])
    cores=json.loads(subprocess.check_output(cli+["core","list","--format","json"],text=True))
    installed=cores.get("platforms",[]) if isinstance(cores,dict) else cores
    if not any(c.get("id")=="esp32:esp32" and c.get("installed_version",c.get("installed"))=="3.3.2" for c in installed):
        raise SystemExit("This firmware requires esp32:esp32 3.3.2; use an isolated Arduino config.")
    with tempfile.TemporaryDirectory(prefix="klipper-deck-") as temp:
        sketch=Path(temp)/"KLIPPER_ESP32_SCREEN"
        shutil.copytree(ROOT/"klipper/KLIPPER_ESP32_SCREEN",sketch)
        # Keep library compile flags identical across boards, so LVGL/core caches
        # can be reused. The board selection lives only inside the sketch copy.
        selected=sketch/"selected_board.h"
        selected.write_text("#define "+TARGETS[a.board]+" 1\n"+selected.read_text(encoding="utf-8"),encoding="utf-8")
        force=ROOT/"klipper/KLIPPER_ESP32_SCREEN/config/force_lv_config.h"
        content='#pragma once\n#define LV_CONF_PATH "'+(ROOT/"klipper/KLIPPER_ESP32_SCREEN/config/lv_conf.h").as_posix()+'"\n'
        if not force.exists() or force.read_text(encoding="utf-8")!=content: force.write_text(content,encoding="utf-8")
        flags='-include "'+force.as_posix()+'" -O2'
        fqbn="esp32:esp32:esp32s3:UploadSpeed=921600,USBMode=hwcdc,CDCOnBoot=default,CPUFreq=240,FlashMode=dio,FlashSize=16M,PartitionScheme=app3M_fat9M_16MB,PSRAM=opi,LoopCore=1,EventsCore=1"
        # Match the QIO bootloader used during the Guition hardware validation.
        # DIO factory images starve RGB DMA even with the same application.
        if a.board == "JC8048W550":
            fqbn=fqbn.replace("FlashMode=dio", "FlashMode=qio")
        if a.board.startswith("Waveshare"):
            fqbn=fqbn.replace("FlashSize=16M,PartitionScheme=app3M_fat9M_16MB","FlashSize=8M,PartitionScheme=huge_app")
        a.output.mkdir(parents=True,exist_ok=True)
        # LVGL also includes lv_conf_internal.h from preprocessed assembly.
        # Supply the same config path there, including on clean CI machines.
        subprocess.run(cli+["compile","--build-path",str(ROOT/"klipper/.build"),"--fqbn",fqbn,"--build-property","compiler.c.extra_flags="+flags,"--build-property","compiler.cpp.extra_flags="+flags,"--build-property","compiler.S.extra_flags="+flags,"--output-dir",str(a.output),str(sketch)],check=True)
        # Arduino core 3 emits a merged factory image. Refuse an incomplete export.
        merged=a.output/"KLIPPER_ESP32_SCREEN.ino.merged.bin"
        if not merged.is_file(): raise SystemExit("Missing merged firmware image")
        manifest={"name":"Klipper SmartDeck — "+a.board,"version":re.search(r'#define UI_DECK_VER "([^"]+)"',(sketch/"ui_deck.h").read_text(encoding="utf-8")).group(1),"new_install_prompt_erase":True,"builds":[{"chipFamily":"ESP32-S3","parts":[{"path":merged.name,"offset":0}]}]}
        (a.output/"manifest.json").write_text(json.dumps(manifest,indent=2))
if __name__=="__main__":main()
