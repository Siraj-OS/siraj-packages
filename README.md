# حزم RPM الخاصة بتوزيعة سراج (`siraj-packages`)

هنا بنجمع ملفات الـ `.spec` الخاصة بحزم النظام اللي بتتبني على مستودع **COPR** الخاص بتوزيعة سراج (`doctorit9/siraj-os`) علشان تتسحب تلقائياً وقت بناء الـ ISO أو أثناء تحديثات النظام عبر `dnf5 upgrade` و**KDE Discover**.

## الحزم الموجودة حالياً

- `siraj-release/` ([`siraj-release.spec`](siraj-release/siraj-release.spec)):
  - حزمة تعريف النظام الأساسية (`Siraj Linux 1.0 (Noor)`).
  - بتثبت ملفات المستودعات في `/etc/yum.repos.d/` (`siraj-os`, `cachyos-kernel`, `cachyos-addons`, `waterfox`, `darkly`, `zapzap`).
  - بتدير هوية النظام (`/usr/lib/os-release`, `/etc/siraj-release`) وتسحب حزم سراج الأساسية تلقائياً.
- `siraj-logos/` ([`siraj-logos.spec`](siraj-logos/siraj-logos.spec)):
  - الشعارات وأيقونات `hicolor` و`pixmaps` وPlymouth الخاصة بسراج كبديل متوافق لـ `fedora-logos`.
- `siraj-branding/` ([`siraj-branding.spec`](siraj-branding/siraj-branding.spec)):
  - ثيم **زمرد (Zumurrud)**، مخطط الألوان `SirajZumurrud.colors`، الخلفيات الرسمية، وتطبيق لون مجلدات Papirus الأخضر وأيقونة سراج في قائمة ابدأ تلقائياً.
- `siraj-configs/` ([`siraj-configs.spec`](siraj-configs/siraj-configs.spec)):
  - إعدادات النظام الافتراضية (`/etc/xdg`, الخطوط `75-siraj-fonts.conf`, سياسات Waterfox، أوامر `kwi` و`papirus-folders`, وإعدادات `/etc/skel`).
- `siraj-prayertimeswidget/` ([`siraj-prayertimeswidget.spec`](siraj-prayertimeswidget/siraj-prayertimeswidget.spec)):
  - ودجت مواقيت الصلاة والقرآن الكريم لواجهة KDE Plasma 6.
- `siraj-webapps/` ([`siraj-webapps.spec`](siraj-webapps/siraj-webapps.spec)):
  - مشغّل تطبيقات الويب الخفيف عبر Waterfox (`siraj-webapp-common`) وتطبيقات: قاف AI (`siraj-webapp-qaf`)، القرآن الكريم (`siraj-webapp-quran`)، و Free Quran Education (`siraj-webapp-freequraneducation`).
- `siraj-welcome/` ([`siraj-welcome.spec`](siraj-welcome/siraj-welcome.spec)):
  - مركز ترحيب سراج (`Siraj Welcome Center`) المبني بـ C++/Qt6 وKirigami لإعداد اللغة والمنطقة ومواقيت الصلاة والمظهر واستكشاف التطبيقات عند أول تسجيل دخول.

## الرخصة

مرخّص تحت رخصة [GPL-3.0-or-later](LICENSE).
