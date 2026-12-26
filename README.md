# DECtalk 4.60 R008, Canadian build (canadian branch)

This branch builds the Canadian DECtalk: the DECtalk 4.60 R008 phoneme tables, the Canadian dictionary
(`dic_dt460/dtalk_ca.dic`), "zed", Canadian raising, and Canadian text normalization (`API/canada_norm.c`:
postal codes, provinces, metric units, dates). Everything else is as in the American build described below
(the master branch), and `./build_dt460.sh` writes `out_dt460/ca[_nws]/<rate> kHz/`.

# DECtalk 4.60 R008, American build

This is the DECtalk 4.60 R008 source (from [datajake1999/dt460r008](https://github.com/datajake1999/dt460r008)),
changed so that a build gives an American DECtalk with the classic sound:

- the DECtalk 3.0 phoneme tables (`dapi/src/PH/p_us_rom_30.c`) in place of the 4.60 R008 ones;
- the 4.60 text parser, intonation, timing and target/transition rules, as they are;
- the voice definitions from the DECtalk user guide (Paul, Betty, Harry, Frank, Dennis, Kit, Ursula, Rita, Wendy);
- singing tuned to exactly A = 440 Hz (equal temperament), with smooth glides and slides between notes;
- the classic (4.41) source tilt, so high sung notes are not smoothed;
- the breathiness (BR) and laryngealization (LA) settings take effect, with their classic ranges
  (the baseline fall, BF, already worked);
- phoneme-entry and crash fixes (`[:phoneme on][s<1,20>][s<1,20>]`, `[:dial:1234]`) and an output limiter;
- head size that changes smoothly from 65 to 145: each voice keeps its own loudness at every head size, without
  clipping or squawks, and the default voices sound exactly as before;
- a speaking rate from 20 to 960 words a minute: the phonetics work between 75 and 180 and faster or slower speech
  plays the same frames shorter or longer, so fast speech no longer slurs and slow speech adds no extra phrase
  breaks; sung notes keep their length at any rate;
- American text normalization (states, ZIP codes, phone numbers, dates, units) and an expanded American dictionary;
- no licence check: the DLL runs as soon as it is loaded.

The NWS (NOAA weather radio) build keeps its own timing, pauses and text rules but uses the regular 4.60 intonation.

## Building

On Linux x86_64 (or WSL, or Docker):

```
./build_dt460.sh                  # 11 kHz
./build_dt460.sh --rate 10        # 10 kHz
./build_dt460.sh --nws            # the NWS build (add XDEFS=-DNWS_INTONATION for the original NWS intonation)
```

The script downloads llvm-mingw 20241119 once (checksum checked) and writes `out_dt460/us/<rate> kHz/DECtalk.dll`
(`out_dt460/us_nws/...` for NWS) with the dictionary next to it. The same tree and toolchain give the same DLL,
byte for byte. The Visual C++ 6 project files and makefiles still describe the original 4.60 build.

## Dictionary

`dic_dt460/dtalk_us.dic` is an expanded American dictionary in the 4.60 format. The DLL loads `dtalk_us.dic`
(`dtalk_nws_us.dic` in the NWS build) from the program's folder, or else from the DLL's own folder, so you can
replace it with your own.

## NVDA add-on

`nvda_dt460/make_addon.sh` packs an NVDA add-on with the 11 kHz DLL. The DLL runs in `dthost.exe`, a small 32-bit
helper, so the add-on works with 64-bit NVDA 2026.1 and later as well as with 32-bit NVDA.

```
nvda_dt460/make_addon.sh dectalk460 "DECtalk 4.60 American" 1.0 "out_dt460/us/11 kHz/DECtalk.dll" dic_dt460/dtalk_us.dic $PWD/dectalk460.nvda-addon
```

## Where the changes are

Most changes are switched on by `-DCLASSIC` and the other options that `build_dt460.sh` passes.

| Change | Where |
|---|---|
| DECtalk 3.0 phoneme tables (`-DROM30`) | `PH/p_us_rom_30.c`, `PH/ph_romi.c` |
| User-guide voices | `PH/p_us_vdf_ug.c`, `PH/ph_vdefi.c` |
| A440 singing, smooth glides (`SING_STYLE=12`, `A440CAL`, `GLIDEFIX`) | `PH/ph_drwt01.c`, `PH/sing_cal.h` |
| Classic tilt, BR and LA ranges, female amplitudes | `PH/ph_draw.c`, `PH/ph_vset.c`, `VTM/vtm.c` |
| Head size (per-voice level curve, bandwidths that follow the formants), output limiter, 10 kHz | `VTM/vtm.c`, `VTM/vtmfunc.h`, `VTM/hscurve*.h`, `VTM/vtminst.h`, `VTM/vtmiont.c`, `INCLUDE/samprate.h` |
| Speaking rate 20 to 960 (speed split) | `INCLUDE/ratesplit.h`, `INCLUDE/kernel.h`, `PH/ph_task.c`, `PH/phinit.c`, `PH/ph_sort.c`, `PH/p_us_tim.c`, `PH/ph_claus.c`, `VTM/vtm.c`, `VTM/vtmiont.c`, `API/ttsapi.c` |
| Phoneme entry and crash fixes | `CMD/cm_phon.c`, `CMD/cm_copt.c`, `CMD/cm_pars.c`, `PH/ph_draw.c`, `PH/ph_task.c` |
| NWS build with the 4.60 intonation | `PH/ph_inton1.c`, `PH/ph_drwt01.c` (`NWS_INTONATION` restores the NWS one) |
| Dictionary next to the DLL, audio device kept open, American text normalization | `API/dt460front.c`, `API/us_norm.c`, `dapi/src/dectalk460.def` |
| Build | `build_dt460.sh`, `sources_dt460.txt` |

The original tree is at commit 3e1496b.
