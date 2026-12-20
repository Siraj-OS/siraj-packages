# ==============================================================================
# Siraj OS — System-wide Fish Configuration & Arabic Command Aliases
# Installed by siraj-configs at /etc/fish/conf.d/siraj-arabic.fish
# ==============================================================================

status is-interactive; or exit 0

# Gentle Siraj welcome line
function fish_greeting
    set_color FAC05E
    printf "سراج 1.0 (نور)"
    set_color normal
    printf " • "
    set_color 59CD90
    printf "أهلاً بك في الطرفية (Fish)"
    set_color normal
    printf " — اكتب "
    set_color 3FA7D6
    printf "اوامر"
    set_color normal
    printf " لعرض الأوامر العربية.\n"
end

# ------------------------------------------------------------------------------
# 1. Navigation & File Management (التنقل والملفات)
# ------------------------------------------------------------------------------
function عرض --wraps='ls -la --color=auto' --description 'عرض جميع الملفات بالتفصيل'
    ls -la --color=auto $argv
end

function قائمة --wraps='ls --color=auto' --description 'عرض قائمة الملفات'
    ls --color=auto $argv
end

function انتقل --wraps='cd' --description 'الانتقال إلى مجلد'
    cd $argv
end

function اذهب --wraps='cd' --description 'الانتقال إلى مجلد'
    cd $argv
end

function اين --wraps='pwd' --description 'معرفة مسار المجلد الحالي'
    pwd $argv
end
function أين --wraps='pwd' --description 'معرفة مسار المجلد الحالي'; pwd $argv; end

function مساري --wraps='pwd' --description 'معرفة مسار المجلد الحالي'
    pwd $argv
end

function مجلد --wraps='mkdir -pv' --description 'إنشاء مجلد جديد'
    mkdir -pv $argv
end
function انشاء_مجلد --wraps='mkdir -pv' --description 'إنشاء مجلد جديد'; mkdir -pv $argv; end

function ملف --wraps='touch' --description 'إنشاء ملف فارغ'
    touch $argv
end
function انشاء_ملف --wraps='touch' --description 'إنشاء ملف فارغ'; touch $argv; end

function انسخ --wraps='cp -iv' --description 'نسخ ملف أو مجلد'
    cp -iv $argv
end
function نسخ --wraps='cp -iv' --description 'نسخ ملف أو مجلد'; cp -iv $argv; end

function انقل --wraps='mv -iv' --description 'نقل أو إعادة تسمية ملف'
    mv -iv $argv
end
function نقل --wraps='mv -iv' --description 'نقل أو إعادة تسمية ملف'; mv -iv $argv; end

function احذف --wraps='rm -Iv' --description 'حذف ملف مع التأكيد عند التعدد'
    rm -Iv $argv
end
function حذف --wraps='rm -Iv' --description 'حذف ملف مع التأكيد عند التعدد'; rm -Iv $argv; end

function احذف_مجلد --wraps='rm -Irv' --description 'حذف مجلد ومحتوياته مع التأكيد'
    rm -Irv $argv
end

function اقرا --wraps='cat' --description 'قراءة محتوى ملف نصي'
    cat $argv
end
function اقرأ --wraps='cat' --description 'قراءة محتوى ملف نصي'; cat $argv; end
function اطبع --wraps='cat' --description 'قراءة محتوى ملف نصي'; cat $argv; end

function ابحث_ملف --description 'البحث عن ملف بالاسم داخل المجلد الحالي'
    if test (count $argv) -eq 0
        echo "الاستخدام: ابحث_ملف <اسم_أو_نمط>"
        return 1
    end
    find . -iname "*$argv[1]*"
end

function ابحث_نص --wraps='grep -rn --color=auto' --description 'البحث عن نص داخل الملفات'
    grep -rn --color=auto $argv
end
function فتش --wraps='grep -rn --color=auto' --description 'البحث عن نص داخل الملفات'; grep -rn --color=auto $argv; end

function افتح --wraps='xdg-open' --description 'فتح ملف أو رابط بالتطبيق الافتراضي'
    xdg-open $argv
end

function حجم --wraps='du -sh' --description 'معرفة حجم ملف أو مجلد'
    du -sh $argv
end

function مساحة --wraps='df -h' --description 'عرض المساحة المتوفرة في الأقراص'
    df -h $argv
end

function صلاحية --wraps='chmod' --description 'تعديل صلاحيات ملف'
    chmod $argv
end

