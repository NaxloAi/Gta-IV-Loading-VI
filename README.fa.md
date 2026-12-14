# GTA IV Loading VI

[English](README.md) · [ریلیزها](https://github.com/NaxloAi/Gta-IV-Loading-VI/releases)

مود **لودینگ اسکرین جی تی ای ۶ با تم جی تی ای ۴** برای پورت **VODKA** و **ViceHook**.
همون تکون خوردن آروم و همون مدل/شخصیت آرتیورک اصلی، ولی با بکگراند کاملاً مشکی و حال و هوای دارک GTA IV.

| نمونهٔ تست اولیه | | | |
| --- | --- | --- | --- |
| ![کارواش](artwork/dark/loading_01.png) | ![قاتق چارترز](artwork/dark/loading_02.png) | ![استارلت](artwork/dark/loading_03.png) | ![دروازه](artwork/dark/loading_04.png) |

> فعلاً ۴ عکس اول تم دارک شدن. قراره ۱۰ تا ۱۰ تا جلو بریم: فقط فایل‌های PNG/JPG جدید رو بریز توی
> `mods/GtaIVLoadingVIData/artwork/` و بازی رو ریستارت کن؛ نیازی به بیلد یا نصب دوباره نیست.

## نصب (لانچر، بدون ستاپ)

1. از [ریلیزها](https://github.com/NaxloAi/Gta-IV-Loading-VI/releases) فایل
   `GtaIVLoadingVI-Launcher-<version>.exe` رو بگیر. **یه فایل exe تک و پرتابل**؛ نصب نمیشه،
   WebView2 و .NET و ران‌تایم اضافه نمیخواد.
2. بازی رو ببند و پوشه‌ای رو انتخاب کن که `vodka.exe` توشه.
3. یکی از اینا رو بزن:
   - **نصب آفلاین / Offline** → همون نسخهٔ مودی که داخل خود لانچر embed شده نصب میشه. بدون اینترنت.
   - **نصب آنلاین / Online** → آخرین ریلیز منتشرشده رو از API گیت هاب پیدا میکنه،
     `GtaIVLoadingVI-Payload.zip` و فایل `.sha256` رو دانلود میکنه، هش رو چک میکنه و بعد نصب میکنه.
   - هر دو حالت **همهٔ پیشنیازها رو هم اتوماتیک چک میکنن**: اگه `mods/ViceHook.dll` یا
     `xinput1_4.dll` نباشه، از همون بسته نصب میشه؛ **اگه باشه اصلاً دستش زده نمیشه**
     (نسخهٔ خودت، مودای دیگه و تنظیماتت حفظ میشن). تو خروجی لانچر مینویسه چند تا نصب شد و چند تا از قبل بود.
   - **حذف مود / Uninstall** → فقط فایل‌هایی رو پاک میکنه که خود مود نصب کرده
     (از روی `installed.manifest`). عکس‌ها و موزیک اضافهٔ خودت، سیوها، `ViceHook.dll` و
     `xinput1_4.dll` دست نخورده میمونن.
   - **وضعیت / Status** → نسخهٔ نصب‌شده و نسخهٔ داخل لانچر رو نشون میده.

لانچر قبل از نصب/حذف چک میکنه `vodka.exe` در حال اجرا نباشه، مسیرها لینک/سیمبلینک نباشن،
و اگه خرابی پیش بیاد تغییرات رو برمیگردونه (rollback).

### خط فرمان (برای تست و اتوماسیون)

```bat
GtaIVLoadingVI-Launcher.exe --verify
GtaIVLoadingVI-Launcher.exe --offline "D:\Games\VODKA"
GtaIVLoadingVI-Launcher.exe --online  "D:\Games\VODKA"
GtaIVLoadingVI-Launcher.exe --status  "D:\Games\VODKA"
GtaIVLoadingVI-Launcher.exe --remove  "D:\Games\VODKA"
```

## چی کجا میره

```
vodka.exe
xinput1_4.dll                              ← لودر ASI (پیشنیاز؛ فقط اگه نباشه نصب میشه)
mods/ViceHook.dll                          ← ViceHook (پیشنیاز؛ فقط اگه نباشه نصب میشه)
mods/GtaIVLoadingVI.asi                    ← پلاگین ViceHook
mods/GtaIVLoadingVIData/GtaIVLoadingVI.ini ← تنظیمات تم/انیمیشن/موزیک
mods/GtaIVLoadingVIData/artwork/*.png      ← کارت‌های لودینگ (همین ۴ تای دارک)
mods/GtaIVLoadingVIData/install.version
mods/GtaIVLoadingVIData/installed.manifest ← لیست دقیق فایل‌های نصب‌شده
mods/GtaIVLoadingVIData/LICENSES.txt       ← مجوزهای ViceHook / Kerosene
mods/GtaIVLoadingVIData/music.mp3          ← اختیاری، بعداً میاد
```

**نکته:** لانچر `ViceHook.dll` و `xinput1_4.dll` رو همراه نداره (باینری شخص ثالث نیستن که اینجا
بسته بشن). اگه نباشن، نصب انجام میشه ولی یه هشدار میده. طبق الگوی
[vice-city-trainer](https://github.com/Manixpcshot/vice-city-trainer) فرض بر اینه که ودکا از قبل
ViceHook و لودر ASI رو داره.

## مود داخل بازی چیکار میکنه

- با `GET_IS_LOADING_SCREEN_ACTIVE` (و fallback روی faded-out) لودینگ رو تشخیص میده.
- هر فریم یه مستطیل مشکی مات روی کل صفحه میکشه تا آرتیورک روشن اصلی پنهان بشه.
- آرتیورک دارک رو با **همون حرکت آروم** (دریفت افقی + زوم خیلی کم + لرزش ناچیز) و
  fade-in / crossfade نمایش میده. مدل و رنگ شخصیت دست نخورده از عکس اصلی اومده.
- یه خط پیشرفت و تیتر کوچیک GTA IV پایین صفحه (قابل خاموش کردن توی INI).
- **F9** تم دارک رو توی بازی روشن/خاموش میکنه.
- موزیک: اگه `music.mp3` توی پوشهٔ دیتا باشه، با شروع لودینگ پخش و با تموم شدنش قطع میشه
  (Windows MCI، بدون DLL اضافه). آهنگ نهایی رو آخر سر توی گوگل درایو میدی و همینجا قرار میگیره.

## عکس‌های بیشتر (بسته‌های ۱۰ تایی)

`tools/make_dark_artwork.py` عکسای اصلی رو میگیره، سوژه رو با GrabCut جدا میکنه و بکگراند رو
مشکی میکنه. برای هر بستهٔ جدید یه ورودی به لیست `ARTWORK` اضافه میشه (یا `--auto` برای یه
پاس اولیه)، خروجی توی `artwork/dark/` میره و `tools/build_payload.py` اونارو اتوماتیک تو بسته
میزاره. فقط اسم فایل‌ها مرتب باشه چون به ترتیب الفبا نمایش داده میشن.

```bash
python -m pip install Pillow numpy opencv-python-headless
python tools/make_dark_artwork.py --preview
```

## ساخت و ریلیز

ویندوز + Visual Studio Build Tools (Desktop development with C++) + Python 3 + PowerShell 7:

```powershell
pwsh -File scripts/Build-Release.ps1
```

(`Get-Prerequisites.ps1` جداگانه هم قابل اجراست؛ اگه فایل‌ها کش شده باشن دوباره دانلود نمیکنه.)

خروجی توی `dist/`: پلاگین `.asi`، `GtaIVLoadingVI-Payload.zip` + هش، و لانچر تک‌فایلی.
برای انتشار: `VERSION` رو عوض کن، پوش کن، تگ همنام مثل `v0.1.0` بفرست. GitHub Actions روی
ویندوز بیلد میکنه، نصب/حذف آفلاین رو تست میکنه و **همیشه یه ریلیز** با این سه فایل میسازه.

تست‌های پرتابل (بدون ویندوز) روی لینوکس/مک:

```bash
bash tests/run.sh
```

## اعتبارها و مجوز

- ساختار پلاگین، SDK و الگوی نصب/حذف با الهام از
  [Manixpcshot/vice-city-trainer](https://github.com/Manixpcshot/vice-city-trainer) و
  [Kerosene / ViceHook](https://github.com/ACDevkit/Kerosene). ببین [licenses/THIRD-PARTY.md](licenses/THIRD-PARTY.md).
- آرتیورک‌های اصلی متعلق به Rockstar Games / Take-Two هستن؛ این پروژه مستقله و هیچ فایل بازی‌ای
  توش نیست. کد پروژه MIT هست.
