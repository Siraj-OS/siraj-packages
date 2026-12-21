# مركز ترحيب سراج (`siraj-welcome`)

تطبيق ترحيب وإعداد أولي أصلي لنظام **سراج 1.0 (نور)** مبني بلغة **C++20 / Qt6 + Kirigami QML**.

## المزايا

- **واجهة ثنائية اللغة (عربي RTL / إنجليزي LTR):** تبديل فوري مع حفظ اختياري للغة النظام في `plasma-localerc`.
- **إعداد الجهاز:** مراجعة وتطبيق المنطقة الزمنية (`timedatectl`) وتخطيط لوحة المفاتيح (`kxkbrc`).
- **مواقيت الصلاة (`ساعة الصلاة`):** ضبط المدينة أو الإحداثيات يدويًا دون إنترنت (أو بالاكتشاف الاختياري عبر IP عند ضغط المستخدم)، مع معاينة مباشرة لأوقات اليوم وحفظها مباشرة في ويدجت `com.github.mazen.salatprayertime`.
- **تخصيص المظهر:** معاينة حيّة وتطبيق لأنماط سطح المكتب (`Zumurrud` و`Breeze NG` — Soft وGlass وAurora وGrey مع أيقونات `NeoLine`)، ونظام الألوان، وخلفيات سراج الرسمية، وحجم الخط.
- **استكشاف التطبيقات:** عرض وتشغيل التطبيقات المثبتة، وفتح صفحات تثبيت التطبيقات الاختيارية في Discover (`Kwi`، `VSCodium`، `LibreOffice`، `Drion`، `Bottles`، `Telegram`، `ZapZap`، `Haruna` وغيرها)، بالإضافة إلى خيار تثبيت حزمة **Desktop NG** (`dolphin-ng`، `breeze-ng`، `kwin-ng`، `dialog-ng`، `ng-recent`، `neoline-icons`) من مستودع COPR `morzilla/desktop-ng`. تحتاج التطبيقات الاختيارية لاتصال إنترنت.
- **دعم جلسة Live ISO:** يعرض تنبيهًا وزرًا مباشرًا لفتح مثبّت `Calamares` عند تشغيله من القرص الحي.

## البناء والاختبار محليًا

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build
ctest --test-dir build --output-on-failure
```

## التشغيل

```sh
./build/siraj-welcome
```

خيارات سطر الأوامر:
- `--autostart`: يراعي تفضيل `ShowOnStartup` في `~/.config/siraj-welcomerc`.
- `--step <0..4>`: فتح خطوة محددة للمعاينة.
- `--lang <ar|en>`: معاينة لغة معينة.