# ------------------------------------------------------------------------------
# 2. Packages & System Updates (تحديث النظام وإدارة الحزم - مدير حزم سراج العربي)
# ------------------------------------------------------------------------------
function حزم --wraps='dnf5' --description 'مدير حزم سراج بالعربية فوق DNF5'
    siraj-pkg $argv
end

function تحديث --wraps='dnf5 upgrade' --description 'تحديث النظام والحزم بالعربية'
    siraj-pkg تحديث -ت $argv
end

function ثبت --wraps='dnf5 install' --description 'تثبيت حزمة بالعربية'
    siraj-pkg تثبيت $argv
end
function تثبيت --wraps='dnf5 install' --description 'تثبيت حزمة بالعربية'; siraj-pkg تثبيت $argv; end

function ازل --wraps='dnf5 remove' --description 'إزالة حزمة بالعربية'
    siraj-pkg ازالة $argv
end
function إزالة --wraps='dnf5 remove' --description 'إزالة حزمة بالعربية'; siraj-pkg ازالة $argv; end

function ابحث_حزمة --wraps='dnf5 search' --description 'البحث عن حزمة بالعربية'
    siraj-pkg بحث $argv
end

function معلومات_حزمة --wraps='dnf5 info' --description 'عرض معلومات حزمة بالعربية'
    siraj-pkg معلومات $argv
end

function تنظيف --description 'إزالة الحزم غير المستخدمة وتنظيف الذاكرة المؤقتة بالعربية'
    siraj-pkg تنظيف $argv
end

function تحديث_تطبيقات --wraps='flatpak update' --description 'تحديث تطبيقات Flatpak'
    flatpak update $argv
end

function تطبيقات --wraps='flatpak list' --description 'عرض تطبيقات Flatpak المثبتة'
    flatpak list $argv
end

# ------------------------------------------------------------------------------
# 3. System, Processes & Network (النظام والعمليات والشبكة)
# ------------------------------------------------------------------------------
function العمليات --wraps='ps aux' --description 'عرض العمليات الجارية'
    ps aux $argv
end
function المهام --wraps='ps aux' --description 'عرض العمليات الجارية'; ps aux $argv; end

function مراقب --wraps='top' --description 'مراقبة موارد النظام'
    top $argv
end

function اقتل --wraps='kill' --description 'إنهاء عملية برقمها'
    kill $argv
end

function ذاكرة --wraps='free -h' --description 'عرض حالة الذاكرة العشوائية'
    free -h $argv
end

function حالة --wraps='systemctl status' --description 'عرض حالة خدمة نظام'
    systemctl status $argv
end

function شغل_خدمة --wraps='sudo systemctl start' --description 'تشغيل خدمة نظام'
    sudo systemctl start $argv
end

function اوقف_خدمة --wraps='sudo systemctl stop' --description 'إيقاف خدمة نظام'
    sudo systemctl stop $argv
end
function أوقف_خدمة --wraps='sudo systemctl stop' --description 'إيقاف خدمة نظام'; sudo systemctl stop $argv; end

function اعد_خدمة --wraps='sudo systemctl restart' --description 'إعادة تشغيل خدمة نظام'
    sudo systemctl restart $argv
end

function السجلات --wraps='journalctl -xe' --description 'عرض سجلات النظام'
    journalctl -xe $argv
end

function بنق --wraps='ping -c 4' --description 'فحص الاتصال بعنوان أو موقع'
    ping -c 4 $argv
end
function فحص_شبكة --wraps='ping -c 4' --description 'فحص الاتصال بعنوان أو موقع'; ping -c 4 $argv; end

function عنواني --wraps='ip -c addr' --description 'عرض عناوين الشبكة'
    ip -c addr $argv
end

function تنزيل --wraps='curl -LO' --description 'تنزيل ملف من رابط'
    curl -LO $argv
end

function الوقت --wraps='date' --description 'عرض التاريخ والوقت'
    date $argv
end
function التاريخ --wraps='date' --description 'عرض التاريخ والوقت'; date $argv; end

function هويتي --wraps='whoami' --description 'عرض اسم المستخدم الحالي'
    whoami
end

function معلومات_النظام --wraps='uname -a' --description 'عرض معلومات النظام والنواة'
    uname -a
end

function ايقاف --wraps='systemctl poweroff' --description 'إيقاف تشغيل الجهاز'
    systemctl poweroff
end

function اعادة_تشغيل --wraps='systemctl reboot' --description 'إعادة تشغيل الجهاز'
    systemctl reboot
