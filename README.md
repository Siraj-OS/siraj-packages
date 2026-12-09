# حزم RPM الخاصة بتوزيعة سراج (`siraj-packages`)

هنا بنجمع ملفات الـ `.spec` الخاصة بحزم النظام اللي بتتبني على مستودع **COPR** الخاص بتوزيعة سراج (`doctorit9/siraj-os`) علشان تتسحب تلقائياً وقت بناء الـ ISO أو أثناء تحديثات النظام.

## الحزم الموجودة حالياً

- `siraj-release/` ([`siraj-release.spec`](siraj-release/siraj-release.spec)):
  - حزمة تعريف النظام الأساسية (`Siraj Linux 1.0 (Noor)`).
  - بتنشئ ملف `/etc/siraj-release` وتستخدم لتعريف هوية التوزيعة وإصدارها.

## بناء الحزمة محلياً للاختبار

تقدر تبني ملف RPM محلياً باستخدام `rpmbuild`:

```bash
rpmbuild -ba siraj-release/siraj-release.spec
```

أو ترفع التعديلات مباشرة لمستودع COPR عشان تتبني لنسخة فيدورا 45 (`fedora-45-x86_64`).

## الرخصة

مرخّص تحت رخصة [GPL-3.0-or-later](LICENSE).
