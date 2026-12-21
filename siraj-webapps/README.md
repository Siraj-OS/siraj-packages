# تطبيقات الويب لنظام سراج (`siraj-webapps`)

هذه الحزمة توفّر مشغّل تطبيقات ويب خفيف (`siraj-webapp-common`) يعتمد على متصفح **Waterfox** المثبّت مسبقاً (بدون إضافة محركات Electron أو QtWebEngine ضخمة) مع بروفايل معزول وإخفاء شريط التبويبات والعنوان ليظهر الموقع كتطبيق سطح مكتب مستقل في قائمة ابدأ وشريط المهام.

## كيف تضيف تطبيق ويب جديد؟

1. ضع أيقونة التطبيق وملف `.desktop` الخاص به داخل `siraj-webapps/apps/<app-id>/`:
   - `Exec=siraj-webapp --id <app-id> --url https://example.com --class siraj-webapp-<app-id>`
   - `StartupWMClass=siraj-webapp-<app-id>`
2. أضف قسم `%package <app-id>` و`%files <app-id>` داخل `siraj-webapps.spec` (يتطلب `Requires: siraj-webapp-common`).
3. ارفع التعديل إلى `main` ليتم بناؤه تلقائياً في COPR (`doctorit9/siraj-os`)، وتصل التحديثات للمستخدمين عبر `dnf5 upgrade` و**KDE Discover**.

## تثبيت موقع كتطبيق سطح مكتب مباشرة من الطرفية

```sh
siraj-webapp --install --id quran --url 'https://quran.com/ar' \
  --name 'Quran.com' --name-ar 'القرآن الكريم' \
  --categories 'Network;Education;' --icon siraj-webapp-quran
```