end

# ------------------------------------------------------------------------------
# 4. Git, Editor & Terminal Utilities (البرمجة والطرفية)
# ------------------------------------------------------------------------------
function حالة_قيت --wraps='git status' --description 'حالة مستودع Git'
    git status $argv
end

function اضف_قيت --wraps='git add' --description 'إضافة ملفات إلى Git'
    git add $argv
end

function احفظ_قيت --wraps='git commit -m' --description 'حفظ التغييرات برسالة commit'
    git commit -m $argv
end

function ارفع_قيت --wraps='git push' --description 'رفع التغييرات إلى المستودع البعيد'
    git push $argv
end

function اسحب_قيت --wraps='git pull' --description 'جلب آخر التغييرات من المستودع'
    git pull $argv
end

function سجل_قيت --wraps='git log --oneline -n 15' --description 'عرض آخر التعديلات في Git'
    git log --oneline -n 15 $argv
end

function الفروقات --wraps='git diff' --description 'عرض الفروقات في Git'
    git diff $argv
end

function محرر --description 'فتح محرر النصوص أو الكود'
    if type -q codium
        codium $argv
    else if type -q nano
        nano $argv
    else
        vi $argv
    end
end

function امسح --wraps='clear' --description 'تنظيف شاشة الطرفية'
    clear
end
function نظف --wraps='clear' --description 'تنظيف شاشة الطرفية'; clear; end

function تاريخ_الاوامر --wraps='history' --description 'عرض سجل الأوامر السابقة'
    history $argv
end

function خروج --description 'الخروج من الطرفية'
    exit
end

# ------------------------------------------------------------------------------
# 5. Built-in Arabic Commands Reference (دليل الأوامر العربية)
# ------------------------------------------------------------------------------
function اوامر --description 'عرض قائمة الأوامر العربية المتاحة في سراج'
    set_color FAC05E
    echo "═══ أوامر سراج العربية (Fish Shell) ═══"
    set_color 59CD90
    echo "• الملفات والتنقل:"
    set_color normal
    echo "  عرض (ls -la) | قائمة (ls) | انتقل/اذهب (cd) | اين/مساري (pwd) | افتح (xdg-open)"
    echo "  مجلد (mkdir) | ملف (touch) | انسخ (cp) | انقل (mv) | احذف (rm -I) | احذف_مجلد (rm -Ir)"
    echo "  اقرا (cat) | ابحث_ملف (find) | ابحث_نص/فتش (grep) | حجم (du -sh) | مساحة (df -h) | صلاحية (chmod)"
    set_color 59CD90
    echo "• النظام والحزم (مدير الحزم العربي «حزم»):"
    set_color normal
    echo "  حزم مساعدة | حزم تثبيت | حزم تحديث | حزم بحث | حزم معلومات | حزم المثبتة | حزم فحص | حزم مستودعات"
    echo "  اختصارات سريعة: تحديث | ثبت | ازل | ابحث_حزمة | معلومات_حزمة | تنظيف | تطبيقات | تحديث_تطبيقات"
    set_color 59CD90
    echo "• العمليات والشبكة:"
    set_color normal
    echo "  العمليات (ps aux) | مراقب (top) | اقتل (kill) | ذاكرة (free -h) | السجلات (journalctl)"
    echo "  حالة | شغل_خدمة | اوقف_خدمة | اعد_خدمة | بنق/فحص_شبكة | عنواني | تنزيل (curl)"
    echo "  الوقت/التاريخ | هويتي | معلومات_النظام | ايقاف | اعادة_تشغيل"
    set_color 59CD90
    echo "• البرمجة والطرفية (Git):"
    set_color normal
    echo "  حالة_قيت | اضف_قيت | احفظ_قيت | ارفع_قيت | اسحب_قيت | سجل_قيت | الفروقات"
    echo "  محرر (codium/nano) | امسح/نظف (clear) | تاريخ_الاوامر (history) | خروج (exit)"
    set_color 3FA7D6
    echo "تلميح: للدخول إلى bash عند الحاجة اكتب: SIRAJ_NO_FISH=1 bash"
    set_color normal
end
function أوامر --wraps='اوامر' --description 'عرض قائمة الأوامر العربية المتاحة في سراج'; اوامر $argv; end
function مساعدة --wraps='اوامر' --description 'عرض قائمة الأوامر العربية المتاحة في سراج'; اوامر $argv; end
